/*
 * Http.c - ver Http.h.
 */
#define _POSIX_C_SOURCE 200809L
#include "Http.h"
#include "Hash.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <time.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define MAX_CABECALHO 8192
#define MAX_ARQUIVO (8 * 1024 * 1024)
#define MAX_CONEXOES 64      /* atendidas ao mesmo tempo; as outras recebem 503 */
#define MAX_RECUSAS 32       /* recebendo esse 503 ao mesmo tempo */

/* Prazos em ms. Cada um vale para a etapa inteira: chegar ou sair mais um
   byte nao o renova, senao um cliente lento seguraria a vaga para sempre. */
#define PRAZO_PEDIDO 10000   /* receber cabecalho + corpo */
#define PRAZO_ENVIO 30000    /* enviar cada parte da resposta: cabecalho, corpo */
#define PRAZO_RECUSA 1000    /* descartar o resto de um pedido recusado */

static char g_pastaWeb[1024];
static TratadorApi g_api;
static int g_porta;
static int g_soLocal = 1;   /* escutando so em 127.0.0.1: confere o Host */
static int g_conexoesAtivas = 0;
static int g_recusasAtivas = 0;
static pthread_mutex_t g_travaConexoes = PTHREAD_MUTEX_INITIALIZER;

/* ------------------------------ utilidades ------------------------------ */

static long long agora_ms(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);   /* nao muda se alguem acertar o relogio */
    return t.tv_sec * 1000LL + t.tv_nsec / 1000000;
}

/* Espera o socket poder ler (POLLIN) ou escrever (POLLOUT). Devolve 0 se o
   prazo acabar antes (errno = ETIMEDOUT). */
static int esperar(int fd, short evento, long long limite) {
    struct pollfd p = { fd, evento, 0 };
    while (1) {
        long long resta = limite - agora_ms();
        if (resta <= 0) { errno = ETIMEDOUT; return 0; }
        int r = poll(&p, 1, (int)resta);
        if (r > 0) return 1;   /* pronto ou com erro: recv/send dizem qual */
        if (r < 0 && errno != EINTR) return 0;
    }
}

/* recv() dentro do prazo. Os sockets nao bloqueiam (ver http_servir). */
static ssize_t receber(int fd, char *buf, size_t n, long long limite) {
    while (esperar(fd, POLLIN, limite)) {
        ssize_t r = recv(fd, buf, n, 0);
        if (r >= 0 || (errno != EINTR && errno != EAGAIN)) return r;
    }
    return -1;
}

static int enviar_tudo(int fd, const char *buf, size_t n) {
    long long limite = agora_ms() + PRAZO_ENVIO;
    while (n > 0) {
        if (!esperar(fd, POLLOUT, limite)) return -1;
        ssize_t e = send(fd, buf, n, MSG_NOSIGNAL);
        if (e < 0 && (errno == EINTR || errno == EAGAIN)) continue;
        if (e <= 0) return -1;   /* 0 = nada saiu: insistir seria um laco sem fim */
        buf += e;
        n -= (size_t)e;
    }
    return 0;
}

static const char *texto_status(int s) {
    switch (s) {
        case 200: return "OK";
        case 400: return "Bad Request";
        case 403: return "Forbidden";
        case 404: return "Not Found";
        case 405: return "Method Not Allowed";
        case 408: return "Request Timeout";
        case 409: return "Conflict";
        case 413: return "Payload Too Large";
        case 415: return "Unsupported Media Type";
        case 500: return "Internal Server Error";
        case 503: return "Service Unavailable";
        default:  return "OK";
    }
}

static void responder(int fd, int status, const char *tipo, const char *corpo, size_t tam, int ehApi) {
    char cab[1024];
    int n = snprintf(cab, sizeof(cab),
        "HTTP/1.1 %d %s\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %zu\r\n"
        "Connection: close\r\n"
        "X-Content-Type-Options: nosniff\r\n"
        "Referrer-Policy: no-referrer\r\n"
        "X-Frame-Options: DENY\r\n"
        "Cache-Control: %s\r\n"
        "%s"
        "\r\n",
        status, texto_status(status), tipo, tam,
        ehApi ? "no-store" : "no-cache",
        ehApi ? "" :
        "Content-Security-Policy: default-src 'self'; img-src 'self' data:; "
        "style-src 'self'; script-src 'self'; connect-src 'self'; frame-ancestors 'none'; "
        "base-uri 'none'; form-action 'none'\r\n");
    if (n > 0 && enviar_tudo(fd, cab, (size_t)n) == 0 && tam > 0) enviar_tudo(fd, corpo, tam);
}

