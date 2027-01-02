/* Partidas por dentro: vagas, contas fora da trava, falhas, corridas entre threads e jogos inteiros (Api.c). */
#define _GNU_SOURCE
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "AdminSim.h"
#include "Aleatorio.h"
#include "ForcaBruta.h"
#include "Hash.h"
#include "teste.h"

/* O Api.c deste teste usa um relogio que da para adiantar e um hash e um sorteio que
   podem falhar; e cada conta pesada anota se foi feita com a trava das partidas fechada. */
static double g_adiantado;
static int g_semHash, g_semSorteio, g_vigiar;
static int g_contas, g_naTrava;
static int trava_fechada(void);
static void anotar_conta(void) { if (g_vigiar) { g_contas++; g_naTrava += trava_fechada(); } }

static int relogio_teste(clockid_t c, struct timespec *t) {
    int r = clock_gettime(c, t);
    t->tv_sec += (time_t)g_adiantado;
    return r;
}
static int hash_teste(const char *senha, HashSenha *h) { anotar_conta(); return g_semHash ? -1 : hash_criar(senha, h); }
static AnaliseSenha analise_teste(const char *senha) { anotar_conta(); return fb_analisar(senha); }
static void admin_teste(const AdConfig *c, AdPartida *p) { anotar_conta(); ad_jogar(c, p); }
static int sorteio_teste(void *b, size_t n) { return g_semSorteio ? -1 : aleatorio_bytes(b, n); }

#define clock_gettime relogio_teste
#define hash_criar hash_teste
#define fb_analisar analise_teste
#define ad_jogar admin_teste
#define aleatorio_bytes sorteio_teste
#include "Api.c"
#undef clock_gettime
#undef hash_criar
#undef fb_analisar
#undef ad_jogar
#undef aleatorio_bytes

static int trava_fechada(void) {
    if (pthread_mutex_trylock(&g_trava) != 0) return 1;
    pthread_mutex_unlock(&g_trava);
    return 0;
}

#define VAGAS 4096
typedef struct { int status; char corpo[32768]; } Volta;

static Volta pedir(const char *metodo, const char *rota, const char *consulta, const char *corpo) {
    Requisicao req;
    Resposta r;
    memset(&req, 0, sizeof(req));
    memset(&r, 0, sizeof(r));
    snprintf(req.metodo, sizeof(req.metodo), "%s", metodo);
    snprintf(req.caminho, sizeof(req.caminho), "%s", rota);
    snprintf(req.consulta, sizeof(req.consulta), "%s", consulta);
    req.corpo = corpo;
    req.tamCorpo = strlen(corpo);
    api_tratar(&req, &r);
    Volta v = { r.status, "" };
    if (r.corpo) snprintf(v.corpo, sizeof(v.corpo), "%.*s", (int)r.tam, r.corpo);
    free(r.corpo);
    return v;
}
static Volta mandar(const char *rota, const char *corpo) { return pedir("POST", rota, "", corpo); }

/* Comeca uma partida e guarda o id dela em 'id' (vazio se nao comecou). Os
   ajustes vao ao acaso, dentro e fora da faixa: so a engenharia social os le. */
