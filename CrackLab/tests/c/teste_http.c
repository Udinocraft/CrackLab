/* Prazos, envios parciais, vagas e limpeza da memoria do servidor HTTP.
 *
 * Inclui o proprio Http.c para trocar algumas chamadas do sistema: o relogio
 * dele anda 20 vezes mais rapido (os prazos sao os de verdade, mas 10 s
 * passam em 0,5 s), send() pode devolver o que o teste quiser e malloc()
 * pode falhar. */
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

#define RAPIDO 20

static int clock_teste(clockid_t id, struct timespec *t);
static int poll_teste(struct pollfd *p, nfds_t n, int ms);
static ssize_t send_teste(int fd, const void *buf, size_t n, int opcoes);
static void *malloc_teste(size_t n);
static void free_teste(void *p);
#define clock_gettime clock_teste
#define poll poll_teste
#define send send_teste
#define malloc malloc_teste
#define free free_teste
#include "Http.c"
#undef clock_gettime
#undef poll
#undef send
#undef malloc
#undef free

#include "teste.h"

#define SENHA "minha-SENHA-secreta"

/* ------------------------- chamadas trocadas ------------------------- */

static int clock_teste(clockid_t id, struct timespec *t) {
    int r = clock_gettime(id, t);
    long long ns = (t->tv_sec * 1000000000LL + t->tv_nsec) * RAPIDO;
    t->tv_sec = (time_t)(ns / 1000000000LL);
    t->tv_nsec = (long)(ns % 1000000000LL);
    return r;
}

static int poll_teste(struct pollfd *p, nfds_t n, int ms) {
    return poll(p, n, ms < 0 ? ms : (ms + RAPIDO - 1) / RAPIDO);
}

static enum { ENVIO_NORMAL, ENVIO_AOS_POUCOS, ENVIO_ZERO } g_envio;

static ssize_t send_teste(int fd, const void *buf, size_t n, int opcoes) {
    static unsigned vez;
    if (g_envio == ENVIO_ZERO) return 0;
    if (g_envio == ENVIO_AOS_POUCOS) {
        vez++;
        if (vez % 3 == 1) { errno = EINTR; return -1; }
        if (vez % 3 == 2) { errno = EAGAIN; return -1; }
        if (n > 777) n = 777;
    }
    return send(fd, buf, n, opcoes);
}

/* Guarda o tamanho dos blocos do servidor para procurar a senha neles na hora do free. */
static pthread_mutex_t g_travaTeste = PTHREAD_MUTEX_INITIALIZER;
static struct { char *p; size_t n; } g_blocos[256];
static int g_semMemoria, g_senhasDeixadas, g_blocosComSenhaApagados;

static void *malloc_teste(size_t n) {
    if (g_semMemoria) { errno = ENOMEM; return NULL; }
    char *p = malloc(n);
    pthread_mutex_lock(&g_travaTeste);
    for (int i = 0; p && i < 256; i++)
        if (!g_blocos[i].p) { g_blocos[i].p = p; g_blocos[i].n = n; memset(p, 0, n); break; }
    pthread_mutex_unlock(&g_travaTeste);
    return p;
}

static void free_teste(void *p) {
    pthread_mutex_lock(&g_travaTeste);
    for (int i = 0; p && i < 256; i++) {
        if (g_blocos[i].p != p) continue;
        for (size_t k = 0; k + 5 <= g_blocos[i].n; k++)
            if (memcmp(g_blocos[i].p + k, "SENHA", 5) == 0) { g_senhasDeixadas++; break; }
        g_blocos[i].p = NULL;
    }
    pthread_mutex_unlock(&g_travaTeste);
    free(p);
}

/* ------------------------------ cliente ------------------------------ */

static int g_portaTeste;

static double agora(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec / 1e9; }
static void dormir(double s) { nanosleep(&(struct timespec){ (time_t)s, (long)((s - (time_t)s) * 1e9) }, NULL); }

static int conectar(void) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in e = { .sin_family = AF_INET, .sin_port = htons((unsigned short)g_portaTeste) };
    inet_pton(AF_INET, "127.0.0.1", &e.sin_addr);
    struct timeval tv = { 5, 0 };
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    if (connect(fd, (struct sockaddr *)&e, sizeof(e)) != 0) { close(fd); return -1; }
    return fd;
}

static int mandar(int fd, const char *s) { size_t n = strlen(s); return send(fd, s, n, MSG_NOSIGNAL) == (ssize_t)n; }

/* Le a resposta ate a conexao acabar. */
static const char *ler_tudo(int fd) {
    static char r[200000];
    size_t n = 0;
    ssize_t k;
    while (n < sizeof(r) - 1 && (k = recv(fd, r + n, sizeof(r) - 1 - n, 0)) > 0) n += (size_t)k;
    r[n] = '\0';
    return r;
}