static void responder_erro_json(int fd, int status, const char *codigo) {
    char corpo[128];
    int n = snprintf(corpo, sizeof(corpo), "{\"erro\":\"%s\"}", codigo);
    responder(fd, status, "application/json; charset=utf-8", corpo, (size_t)n, 1);
}

/* Responde sem ter lido o pedido inteiro. Fechar com dados por ler corta a
   conexao, e o cliente pode perder a resposta: por isso descarta o que
   ainda estiver chegando, ate ele terminar ou o prazo acabar. */
static void recusar(int fd, int status, const char *codigo) {
    responder_erro_json(fd, status, codigo);
    shutdown(fd, SHUT_WR);
    char resto[4096];
    long long limite = agora_ms() + PRAZO_RECUSA;
    while (receber(fd, resto, sizeof(resto), limite) > 0) {}
    hash_apagar(resto, sizeof(resto));
}

int http_parametro(const char *consulta, const char *nome, char *saida, size_t tam) {
    size_t ln = strlen(nome);
    const char *p = consulta;
    while (p && *p) {
        if (strncmp(p, nome, ln) == 0 && p[ln] == '=') {
            p += ln + 1;
            size_t n = 0;
            while (*p && *p != '&' && n + 1 < tam) {
                char c = *p++;
                if (c == '+') c = ' ';
                else if (c == '%' && isxdigit((unsigned char)p[0]) && isxdigit((unsigned char)p[1])) {
                    char hex[3] = { p[0], p[1], 0 };
                    c = (char)strtol(hex, NULL, 16);
                    p += 2;
                }
                saida[n++] = c;
            }
            saida[n] = '\0';
            return 1;
        }
        p = strchr(p, '&');
        if (p) p++;
    }
    return 0;
}

/* --------------------------- arquivos estaticos --------------------------- */

static const char *tipo_mime(const char *caminho) {
    const char *ext = strrchr(caminho, '.');
    if (!ext) return "application/octet-stream";
    if (!strcmp(ext, ".html")) return "text/html; charset=utf-8";
    if (!strcmp(ext, ".css"))  return "text/css; charset=utf-8";
    if (!strcmp(ext, ".js"))   return "text/javascript; charset=utf-8";
    if (!strcmp(ext, ".json")) return "application/json; charset=utf-8";
    if (!strcmp(ext, ".svg"))  return "image/svg+xml";
    if (!strcmp(ext, ".png"))  return "image/png";
    if (!strcmp(ext, ".ico"))  return "image/x-icon";
    if (!strcmp(ext, ".woff2")) return "font/woff2";
    return "application/octet-stream";
}

/* Aceita so caminhos simples: letras, numeros, '-', '_', '.', '/'
   sem "..", sem "//" e sem arquivos ocultos. Evita path traversal. */
static int caminho_seguro(const char *c) {
    if (c[0] != '/') return 0;
    if (strstr(c, "..") || strstr(c, "//") || strstr(c, "/.")) return 0;
    for (const char *p = c; *p; p++)
        if (!(isalnum((unsigned char)*p) || *p == '-' || *p == '_' || *p == '.' || *p == '/')) return 0;
    return 1;
}

static void servir_arquivo(int fd, const char *caminhoUrl) {
    char caminho[256];
    if (strcmp(caminhoUrl, "/") == 0) strcpy(caminho, "/index.html");
    else snprintf(caminho, sizeof(caminho), "%s", caminhoUrl);

    if (!caminho_seguro(caminho)) { responder(fd, 404, "text/plain", "404", 3, 0); return; }

    char completo[1400];
    snprintf(completo, sizeof(completo), "%s%s", g_pastaWeb, caminho);

    struct stat st;
    if (stat(completo, &st) != 0 || !S_ISREG(st.st_mode) || st.st_size > MAX_ARQUIVO) {
        responder(fd, 404, "text/plain", "404", 3, 0);
        return;
    }
    FILE *f = fopen(completo, "rb");
    if (!f) { responder(fd, 404, "text/plain", "404", 3, 0); return; }
    char *buf = malloc((size_t)st.st_size + 1);
    size_t lidos = buf ? fread(buf, 1, (size_t)st.st_size, f) : 0;
    fclose(f);
    if (!buf) { responder(fd, 500, "text/plain", "500", 3, 0); return; }
    responder(fd, 200, tipo_mime(caminho), buf, lidos, 0);
    free(buf);
}

/* ------------------------------- conexao ------------------------------- */

