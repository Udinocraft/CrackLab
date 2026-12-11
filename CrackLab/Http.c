/*
 * Http.c - ver Http.h.
 */
#define _POSIX_C_SOURCE 200809L
#include "Http.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <errno.h>
#include <signal.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define MAX_CABECALHO 8192
#define MAX_ARQUIVO (8 * 1024 * 1024)
#define MAX_CONEXOES 64

static char g_pastaWeb[1024];
static TratadorApi g_api;
static int g_porta;
static int g_soLocal = 1;   /* escutando so em 127.0.0.1: confere o Host */
static volatile int g_conexoesAtivas = 0;
static pthread_mutex_t g_travaConexoes = PTHREAD_MUTEX_INITIALIZER;

typedef struct { int fd; } Conexao;

/* ------------------------------ utilidades ------------------------------ */

static int enviar_tudo(int fd, const char *buf, size_t n) {
    while (n > 0) {
        ssize_t e = send(fd, buf, n, MSG_NOSIGNAL);
        if (e < 0) { if (errno == EINTR) continue; return -1; }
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

static void *atender(void *arg) {
    Conexao *c = (Conexao *)arg;
    int fd = c->fd;
    free(c);

    struct timeval tv = { 10, 0 };
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

    char *buf = malloc(MAX_CABECALHO + HTTP_MAX_CORPO + 1);
    if (!buf) goto fim;
    size_t tam = 0;
    char *fimCab = NULL;

    while (tam < MAX_CABECALHO) {
        ssize_t r = recv(fd, buf + tam, MAX_CABECALHO - tam, 0);
        if (r <= 0) goto fim;
        tam += (size_t)r;
        buf[tam] = '\0';
        if ((fimCab = strstr(buf, "\r\n\r\n")) != NULL) break;
    }
    if (!fimCab) { responder_erro_json(fd, 413, "cabecalho_grande"); goto fim; }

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
        if (v < 0 || v > HTTP_MAX_CORPO) { responder_erro_json(fd, 413, "corpo_grande"); goto fim; }
        tamCorpo = (size_t)v;
    }
    /* Copia o cabecalho antes de ler o resto do corpo */
    char cab[MAX_CABECALHO + 1];
    size_t tamCab = inicioCorpo < sizeof(cab) - 1 ? inicioCorpo : sizeof(cab) - 1;
    memcpy(cab, buf, tamCab);
    cab[tamCab] = '\0';

    while (tam < inicioCorpo + tamCorpo) {
        ssize_t r = recv(fd, buf + tam, inicioCorpo + tamCorpo - tam, 0);
        if (r <= 0) goto fim;
        tam += (size_t)r;
    }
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
    free(buf);
    close(fd);
    pthread_mutex_lock(&g_travaConexoes);
    g_conexoesAtivas--;
    pthread_mutex_unlock(&g_travaConexoes);
    return NULL;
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
        if (fd < 0) { if (errno == EINTR) continue; perror("accept"); continue; }

        pthread_mutex_lock(&g_travaConexoes);
        int cheio = g_conexoesAtivas >= MAX_CONEXOES;
        if (!cheio) g_conexoesAtivas++;
        pthread_mutex_unlock(&g_travaConexoes);
        if (cheio) { responder_erro_json(fd, 503, "ocupado"); close(fd); continue; }

        Conexao *c = malloc(sizeof(Conexao));
        if (!c) { close(fd); continue; }
        c->fd = fd;
        pthread_t t;
        pthread_attr_t at;
        pthread_attr_init(&at);
        pthread_attr_setdetachstate(&at, PTHREAD_CREATE_DETACHED);
        pthread_attr_setstacksize(&at, 512 * 1024);
        if (pthread_create(&t, &at, atender, c) != 0) {
            free(c);
            close(fd);
            pthread_mutex_lock(&g_travaConexoes);
            g_conexoesAtivas--;
            pthread_mutex_unlock(&g_travaConexoes);
        }
        pthread_attr_destroy(&at);
    }
}