static const char *cabecalho_post(size_t corpo) {
    static char c[300];
    snprintf(c, sizeof(c), "POST /api/eco HTTP/1.1\r\nHost: localhost:%d\r\nContent-Type: application/json\r\nContent-Length: %zu\r\n\r\n", g_portaTeste, corpo);
    return c;
}

/* Pedido inteiro de uma vez; devolve 1 se a resposta trouxe 'esperado'. */
static int pedir(const char *corpo, const char *esperado) {
    int fd = conectar();
    mandar(fd, cabecalho_post(strlen(corpo)));
    mandar(fd, corpo);
    int ok = strstr(ler_tudo(fd), esperado) != NULL;
    close(fd);
    return ok;
}

/* Manda 'texto' um byte por vez, sem parar, e mede quanto o servidor aguenta. */
static double conta_gotas(const char *inicio, const char *texto, const char **resposta) {
    int fd = conectar();
    mandar(fd, inicio);
    fcntl(fd, F_SETFL, O_NONBLOCK);
    double t0 = agora(), t = 0;
    static char r[2000];
    ssize_t k = -1;
    for (size_t i = 0; t < 3; i++) {
        send(fd, &texto[i % strlen(texto)], 1, MSG_NOSIGNAL);
        k = recv(fd, r, sizeof(r) - 1, 0);
        t = agora() - t0;
        if (k >= 0 || errno != EAGAIN) break;
        dormir(0.01);
    }
    r[k > 0 ? k : 0] = '\0';
    *resposta = r;
    close(fd);
    return t;
}

static void api_eco(const Requisicao *req, Resposta *resp) {
    resp->corpo = malloc(req->tamCorpo + 20);
    resp->tam = (size_t)sprintf(resp->corpo, "{\"tamanho\":%zu}", req->tamCorpo);
}

static void *servidor(void *arg) { (void)arg; http_servir("127.0.0.1", g_portaTeste, ".", api_eco); return NULL; }

/* ---------------------------- envio direto ---------------------------- */

typedef struct { int fd; size_t lidos; int aosPoucos, certo; atomic_int parar; } Leitor;

static void *ler_do_par(void *arg) {
    Leitor *l = arg;
    char b[4096];
    ssize_t k;
    l->certo = 1;
    while (!l->parar && (k = recv(l->fd, b, l->aosPoucos ? 1 : sizeof(b), 0)) > 0) {
        for (ssize_t i = 0; i < k; i++) if (b[i] != (char)((l->lidos + (size_t)i) * 7)) l->certo = 0;
        l->lidos += (size_t)k;
        if (l->aosPoucos) dormir(0.005);
    }
    return NULL;
}

/* Envia n bytes a um leitor (NULL = ninguem le); devolve o que enviar_tudo devolveu. */
static int enviar_par(size_t n, Leitor *l, double *demora) {
    int par[2];
    socketpair(AF_UNIX, SOCK_STREAM, 0, par);
    fcntl(par[0], F_SETFL, O_NONBLOCK);
    char *dados = malloc(n);
    for (size_t i = 0; i < n; i++) dados[i] = (char)(i * 7);
    pthread_t t;
    if (l) { l->fd = par[1]; pthread_create(&t, NULL, ler_do_par, l); }
    double t0 = agora();
    int r = enviar_tudo(par[0], dados, n);
    *demora = agora() - t0;
    close(par[0]);
    if (l) { l->parar = l->aosPoucos; pthread_join(t, NULL); }
    close(par[1]);
    free(dados);
    return r;
}

static void testar_envio(void) {
    double t;
    Leitor l = { 0 };
    CONFERE(enviar_par(300000, &l, &t) == 0 && l.lidos == 300000 && l.certo);

    /* EINTR, EAGAIN e pedacos de 777 bytes no caminho: chega tudo, uma vez so */
    g_envio = ENVIO_AOS_POUCOS;
    l.lidos = 0;
    CONFERE(enviar_par(300000, &l, &t) == 0 && l.lidos == 300000 && l.certo);

    /* send() sem progresso nao vira laco infinito */
    g_envio = ENVIO_ZERO;
    CONFERE(enviar_par(1000, NULL, &t) != 0 && t < 0.5);
    g_envio = ENVIO_NORMAL;

    /* ninguem le: desiste em 30 s (1,5 s aqui) */
    CONFERE(enviar_par(8 << 20, NULL, &t) != 0);
    CONFERE(t > 1.3 && t < 2.5);

    /* ler um byte de vez em quando nao renova o prazo */
    l.aosPoucos = 1;
    CONFERE(enviar_par(8 << 20, &l, &t) != 0);
    CONFERE(t > 1.3 && t < 2.5);
}

/* ------------------------------ servidor ------------------------------ */