/* Procura o valor de um cabecalho (sem diferenciar maiusculas). */
static int cabecalho(const char *cab, const char *nome, char *saida, size_t tam) {
    size_t ln = strlen(nome);
    const char *p = strstr(cab, "\r\n");
    while (p) {
        p += 2;
        if (strncasecmp(p, nome, ln) == 0 && p[ln] == ':') {
            p += ln + 1;
            while (*p == ' ' || *p == '\t') p++;
            size_t n = 0;
            while (*p && *p != '\r' && n + 1 < tam) saida[n++] = *p++;
            saida[n] = '\0';
            return 1;
        }
        p = strstr(p, "\r\n");
    }
    return 0;
}

/* Protege a API contra outros sites abertos no navegador:
   - Host precisa ser localhost/127.0.0.1 (contra DNS rebinding).
     So vale no modo local; no modo publico (--host 0.0.0.0) o
     servidor ja e acessivel pela internet de proposito;
   - POST precisa ser application/json (forca preflight CORS, que
     este servidor nunca aprova). */
static int host_permitido(const char *cab) {
    if (!g_soLocal) return 1; /* modo publico: o proxy (Vercel/Render) entrega o Host do dominio */
    char host[128];
    if (!cabecalho(cab, "Host", host, sizeof(host))) return 0;
    char esperado1[64], esperado2[64];
    snprintf(esperado1, sizeof(esperado1), "127.0.0.1:%d", g_porta);
    snprintf(esperado2, sizeof(esperado2), "localhost:%d", g_porta);
    return strcasecmp(host, esperado1) == 0 || strcasecmp(host, esperado2) == 0;
}

/* Ocupa uma das 'max' vagas contadas em *ativas. 0 se nao houver. */
static int pegar_vaga(int *ativas, int max) {
    pthread_mutex_lock(&g_travaConexoes);
    int ha = *ativas < max;
    if (ha) (*ativas)++;
    pthread_mutex_unlock(&g_travaConexoes);
    return ha;
}

/* Todo fim de conexao passa por aqui: fecha e devolve a vaga. */
static void encerrar(int fd, int *ativas) {
    close(fd);
    pthread_mutex_lock(&g_travaConexoes);
    (*ativas)--;
    pthread_mutex_unlock(&g_travaConexoes);
}

/* Le mais um pedaco do pedido para o fim de 'buf'. Devolve 0 quando nao vem
   mais nada: o cliente desistiu ou o prazo acabou (e ai ele recebe 408). */
static int ler_mais(int fd, char *buf, size_t *tam, size_t max, long long limite) {
    ssize_t r = receber(fd, buf + *tam, max - *tam, limite);
    if (r > 0) { *tam += (size_t)r; return 1; }
    if (r < 0 && errno == ETIMEDOUT && *tam > 0) responder_erro_json(fd, 408, "tempo");
    return 0;
}

static void *atender(void *arg) {
    int fd = (int)(intptr_t)arg;
    long long limite = agora_ms() + PRAZO_PEDIDO;

    size_t tam = 0;
    char *buf = malloc(MAX_CABECALHO + HTTP_MAX_CORPO + 1);
    if (!buf) goto fim;
    char *fimCab = NULL;

    while (tam < MAX_CABECALHO) {
        if (!ler_mais(fd, buf, &tam, MAX_CABECALHO, limite)) goto fim;
        buf[tam] = '\0';
        if ((fimCab = strstr(buf, "\r\n\r\n")) != NULL) break;
    }
    if (!fimCab) { recusar(fd, 413, "cabecalho_grande"); goto fim; }

    Requisicao req;
    memset(&req, 0, sizeof(req));
    char alvo[800];
    if (sscanf(buf, "%7s %799s", req.metodo, alvo) != 2) { responder_erro_json(fd, 400, "requisicao"); goto fim; }

    char *q = strchr(alvo, '?');
    if (q) { *q = '\0'; snprintf(req.consulta, sizeof(req.consulta), "%s", q + 1); }
    if (strlen(alvo) >= sizeof(req.caminho)) { responder_erro_json(fd, 404, "caminho"); goto fim; }
    memcpy(req.caminho, alvo, strlen(alvo) + 1);

    size_t inicioCorpo = (size_t)(fimCab + 4 - buf);
    char valor[64];
    size_t tamCorpo = 0;
    if (cabecalho(buf, "Content-Length", valor, sizeof(valor))) {
        long v = strtol(valor, NULL, 10);
        if (v < 0 || v > HTTP_MAX_CORPO) { recusar(fd, 413, "corpo_grande"); goto fim; }
        tamCorpo = (size_t)v;
    }
    /* Copia o cabecalho antes de ler o resto do corpo */
    char cab[MAX_CABECALHO + 1];
    size_t tamCab = inicioCorpo < sizeof(cab) - 1 ? inicioCorpo : sizeof(cab) - 1;
    memcpy(cab, buf, tamCab);
    cab[tamCab] = '\0';

    while (tam < inicioCorpo + tamCorpo)
        if (!ler_mais(fd, buf, &tam, inicioCorpo + tamCorpo, limite)) goto fim;
    buf[inicioCorpo + tamCorpo] = '\0';
    req.corpo = buf + inicioCorpo;
    req.tamCorpo = tamCorpo;

    if (strncmp(req.caminho, "/api/", 5) == 0) {
        if (!host_permitido(cab)) { responder_erro_json(fd, 403, "host"); goto fim; }
        if (strcmp(req.metodo, "POST") == 0) {
            char tipo[128];
            if (!cabecalho(cab, "Content-Type", tipo, sizeof(tipo)) ||
                strncasecmp(tipo, "application/json", 16) != 0) {
                responder_erro_json(fd, 415, "content_type");
                goto fim;
            }
        } else if (strcmp(req.metodo, "GET") != 0) {
            responder_erro_json(fd, 405, "metodo");
            goto fim;
        }
        Resposta resp = { 200, "application/json; charset=utf-8", NULL, 0 };
        g_api(&req, &resp);
        if (!resp.corpo) responder_erro_json(fd, resp.status == 200 ? 500 : resp.status, "sem_resposta");
        else responder(fd, resp.status, resp.tipo, resp.corpo, resp.tam, 1);
        free(resp.corpo);
    } else if (strcmp(req.metodo, "GET") == 0) {
        servir_arquivo(fd, req.caminho);
    } else {
        responder(fd, 405, "text/plain", "405", 3, 0);
    }

fim:
    hash_apagar(buf, tam);   /* a senha digitada chega neste buffer */
    free(buf);
    encerrar(fd, &g_conexoesAtivas);
    return NULL;
}