static int comecar_em(const char *rota, int dificuldade, char id[33]) {
    char corpo[160];
    int n = snprintf(corpo, sizeof(corpo), "{\"dificuldade\":%d", dificuldade);
    if (aleatorio_int(4))
        n += snprintf(corpo + n, sizeof(corpo) - (size_t)n, ",\"contatos\":%d,\"inteligencia\":%d,\"dialogo\":%d,\"persona\":%d,\"alvo\":%d",
                      aleatorio_int(15) - 2, aleatorio_int(6) - 1, aleatorio_int(5) - 1, aleatorio_int(5) - 1, aleatorio_int(14) - 2);
    snprintf(corpo + n, sizeof(corpo) - (size_t)n, "}");
    Volta v = mandar(rota, corpo);
    const char *p = strstr(v.corpo, "\"sessao\":\"");
    snprintf(id, 33, "%s", p ? p + 10 : "");
    return v.status;
}
static int comecar(const char *rota, char id[33]) { return comecar_em(rota, 0, id); }
static int existe(const char *id) {
    char consulta[64];
    snprintf(consulta, sizeof(consulta), "sessao=%s", id);
    return pedir("GET", "/api/se/vitima/codigo", consulta, "").status == 200;
}
static int enviar_senha(const char *id) {
    char corpo[128];
    snprintf(corpo, sizeof(corpo), "{\"sessao\":\"%s\",\"senha\":\"chuva forte\"}", id);
    return mandar("/api/fb/vitima/enviar", corpo).status;
}
static int abertas(void) {
    int n = 0;
    for (int i = 0; i < MAX_SESSOES; i++) n += g_sessoes[i].usada;
    return n;
}

static const char *const INICIOS[] = {
    "/api/fb/vitima/iniciar", "/api/fb/invasor/iniciar", "/api/sqli/vitima/iniciar", "/api/sqli/invasor/iniciar",
    "/api/dos/vitima/iniciar", "/api/dos/invasor/iniciar", "/api/se/vitima/iniciar", "/api/se/invasor/iniciar"
};
#define QTD_INICIOS (int)(sizeof(INICIOS) / sizeof(INICIOS[0]))
static char g_ids[VAGAS][33];

static void testar_vagas(void) {
    char id[33], acabada[33];
    api_iniciar(0);

    /* cabem 4096 partidas em uso; depois disso ninguem perde a sua, e quem chega recebe 503 */
    CONFERE(comecar("/api/fb/vitima/iniciar", acabada) == 200);
    for (int i = 1; i < VAGAS; i++) CONFERE(comecar("/api/se/vitima/iniciar", g_ids[i]) == 200);
    for (int k = 0; k < QTD_INICIOS; k++) {
        Volta v = mandar(INICIOS[k], "{}");
        CONFERE(v.status == 503 && strcmp(v.corpo, "{\"erro\":\"lotado\"}") == 0);
    }

    /* uma partida que ja acabou cede a vaga na hora, e nenhuma outra */
    CONFERE(enviar_senha(acabada) == 200);
    CONFERE(comecar("/api/se/vitima/iniciar", g_ids[0]) == 200);
    CONFERE(enviar_senha(acabada) == 404);
    CONFERE(comecar("/api/se/vitima/iniciar", id) == 503);
    for (int i = 0; i < VAGAS; i++) CONFERE(existe(g_ids[i]));

    /* cinco minutos sem uso: so entao cede, a mais antiga primeiro */
    g_adiantado += 200;
    for (int i = 0; i < VAGAS; i++) if (i != 7 && i != 9) CONFERE(existe(g_ids[i]));   /* consultar o codigo e usar */
    g_adiantado += 50;
    CONFERE(existe(g_ids[9]));
    g_adiantado += 45;
    CONFERE(comecar("/api/se/vitima/iniciar", id) == 503);    /* a 7 parou ha 295 s */
    g_adiantado += 10;
    CONFERE(comecar("/api/se/vitima/iniciar", id) == 200);
    CONFERE(!existe(g_ids[7]) && existe(g_ids[9]) && existe(id));
    CONFERE(comecar("/api/se/vitima/iniciar", id) == 503);
    int vivas = 0;
    for (int i = 0; i < VAGAS; i++) vivas += existe(g_ids[i]);
    CONFERE(vivas == VAGAS - 1);

    /* uma hora sem uso: a partida expira, mesmo com vagas sobrando */
    g_adiantado += SESSAO_EXPIRA_S + 1;
    CONFERE(comecar("/api/se/vitima/iniciar", id) == 200);
    CONFERE(abertas() == 1 && existe(id));
}