static void testar_prazo_do_pedido(void) {
    const char *r;
    double t = conta_gotas("POST /api/eco HTTP/1.1\r\n", "X-Enche: linguica\r\n", &r);   /* cabecalho sem fim */
    CONFERE(t > 0.4 && t < 1.0);
    CONFERE(strstr(r, "408") && strstr(r, "tempo"));

    char inicio[400];
    snprintf(inicio, sizeof(inicio), "%s{\"senha\":\"" SENHA, cabecalho_post(60000));        /* corpo sem fim */
    t = conta_gotas(inicio, "abc", &r);
    CONFERE(t > 0.4 && t < 1.0);
    CONFERE(strstr(r, "408") && strstr(r, "tempo"));

    int fd = conectar();                                                                     /* nada chega */
    double t0 = agora();
    CONFERE(ler_tudo(fd)[0] == '\0');
    t = agora() - t0;
    CONFERE(t > 0.4 && t < 1.0);
    close(fd);

    fd = conectar();                                                                         /* em pedacos, mas a tempo */
    const char *cab = cabecalho_post(11);
    send(fd, cab, 30, MSG_NOSIGNAL); dormir(0.1);
    mandar(fd, cab + 30); dormir(0.1);
    mandar(fd, "{\"a\":"); dormir(0.1);
    mandar(fd, "\"xyz\"}");
    CONFERE(strstr(ler_tudo(fd), "{\"tamanho\":11}"));
    close(fd);
}

static void testar_limpeza(void) {
    g_senhasDeixadas = 0;
    CONFERE(pedir("{\"senha\":\"" SENHA "\"}", "200 OK"));

    int fd = conectar();   /* desiste no meio do corpo */
    mandar(fd, cabecalho_post(500));
    mandar(fd, "{\"senha\":\"" SENHA "\"");
    dormir(0.1);
    close(fd);

    fd = conectar();       /* manda mais do que anunciou */
    mandar(fd, cabecalho_post(2));
    mandar(fd, "{}" SENHA);
    ler_tudo(fd);
    close(fd);
    dormir(0.2);
    CONFERE(g_senhasDeixadas == 0);
}

static void testar_sem_memoria(void) {
    g_semMemoria = 1;
    for (int i = 0; i < 70; i++) {   /* mais do que as 64 vagas */
        int fd = conectar();
        mandar(fd, cabecalho_post(2));
        mandar(fd, "{}");
        ler_tudo(fd);
        close(fd);
    }
    g_semMemoria = 0;
    CONFERE(pedir("{}", "200 OK"));
}

static void testar_vagas(void) {
    int presos[64], recusados = 0;
    for (int i = 0; i < 64; i++) { presos[i] = conectar(); dormir(0.001); }   /* no ritmo do accept() */
    dormir(0.05);
    char metade[20001];
    memset(metade, 'y', 20000);
    metade[20000] = '\0';
    for (int i = 0; i < 5; i++) {   /* o corpo ainda vem depois da recusa: ela nao pode se perder */
        int fd = conectar();
        mandar(fd, cabecalho_post(40000));
        dormir(0.01);
        int mandou = mandar(fd, metade);
        dormir(0.01);
        mandou = mandar(fd, metade) && mandou;
        const char *r = ler_tudo(fd);
        recusados += mandou && strstr(r, "503") && strstr(r, "ocupado");
        close(fd);
    }
    CONFERE(recusados == 5);
    for (int i = 0; i < 64; i++) close(presos[i]);
    dormir(0.2);
    CONFERE(pedir("{}", "200 OK"));

    int fd = conectar();            /* corpo maior que o limite: a resposta tambem chega */
    mandar(fd, cabecalho_post(100000));
    dormir(0.01);
    CONFERE(mandar(fd, metade));
    dormir(0.01);
    CONFERE(mandar(fd, metade));
    CONFERE(strstr(ler_tudo(fd), "413") != NULL);
    close(fd);
}

int main(void) {
    setvbuf(stdout, NULL, _IOLBF, 0);
    signal(SIGPIPE, SIG_IGN);
    alarm(60);

    int s = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in e = { .sin_family = AF_INET };
    socklen_t te = sizeof(e);
    inet_pton(AF_INET, "127.0.0.1", &e.sin_addr);
    bind(s, (struct sockaddr *)&e, te);
    getsockname(s, (struct sockaddr *)&e, &te);
    g_portaTeste = ntohs(e.sin_port);
    close(s);
    pthread_t t;
    pthread_create(&t, NULL, servidor, NULL);
    for (int i = 0, fd; i < 100; i++) { if ((fd = conectar()) >= 0) { close(fd); break; } dormir(0.02); }

    testar_prazo_do_pedido();
    testar_limpeza();
    testar_sem_memoria();
    testar_vagas();
    dormir(0.5);
    CONFERE(g_conexoesAtivas == 0);
    testar_envio();
    return g_falhas != 0;
}