/* As vagas acabaram: so avisa. */
static void *atender_lotado(void *arg) {
    int fd = (int)(intptr_t)arg;
    recusar(fd, 503, "ocupado");
    encerrar(fd, &g_recusasAtivas);
    return NULL;
}

/* Entrega a conexao a uma thread propria. 0 se nao deu para cria-la. */
static int abrir_thread(void *(*tarefa)(void *), int fd) {
    pthread_t t;
    pthread_attr_t at;
    pthread_attr_init(&at);
    pthread_attr_setdetachstate(&at, PTHREAD_CREATE_DETACHED);
    pthread_attr_setstacksize(&at, 512 * 1024);
    int criou = pthread_create(&t, &at, tarefa, (void *)(intptr_t)fd) == 0;
    pthread_attr_destroy(&at);
    return criou;
}

int http_servir(const char *host, int porta, const char *pastaWeb, TratadorApi api) {
    snprintf(g_pastaWeb, sizeof(g_pastaWeb), "%s", pastaWeb);
    g_api = api;
    g_porta = porta;
    g_soLocal = strcmp(host, "127.0.0.1") == 0;
    signal(SIGPIPE, SIG_IGN);

    int s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0) { perror("socket"); return 1; }
    int um = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &um, sizeof(um));

    struct sockaddr_in end;
    memset(&end, 0, sizeof(end));
    end.sin_family = AF_INET;
    end.sin_port = htons((unsigned short)porta);
    if (inet_pton(AF_INET, host, &end.sin_addr) != 1) { fprintf(stderr, "host invalido: %s\n", host); close(s); return 1; }

    if (bind(s, (struct sockaddr *)&end, sizeof(end)) < 0) { perror("bind"); close(s); return 1; }
    if (listen(s, 32) < 0) { perror("listen"); close(s); return 1; }

    while (1) {
        int fd = accept(s, NULL, NULL);
        if (fd < 0) {
            if (errno == EINTR) continue;
            perror("accept");
            /* sem descritores ou memoria: da tempo de alguma conexao terminar */
            nanosleep(&(struct timespec){ 0, 100 * 1000 * 1000 }, NULL);
            continue;
        }
        if (fcntl(fd, F_SETFL, O_NONBLOCK) < 0) { close(fd); continue; }   /* sem isso os prazos nao valeriam */

        if (pegar_vaga(&g_conexoesAtivas, MAX_CONEXOES)) {
            if (!abrir_thread(atender, fd)) encerrar(fd, &g_conexoesAtivas);
        } else if (pegar_vaga(&g_recusasAtivas, MAX_RECUSAS)) {
            if (!abrir_thread(atender_lotado, fd)) encerrar(fd, &g_recusasAtivas);
        } else {
            responder_erro_json(fd, 503, "ocupado");
            close(fd);
        }
    }
}