static void testar_contas_fora_da_trava(void) {
    char id[33];
    api_iniciar(0);
    CONFERE(comecar("/api/fb/vitima/iniciar", id) == 200);
    g_vigiar = 1;
    CONFERE(enviar_senha(id) == 200);
    CONFERE(g_contas == 2);
    CONFERE(comecar("/api/fb/invasor/iniciar", id) == 200);
    CONFERE(g_contas == 4);
    CONFERE(mandar("/api/adm/partida", "{\"site\":0,\"linguagem\":0,\"ataques\":[0,1],\"aposta\":1}").status == 200);
    CONFERE(g_contas == 5);
    CONFERE(g_naTrava == 0);
    g_vigiar = 0;
}

static void testar_falhas(void) {
    char id[33], novo[33], corpo[128];
    api_iniciar(0);

    /* sem memoria para o hash: erro 500, e a mesma partida continua valendo depois */
    CONFERE(comecar("/api/fb/vitima/iniciar", id) == 200);
    g_semHash = 1;
    CONFERE(enviar_senha(id) == 500);
    CONFERE(comecar("/api/fb/invasor/iniciar", novo) == 500 && abertas() == 1);
    g_semHash = 0;
    CONFERE(enviar_senha(id) == 200);
    CONFERE(enviar_senha(id) == 409);

    /* sem sorteio seguro: nada comeca nem anda; quando ele volta, a partida esta como estava */
    CONFERE(comecar("/api/dos/vitima/iniciar", id) == 200);
    int antes = abertas();
    g_semSorteio = 1;
    for (int k = 0; k < QTD_INICIOS; k++) CONFERE(mandar(INICIOS[k], "{}").status == 500);
    snprintf(corpo, sizeof(corpo), "{\"sessao\":\"%s\",\"defesas\":[]}", id);
    CONFERE(mandar("/api/dos/vitima/onda", corpo).status == 500);
    CONFERE(mandar("/api/adm/partida", "{\"site\":0,\"linguagem\":0,\"ataques\":[0,1],\"aposta\":1}").status == 500);
    CONFERE(pedir("GET", "/api/estado", "", "").status == 200);
    CONFERE(abertas() == antes);
    g_semSorteio = 0;
    Volta v = mandar("/api/dos/vitima/onda", corpo);
    CONFERE(v.status == 200 && strstr(v.corpo, "\"ondaAtual\":2,") != NULL);
}

#define THREADS 8
static atomic_int g_abriu, g_recusou, g_enviou, g_repetiu, g_estranho;
static char g_disputada[33];
static void *abrir_muitas(void *nada) {
    char id[33];
    for (int i = 0; i < VAGAS / THREADS + 100; i++) {
        int st = comecar(INICIOS[(i % QTD_INICIOS) & ~1], id);   /* so os lados que nao calculam hash */
        if (st == 200) g_abriu++; else if (st == 503) g_recusou++; else g_estranho++;
    }
    return nada;
}
static void *disputar_envio(void *nada) {
    int st = enviar_senha(g_disputada);
    if (st == 200) g_enviou++; else if (st == 409) g_repetiu++; else g_estranho++;
    return nada;
}
static void em_threads(void *(*f)(void *)) {
    pthread_t t[THREADS];
    for (int i = 0; i < THREADS; i++) pthread_create(&t[i], NULL, f, NULL);
    for (int i = 0; i < THREADS; i++) pthread_join(t[i], NULL);
}

static void testar_corridas(void) {
    /* 8 threads disputam as vagas: abrem exatamente 4096 partidas, todas com id diferente */
    api_iniciar(0);
    em_threads(abrir_muitas);
    CONFERE(g_abriu == VAGAS && g_recusou == 800 && g_estranho == 0 && abertas() == VAGAS);

    /* a mesma senha enviada por 8 threads de uma vez: so um envio vale */
    for (int rodada = 0; rodada < 20; rodada++) {
        api_iniciar(0);
        g_enviou = g_repetiu = 0;
        CONFERE(comecar("/api/fb/vitima/iniciar", g_disputada) == 200);
        em_threads(disputar_envio);
        CONFERE(g_enviou == 1 && g_repetiu == THREADS - 1 && g_estranho == 0);
    }
}

static const char *const JOGADAS[QTD_INICIOS][3] = {   /* na ordem de INICIOS */
    { "/api/fb/vitima/enviar" }, { "/api/fb/invasor/atacar" }, { "/api/sqli/vitima/rodada" }, { "/api/sqli/invasor/acao" },
    { "/api/dos/vitima/onda" }, { "/api/dos/invasor/onda" },
    { "/api/se/vitima/responder", "/api/se/vitima/verificar", "/api/se/vitima/denunciar" }, { "/api/se/invasor/responder" }
};

/* Um lance ao acaso, de -1 a 8: bom, repetido ou impossivel. */
static Volta jogar_ao_acaso(int k, const char *id) {
    int a = aleatorio_int(10) - 1, b = aleatorio_int(10) - 1, c = aleatorio_int(10) - 1;
    int contato = aleatorio_int(SE_C_TOTAL + 2) - 1;
    char corpo[512];
    snprintf(corpo, sizeof(corpo), "{\"sessao\":\"%s\",\"senha\":\"lua %d%d\",\"classes\":%d,\"compMin\":%d,\"compMax\":%d,"
             "\"tecnica\":%d,\"contato\":%d,\"slot\":%d,\"comprar\":[%d,%d,%d],\"defesas\":[%d,%d,%d],\"alocacao\":[%d,%d,%d]}",
             id, a, b, a, b, c, a, contato, c, a, b, c, a, b, c, a, b, c);
    return mandar(JOGADAS[k][aleatorio_int(JOGADAS[k][1] ? 3 : 1)], corpo);
}

/* Partidas dos cinco modos, do comeco ao fim: todas acabam, com o resultado para o placar.
   Os sanitizadores acusam qualquer acesso fora dos vetores das simulacoes. */
static void testar_partidas_inteiras(void) {
    char id[33], texto[128];
    api_iniciar(0);
    for (int k = 0; k < QTD_INICIOS; k++) {
        for (int p = 0; p < 100; p++) {
            Volta v = { 0, "" };
            int fim = 0;
            CONFERE(comecar_em(INICIOS[k], p % DIF_TOTAL, id) == 200);
            for (int i = 0; i < 1000 && !fim; i++) {
                v = jogar_ao_acaso(k, id);
                CONFERE(v.status == 200 || v.status == 400 || v.status == 409);
                json_ler_bool(v.corpo, "fim", &fim);
            }
            snprintf(texto, sizeof(texto), "\"modo\":%d,\"ataque\":%d,\"dificuldade\":%d,", k % 2, k / 2, p % DIF_TOTAL);
            CONFERE(fim && strstr(v.corpo, texto));
            CONFERE(jogar_ao_acaso(k, id).status >= 400);
        }
    }
    for (int i = 0; i < AD_S_TOTAL * AD_L_TOTAL * AD_A_TOTAL * AD_A_TOTAL; i++) {
        int a = i % AD_A_TOTAL, b = i / AD_A_TOTAL % AD_A_TOTAL, l = i / (AD_A_TOTAL * AD_A_TOTAL);
        snprintf(texto, sizeof(texto), a == b ? "{\"site\":%d,\"linguagem\":%d,\"aposta\":%d,\"ataques\":[%d]}"
                 : "{\"site\":%d,\"linguagem\":%d,\"aposta\":%d,\"ataques\":[%d,%d]}", l % AD_S_TOTAL, l / AD_S_TOTAL, i % 3 - 1, a, b);
        Volta v = mandar("/api/adm/partida", texto);
        CONFERE(v.status == 200 && strstr(v.corpo, "\"modo\":2,"));
    }
}

int main(void) {
    testar_partidas_inteiras();
    testar_contas_fora_da_trava();
    testar_falhas();
    testar_vagas();
    testar_corridas();
    return g_falhas != 0;
}
