/*
 * Api.c - rotas JSON do CrackLab. Ver Api.h.
 */
#define _POSIX_C_SOURCE 200809L
#include "Api.h"
#include "Json.h"
#include "Config.h"
#include "Placar.h"
#include "Hash.h"
#include "ForcaBruta.h"
#include "SqlSim.h"
#include "DosSim.h"
#include "EngSocial.h"
#include "AdminSim.h"
#include "Aleatorio.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <pthread.h>

#define VERSAO "3.0"
#define MAX_SESSOES 4096
#define SESSAO_EM_USO_S 300   /* usada ha menos do que isso: ninguem toma a vaga dela */
#define SESSAO_EXPIRA_S 3600
#define TAM_SENHA 512     /* a tela aceita 128 caracteres: ate 384 bytes em UTF-8 */
#define FOLGA_PRAZO 1.5   /* segundos de tolerancia (latencia da rede/animacao) */

/* ------------------------------- sessoes ------------------------------- */

typedef enum {
    S_FB_VIT, S_FB_INV, S_SQ_VIT, S_SQ_INV, S_DS_VIT, S_DS_INV, S_SE_VIT, S_SE_INV
} TipoSessao;

typedef struct {
    int enviada;
} FbVitima;

typedef struct {
    char senha[32];          /* senha do bot: so revelada no fim */
    AnaliseSenha analise;
    HashSenha hash;
    int jogado;
} FbInvasor;

typedef struct {
    int usada;
    char id[33];
    TipoSessao tipo;
    Dificuldade dif;
    double ultimoUso;
    double prazo;            /* fim da decisao atual (relogio monotonico) */
    char usuario[TAM_USUARIO];
    int registrada;
    unsigned int semente2fa; /* eng. social: gera o codigo 2FA do painel */
    union {
        FbVitima fbv;
        FbInvasor fbi;
        SqlVitima sqv;
        SqlInvasor sqi;
        DosJogo ds;
        SeVitima sev;
        SeInvasor sei;
    } u;
} Sessao;

static Sessao g_sessoes[MAX_SESSOES];
static pthread_mutex_t g_trava = PTHREAD_MUTEX_INITIALIZER;
static int g_salvarHistorico = 1; /* so no modo local: no modo publico o placar fica no navegador */

static void erro(Resposta *r, int status, const char *codigo);

static double agora(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + (double)t.tv_nsec / 1e9;
}

/* Abre uma partida (chamar com a trava). Sem vaga livre, usa a da mais
   antiga entre as que ja acabaram ou, se nao houver, entre as paradas
   ha mais de 5 minutos: partida em uso nunca e apagada. NULL = nao
   abriu, e o erro ja esta em 'r'. */
static Sessao *sessao_nova(TipoSessao tipo, const char *usuario, Dificuldade dif, Resposta *r) {
    double t = agora();
    Sessao *livre = NULL, *acabada = NULL, *parada = NULL;
    for (int i = 0; i < MAX_SESSOES; i++) {
        Sessao *s = &g_sessoes[i];
        double semUso = t - s->ultimoUso;
        if (s->usada && semUso > SESSAO_EXPIRA_S) s->usada = 0;
        if (!s->usada) livre = s;
        else if (s->registrada) { if (!acabada || s->ultimoUso < acabada->ultimoUso) acabada = s; }
        else if (semUso > SESSAO_EM_USO_S) { if (!parada || s->ultimoUso < parada->ultimoUso) parada = s; }
    }
    Sessao *s = livre ? livre : acabada ? acabada : parada;
    if (!s) { erro(r, 503, "lotado"); return NULL; }

    struct { unsigned char id[16]; unsigned int semente2fa; } sorteio;
    if (aleatorio_bytes(&sorteio, sizeof(sorteio)) != 0) { r->status = 500; return NULL; }

    hash_apagar(s, sizeof(*s));
    s->usada = 1;
    s->tipo = tipo;
    s->dif = dif;
    s->ultimoUso = t;
    for (int i = 0; i < 16; i++) snprintf(s->id + i * 2, 3, "%02x", sorteio.id[i]);
    s->semente2fa = sorteio.semente2fa;
    snprintf(s->usuario, sizeof(s->usuario), "%s", (usuario && usuario[0]) ? usuario : "-");
    return s;
}

static Sessao *sessao_achar(const char *id, TipoSessao tipo) {
    if (!id || strlen(id) != 32) return NULL;
    for (int i = 0; i < MAX_SESSOES; i++) {
        Sessao *s = &g_sessoes[i];
        if (s->usada && s->tipo == tipo && strcmp(s->id, id) == 0) {
            s->ultimoUso = agora();
            return s;
        }
    }
    return NULL;
}

static void definir_prazo(Sessao *s) { s->prazo = agora() + config_tempo_de(s->dif) + FOLGA_PRAZO; }
static int atrasado(const Sessao *s) { return agora() > s->prazo; }

/* usuarioVenceu = -1: partida sem vencedor para o jogador (modo
   Administrador sem aposta). */
static void registrar_partida(const char *usuario, Modo modo, int ataque, int dif,
                              int usuarioVenceu, int ataqueVenceu, double pontos) {
    Partida p;
    memset(&p, 0, sizeof(p));
    p.quando = (long long)time(NULL);
    p.modo = modo;
    p.ataque = ataque;
    p.dificuldade = dif;
    p.usuarioVenceu = usuarioVenceu;
    p.ataqueVenceu = ataqueVenceu;
    p.pontos = pontos;
    snprintf(p.usuario, sizeof(p.usuario), "%s", usuario);
    if (g_salvarHistorico) placar_registrar(&p);
}

static void registrar(Sessao *s, Modo modo, TipoAtaque ataque, int jogadorVenceu, double pontos) {
    if (s->registrada) return;
    s->registrada = 1;
    registrar_partida(s->usuario, modo, ataque, s->dif, jogadorVenceu,
                      (modo == MODO_INVASOR) ? jogadorVenceu : !jogadorVenceu, pontos);
}

/* A dificuldade vem em cada partida (cada jogador escolhe a sua no
   navegador). Sem o campo, vale a padrao (Easy). */
static Dificuldade dif_do_pedido(const Requisicao *req) {
    long long d;
    if (json_ler_int(req->corpo, "dificuldade", &d)) return config_validar((int)d);
    return config_dificuldade();
}

/* ------------------------------ respostas ------------------------------ */

static void enviar_json(Resposta *r, Json *j, int status) {
    if (j->erro || !j->dados) { json_liberar(j); r->status = 500; return; }
    r->status = status;
    r->corpo = j->dados;
    r->tam = j->tam;
    j->dados = NULL; /* posse passa para a resposta */
}

static void erro(Resposta *r, int status, const char *codigo) {
    Json j;
    json_iniciar(&j);
    json_abre_obj(&j, NULL);
    json_str(&j, "erro", codigo);
    json_fecha_obj(&j);
    enviar_json(r, &j, status);
}

static Modo modo_de(TipoSessao t) {
    return (t == S_FB_INV || t == S_SQ_INV || t == S_DS_INV || t == S_SE_INV) ? MODO_INVASOR : MODO_VITIMA;
}

static TipoAtaque ataque_de(TipoSessao t) {
    switch (t) {
        case S_FB_VIT: case S_FB_INV: return ATQ_FORCA_BRUTA;
        case S_SQ_VIT: case S_SQ_INV: return ATQ_SQL_INJECTION;
        case S_DS_VIT: case S_DS_INV: return ATQ_DOS;
        default: return ATQ_ENG_SOCIAL;
    }
}

/* No fim da partida devolve o resultado para o navegador guardar no
   placar do jogador (localStorage). */
static void escrever_fim(Json *j, const Sessao *s, int fim, int venceu) {
    json_bool(j, "fim", fim);
    if (fim) {
        Modo m = modo_de(s->tipo);
        json_bool(j, "venceu", venceu);
        json_abre_obj(j, "partida");
        json_int(j, "quando", (long long)time(NULL));
        json_int(j, "modo", m);
        json_int(j, "ataque", ataque_de(s->tipo));
        json_int(j, "dificuldade", s->dif);
        json_bool(j, "venceu", venceu);
        json_bool(j, "ataqueVenceu", m == MODO_INVASOR ? venceu : !venceu);
        json_str(j, "usuario", s->usuario);
        json_fecha_obj(j);
    }
}

/* ------------------------------- estado ------------------------------- */

static void escrever_estado(Json *j) {
    json_abre_obj(j, NULL);
    json_str(j, "versao", VERSAO);
    json_int(j, "dificuldade", config_dificuldade()); /* padrao */
    json_abre_arr(j, "dificuldades");
    for (int d = 0; d < DIF_TOTAL; d++) {
        json_abre_obj(j, NULL);
        json_int(j, "id", d);
        json_str(j, "nome", config_nome((Dificuldade)d));
        json_int(j, "tempo", config_tempo_de((Dificuldade)d));
        json_bool(j, "indicadorForca", config_mostrar_indicador_forca((Dificuldade)d));
        json_int(j, "contatos", se_contatos_padrao((Dificuldade)d));
        json_bool(j, "sorteiaAlvo", se_sorteia_alvo((Dificuldade)d));
        json_fecha_obj(j);
    }
    json_fecha_arr(j);
    json_abre_obj(j, "social");   /* engenharia social: ajustes possiveis e alvos do Invasor */
    json_int(j, "contatosMin", SE_CONTATOS_MIN);
    json_int(j, "contatosMax", SE_CONTATOS_MAX);
    json_abre_arr(j, "alvos");
    for (int a = 0; a < SE_A_TOTAL; a++) {
        json_abre_obj(j, NULL);
        json_str(j, "nome", se_nome_alvo(a));
        json_int(j, "resistencia", se_alvo_resistencia(a));
        json_fecha_obj(j);
    }
    json_fecha_arr(j);
    json_fecha_obj(j);
    json_abre_obj(j, "argon2");
    json_int(j, "t", ARGON2_JOGO_T);
    json_int(j, "m", ARGON2_JOGO_M);
    json_int(j, "p", ARGON2_JOGO_P);
    json_int(j, "prodT", ARGON2_PROD_T);
    json_int(j, "prodM", ARGON2_PROD_M);
    json_num(j, "taxaLocal", fb_taxa_argon_local());
    json_num(j, "taxaShaLocal", fb_taxa_sha_local());
    json_num(j, "multInvasor", fb_multiplicador_invasor());
    json_num(j, "janelaInvasor", fb_janela_invasor());
    json_num(j, "janelaVitima", FB_JANELA_SEGUNDOS);
    json_abre_arr(j, "multVitima");
    for (int d = 0; d < DIF_TOTAL; d++) json_num(j, NULL, fb_multiplicador_atacante((Dificuldade)d));
    json_fecha_arr(j);
    json_fecha_obj(j);
    json_fecha_obj(j);
}

static void rota_estado(Resposta *r) {
    Json j;
    json_iniciar(&j);
    escrever_estado(&j);
    enviar_json(r, &j, 200);
}

/* --------------------------- FORCA BRUTA --------------------------- */

static void escrever_analise(Json *j, const char *chave, const AnaliseSenha *a) {
    json_abre_obj(j, chave);
    json_int(j, "comprimento", a->comprimento);
    json_int(j, "classes", a->classes);
    json_int(j, "alfabeto", a->tamanhoAlfabeto);
    json_int(j, "padroes", a->padroes);
    json_num(j, "log10Combinacoes", a->log10Combinacoes);
    json_num(j, "bits", a->bitsEntropia);
    json_int(j, "pontuacao", a->pontuacao);
    json_int(j, "classificacao", a->classificacao);
    json_fecha_obj(j);
}

static void escrever_sim(Json *j, const char *chave, const SimulacaoForca *s) {
    json_abre_obj(j, chave);
    json_num(j, "taxaArgon", s->taxaArgon);
    json_num(j, "taxaArgonProd", s->taxaArgonProd);
    json_num(j, "taxaSha", s->taxaSha);
    json_num(j, "segArgon", s->segArgon);
    json_num(j, "segArgonProd", s->segArgonProd);
    json_num(j, "segSha", s->segSha);
    json_num(j, "janela", s->janela);
    json_bool(j, "quebrada", s->quebrada);
    json_num(j, "fracao", s->fracaoPercorrida);
    json_fecha_obj(j);
}

static void rota_fb_forca(const Requisicao *req, Resposta *r) {
    char senha[TAM_SENHA] = "";
    if (!json_ler_str(req->corpo, "senha", senha, sizeof(senha))) {
        hash_apagar(senha, sizeof(senha));   /* o JSON pode ter quebrado depois de copiar um pedaco */
        erro(r, 400, "senha");
        return;
    }
    Json j;
    json_iniciar(&j);
    json_abre_obj(&j, NULL);
    if (config_mostrar_indicador_forca(dif_do_pedido(req))) {
        AnaliseSenha a = fb_analisar(senha);
        json_bool(&j, "oculto", 0);
        escrever_analise(&j, "analise", &a);
    } else {
        json_bool(&j, "oculto", 1);
    }
    json_fecha_obj(&j);
    hash_apagar(senha, sizeof(senha));
    enviar_json(r, &j, 200);
}

static void rota_fb_vitima_iniciar(const Requisicao *req, Resposta *r) {
    char usuario[TAM_USUARIO] = "";
    json_ler_str(req->corpo, "usuario", usuario, sizeof(usuario));
    pthread_mutex_lock(&g_trava);
    Sessao *s = sessao_nova(S_FB_VIT, usuario, dif_do_pedido(req), r);
    if (!s) { pthread_mutex_unlock(&g_trava); return; }
    definir_prazo(s);
    Json j;
    json_iniciar(&j);
    json_abre_obj(&j, NULL);
    json_str(&j, "sessao", s->id);
    json_int(&j, "tempo", config_tempo_de(s->dif));
    json_int(&j, "dificuldade", s->dif);
    json_bool(&j, "indicador", config_mostrar_indicador_forca(s->dif));
    json_fecha_obj(&j);
    pthread_mutex_unlock(&g_trava);
    enviar_json(r, &j, 200);
}

static void rota_fb_vitima_enviar(const Requisicao *req, Resposta *r) {
    char id[40] = "";
    json_ler_str(req->corpo, "sessao", id, sizeof(id));

    /* Com a trava, so reserva o envio e copia a partida. A analise e o
       hash, que sao lentos, usam a copia e nao fazem ninguem esperar. */
    Sessao minha;
    int esgotou = 0;
    pthread_mutex_lock(&g_trava);
    Sessao *s = sessao_achar(id, S_FB_VIT);
    int recusa = !s ? 404 : s->u.fbv.enviada ? 409 : 0;
    if (!recusa) {
        minha = *s;
        esgotou = atrasado(s);
        s->u.fbv.enviada = 1;
        s->registrada = 1;
    }
    pthread_mutex_unlock(&g_trava);
    if (recusa) { erro(r, recusa, recusa == 404 ? "sessao" : "ja_enviada"); return; }

    char senha[TAM_SENHA] = "";
    json_ler_str(req->corpo, "senha", senha, sizeof(senha));

    Json j;
    json_iniciar(&j);
    json_abre_obj(&j, NULL);

    if (esgotou || senha[0] == '\0') {
        json_bool(&j, "tempoEsgotado", 1);
        registrar(&minha, MODO_VITIMA, ATQ_FORCA_BRUTA, 0, 0);
        escrever_fim(&j, &minha, 1, 0);
    } else {
        HashSenha h;
        AnaliseSenha a = fb_analisar(senha);
        if (hash_criar(senha, &h) != 0) {
            /* falhou aqui, e nao no jogador: a partida volta a aceitar a senha */
            hash_apagar(senha, sizeof(senha));
            pthread_mutex_lock(&g_trava);
            s = sessao_achar(id, S_FB_VIT);
            if (s) s->u.fbv.enviada = s->registrada = 0;
            pthread_mutex_unlock(&g_trava);
            json_liberar(&j);
            r->status = 500;
            return;
        }
        SimulacaoForca sim = fb_simular(a.log10Combinacoes, minha.dif);
        json_bool(&j, "tempoEsgotado", 0);
        json_str(&j, "hash", h.codificado);
        escrever_analise(&j, "analise", &a);
        escrever_sim(&j, "simulacao", &sim);
        registrar(&minha, MODO_VITIMA, ATQ_FORCA_BRUTA, !sim.quebrada, a.log10Combinacoes);
        escrever_fim(&j, &minha, 1, !sim.quebrada);
        hash_apagar(&h, sizeof(h));
    }
    hash_apagar(senha, sizeof(senha));
    json_fecha_obj(&j);
    enviar_json(r, &j, 200);
}

static void rota_fb_invasor_iniciar(const Requisicao *req, Resposta *r) {
    char usuario[TAM_USUARIO] = "";
    json_ler_str(req->corpo, "usuario", usuario, sizeof(usuario));
    Dificuldade dif = dif_do_pedido(req);

    /* O bot escolhe a senha e calcula o hash antes de fechar a trava. */
    FbInvasor bot;
    memset(&bot, 0, sizeof(bot));
    fb_gerar_senha_bot(dif, bot.senha, sizeof(bot.senha));
    bot.analise = fb_analisar(bot.senha);
    if (hash_criar(bot.senha, &bot.hash) != 0) { r->status = 500; return; }

    char id[33];
    pthread_mutex_lock(&g_trava);
    Sessao *s = sessao_nova(S_FB_INV, usuario, dif, r);
    if (!s) { pthread_mutex_unlock(&g_trava); return; }
    s->u.fbi = bot;
    definir_prazo(s);
    memcpy(id, s->id, sizeof(id));
    pthread_mutex_unlock(&g_trava);

    Json j;
    json_iniciar(&j);
    json_abre_obj(&j, NULL);
    json_str(&j, "sessao", id);
    json_int(&j, "tempo", config_tempo_de(dif));
    json_int(&j, "dificuldade", dif);
    json_str(&j, "hash", bot.hash.codificado);
    /* Informacao vazada sobre a senha do bot, menor quanto mais dificil */
    json_abre_obj(&j, "intel");
    if (dif == DIF_EASY) {
        json_int(&j, "comprimento", bot.analise.comprimento);
        json_int(&j, "classes", bot.analise.classes);
    } else if (dif == DIF_OK) {
        json_int(&j, "comprimento", bot.analise.comprimento);
    } else if (dif == DIF_HARD) {
        int min = bot.analise.comprimento - 1 - aleatorio_int(2);
        json_int(&j, "compMin", min < 1 ? 1 : min);
        json_int(&j, "compMax", min + 3);
    }
    json_fecha_obj(&j);
    json_fecha_obj(&j);
    enviar_json(r, &j, 200);
}

static void rota_fb_invasor_atacar(const Requisicao *req, Resposta *r) {
    char id[40] = "";
    long long classes = CL_MINUSCULA | CL_MAIUSCULA | CL_DIGITO | CL_SIMBOLO, cmin = 1, cmax = 8;
    json_ler_str(req->corpo, "sessao", id, sizeof(id));

    pthread_mutex_lock(&g_trava);
    Sessao *s = sessao_achar(id, S_FB_INV);
    if (!s) { pthread_mutex_unlock(&g_trava); erro(r, 404, "sessao"); return; }
    FbInvasor *b = &s->u.fbi;
    if (b->jogado) { pthread_mutex_unlock(&g_trava); erro(r, 409, "ja_jogado"); return; }
    b->jogado = 1;

    int late = atrasado(s);
    if (!late) {
        json_ler_int(req->corpo, "classes", &classes);
        json_ler_int(req->corpo, "compMin", &cmin);
        json_ler_int(req->corpo, "compMax", &cmax);
    }
    if (cmin < 1) cmin = 1;
    if (cmin > 64) cmin = 64;
    if (cmax < cmin) cmax = cmin;
    if (cmax > 64) cmax = 64;
    PlanoAtaque plano = { (int)classes & 15, (int)cmin, (int)cmax };
    ResultadoPlano res = fb_avaliar_plano(&plano, &b->analise, s->dif);
    int venceu = res.sim.quebrada;
    registrar(s, MODO_INVASOR, ATQ_FORCA_BRUTA, venceu, res.log10Espaco);

    Json j;
    json_iniciar(&j);
    json_abre_obj(&j, NULL);
    json_bool(&j, "tempoEsgotado", late);
    json_abre_obj(&j, "plano");
    json_int(&j, "classes", plano.classes ? plano.classes : CL_MINUSCULA);
    json_int(&j, "compMin", plano.compMin);
    json_int(&j, "compMax", plano.compMax);
    json_fecha_obj(&j);
    json_bool(&j, "cobre", res.cobre);
    json_num(&j, "log10Espaco", res.log10Espaco);
    escrever_sim(&j, "simulacao", &res.sim);
    json_str(&j, "senhaBot", b->senha);
    escrever_analise(&j, "analiseBot", &b->analise);
    escrever_fim(&j, s, 1, venceu);
    json_fecha_obj(&j);
    pthread_mutex_unlock(&g_trava);
    enviar_json(r, &j, 200);
}

/* ---------------------------- SQL INJECTION ---------------------------- */

static void escrever_catalogo_sql(Json *j) {
    json_abre_arr(j, "defesas");
    for (int d = 0; d < SQ_D_TOTAL; d++) {
        json_abre_obj(j, NULL);
        json_int(j, "id", d);
        json_int(j, "custo", sq_custo((SqlDefesa)d));
        json_abre_arr(j, "bloqueia");
        for (int t = 0; t < SQ_T_TOTAL; t++) if (sq_bloqueia((SqlDefesa)d, (SqlTecnica)t)) json_int(j, NULL, t);
        json_fecha_arr(j);
        json_bool(j, "parcial", d == SQ_D_WAF);
        json_fecha_obj(j);
    }
    json_fecha_arr(j);
    json_abre_arr(j, "tecnicas");
    for (int t = 0; t < SQ_T_TOTAL; t++) {
        json_abre_obj(j, NULL);
        json_int(j, "id", t);
        json_int(j, "dano", sq_dano((SqlTecnica)t));
        json_bool(j, "waf", sq_waf_atua((SqlTecnica)t));
        json_fecha_obj(j);
    }
    json_fecha_arr(j);
}

static void escrever_sql_vitima(Json *j, const SqlVitima *v) {
    json_int(j, "rodada", v->rodada);
    json_int(j, "totalRodadas", v->totalRodadas);
    json_int(j, "orcamento", v->orcamento);
    json_int(j, "integridade", v->integridade);
    json_int(j, "integridadeMax", v->integridadeMax);
    json_abre_arr(j, "ativas");
    for (int d = 0; d < SQ_D_TOTAL; d++) if (v->ativas[d]) json_int(j, NULL, d);
    json_fecha_arr(j);
}

static void rota_sq_vitima_iniciar(const Requisicao *req, Resposta *r) {
    char usuario[TAM_USUARIO] = "";
    json_ler_str(req->corpo, "usuario", usuario, sizeof(usuario));
    pthread_mutex_lock(&g_trava);
    Sessao *s = sessao_nova(S_SQ_VIT, usuario, dif_do_pedido(req), r);
    if (!s) { pthread_mutex_unlock(&g_trava); return; }
    sq_vitima_iniciar(&s->u.sqv, s->dif);
    definir_prazo(s);
    Json j;
    json_iniciar(&j);
    json_abre_obj(&j, NULL);
    json_str(&j, "sessao", s->id);
    json_int(&j, "tempo", config_tempo_de(s->dif));
    json_int(&j, "dificuldade", s->dif);
    json_int(&j, "ataquesPorRodada", 2);
    escrever_catalogo_sql(&j);
    escrever_sql_vitima(&j, &s->u.sqv);
    json_fecha_obj(&j);
    pthread_mutex_unlock(&g_trava);
    enviar_json(r, &j, 200);
}

static void rota_sq_vitima_rodada(const Requisicao *req, Resposta *r) {
    char id[40] = "";
    int compras[SQ_D_TOTAL];
    json_ler_str(req->corpo, "sessao", id, sizeof(id));
    int n = json_ler_arr_int(req->corpo, "comprar", compras, SQ_D_TOTAL);
    if (n < 0) n = 0;

    pthread_mutex_lock(&g_trava);
    Sessao *s = sessao_achar(id, S_SQ_VIT);
    if (!s || s->u.sqv.fim) { pthread_mutex_unlock(&g_trava); erro(r, 404, "sessao"); return; }
    int late = atrasado(s);
    SqlRodada rod = sq_vitima_rodada(&s->u.sqv, compras, n, late);
    SqlVitima *v = &s->u.sqv;
    if (!v->fim) definir_prazo(s);
    else registrar(s, MODO_VITIMA, ATQ_SQL_INJECTION, v->venceu, v->integridade);

    Json j;
    json_iniciar(&j);
    json_abre_obj(&j, NULL);
    json_bool(&j, "tempoEsgotado", late);
    json_abre_arr(&j, "compradas");
    for (int d = 0; d < SQ_D_TOTAL; d++) if (rod.compradas[d]) json_int(&j, NULL, d);
    json_fecha_arr(&j);
    json_abre_arr(&j, "ataques");
    for (int i = 0; i < rod.qtd; i++) {
        json_abre_obj(&j, NULL);
        json_int(&j, "tecnica", rod.ataques[i].tecnica);
        json_bool(&j, "bloqueado", rod.ataques[i].bloqueado);
        json_int(&j, "bloqueadoPor", rod.ataques[i].bloqueadoPor);
        json_int(&j, "dano", rod.ataques[i].dano);
        json_fecha_obj(&j);
    }
    json_fecha_arr(&j);
    escrever_sql_vitima(&j, v);
    escrever_fim(&j, s, v->fim, v->venceu);
    json_fecha_obj(&j);
    pthread_mutex_unlock(&g_trava);
    enviar_json(r, &j, 200);
}

static void rota_sq_invasor_iniciar(const Requisicao *req, Resposta *r) {
    char usuario[TAM_USUARIO] = "";
    json_ler_str(req->corpo, "usuario", usuario, sizeof(usuario));
    pthread_mutex_lock(&g_trava);
    Sessao *s = sessao_nova(S_SQ_INV, usuario, dif_do_pedido(req), r);
    if (!s) { pthread_mutex_unlock(&g_trava); return; }
    sq_invasor_iniciar(&s->u.sqi, s->dif);
    definir_prazo(s);
    Json j;
    json_iniciar(&j);
    json_abre_obj(&j, NULL);
    json_str(&j, "sessao", s->id);
    json_int(&j, "tempo", config_tempo_de(s->dif));
    json_int(&j, "dificuldade", s->dif);
    json_int(&j, "tentativas", s->u.sqi.tentativas);
    json_bool(&j, "mostraBloqueador", sq_mostra_bloqueador(s->dif));
    escrever_catalogo_sql(&j);
    json_fecha_obj(&j);
    pthread_mutex_unlock(&g_trava);
    enviar_json(r, &j, 200);
}

static void rota_sq_invasor_acao(const Requisicao *req, Resposta *r) {
    char id[40] = "";
    long long tecnica = -2;
    json_ler_str(req->corpo, "sessao", id, sizeof(id));
    json_ler_int(req->corpo, "tecnica", &tecnica);

    pthread_mutex_lock(&g_trava);
    Sessao *s = sessao_achar(id, S_SQ_INV);
    if (!s || s->u.sqi.fim) { pthread_mutex_unlock(&g_trava); erro(r, 404, "sessao"); return; }
    if (tecnica < -1 || tecnica >= SQ_T_TOTAL) { pthread_mutex_unlock(&g_trava); erro(r, 400, "tecnica"); return; }
    SqlInvasor *q = &s->u.sqi;
    int esgotou = 0;
    json_ler_bool(req->corpo, "tempoEsgotado", &esgotou);   /* cronometro da interface zerou */
    SqlAcao a = sq_invasor_agir(q, (int)tecnica, esgotou || atrasado(s));
    if (!q->fim) definir_prazo(s);
    else registrar(s, MODO_INVASOR, ATQ_SQL_INJECTION, q->venceu, q->tentativas);

    static const char *const RES[] = { "sucesso", "bloqueado", "recon", "tempo", "invalido" };
    Json j;
    json_iniciar(&j);
    json_abre_obj(&j, NULL);
    json_str(&j, "resultado", RES[a.resultado]);
    json_int(&j, "tecnica", a.tecnica);
    json_int(&j, "defesa", a.defesa);
    json_int(&j, "tentativas", q->tentativas);
    json_abre_arr(&j, "reveladas");
    for (int d = 0; d < SQ_D_TOTAL; d++) if (q->reveladas[d] || (q->fim && q->defesas[d])) json_int(&j, NULL, d);
    json_fecha_arr(&j);
    if (q->fim) {
        json_abre_arr(&j, "defesasBot");
        for (int d = 0; d < SQ_D_TOTAL; d++) if (q->defesas[d]) json_int(&j, NULL, d);
        json_fecha_arr(&j);
    }
    escrever_fim(&j, s, q->fim, q->venceu);
    json_fecha_obj(&j);
    pthread_mutex_unlock(&g_trava);
    enviar_json(r, &j, 200);
}

/* --------------------------------- DOS --------------------------------- */

static void escrever_campos_onda(Json *j, const DosOnda *o) {
    json_abre_arr(j, "ticks");
    for (int k = 0; k < DS_TICKS_ONDA; k++) {
        json_abre_obj(j, NULL);
        json_num(j, "carga", o->ticks[k].carga);
        json_num(j, "capacidade", o->ticks[k].capacidade);
        json_num(j, "disp", o->ticks[k].disponibilidade);
        json_fecha_obj(j);
    }
    json_fecha_arr(j);
    json_abre_arr(j, "ataque");
    for (int v = 0; v < DS_V_TOTAL; v++) json_num(j, NULL, o->ataque[v]);
    json_fecha_arr(j);
    json_abre_arr(j, "defesas");
    for (int d = 0; d < DS_D_TOTAL; d++) if (o->defesas[d]) json_int(j, NULL, d);
    json_fecha_arr(j);
    json_num(j, "disp", o->disponibilidadeOnda);
}

static void escrever_onda(Json *j, const DosOnda *o) {
    json_abre_obj(j, "onda");
    escrever_campos_onda(j, o);
    json_fecha_obj(j);
}

static void escrever_intel_dos(Json *j, const DosJogo *g) {
    int nivel = ds_nivel_intel(g->dif);
    json_abre_obj(j, "intel");
    json_int(j, "nivel", nivel);
    if (nivel == 0) {
        json_abre_arr(j, "ataque");
        for (int v = 0; v < DS_V_TOTAL; v++) json_num(j, NULL, g->proximoAtaque[v]);
        json_fecha_arr(j);
    } else if (nivel == 1) {
        json_int(j, "principal", ds_vetor_principal(g));
    }
    json_fecha_obj(j);
}

static void escrever_jogo_dos(Json *j, const DosJogo *g) {
    json_int(j, "ondaAtual", g->onda);
    json_int(j, "totalOndas", DS_TOTAL_ONDAS);
    json_num(j, "media", g->ondasJogadas ? g->somaDisp / g->ondasJogadas : 1.0);
}

static void rota_ds_iniciar(const Requisicao *req, Resposta *r, int invasor) {
    char usuario[TAM_USUARIO] = "";
    json_ler_str(req->corpo, "usuario", usuario, sizeof(usuario));
    pthread_mutex_lock(&g_trava);
    Sessao *s = sessao_nova(invasor ? S_DS_INV : S_DS_VIT, usuario, dif_do_pedido(req), r);
    if (!s) { pthread_mutex_unlock(&g_trava); return; }
    ds_iniciar(&s->u.ds, s->dif, invasor);
    definir_prazo(s);
    Json j;
    json_iniciar(&j);
    json_abre_obj(&j, NULL);
    json_str(&j, "sessao", s->id);
    json_int(&j, "tempo", config_tempo_de(s->dif));
    json_int(&j, "dificuldade", s->dif);
    json_int(&j, "orcamento", ds_orcamento(s->dif));
    json_int(&j, "pontos", DS_PONTOS_INVASOR);
    json_num(&j, "metaVitima", ds_meta_vitima());
    json_num(&j, "metaInvasor", ds_meta_invasor());
    json_abre_arr(&j, "custos");
    for (int d = 0; d < DS_D_TOTAL; d++) json_int(&j, NULL, ds_custo((DosDefesa)d));
    json_fecha_arr(&j);
    escrever_jogo_dos(&j, &s->u.ds);
    if (!invasor) escrever_intel_dos(&j, &s->u.ds);
    json_fecha_obj(&j);
    pthread_mutex_unlock(&g_trava);
    enviar_json(r, &j, 200);
}

static void rota_ds_onda(const Requisicao *req, Resposta *r, int invasor) {
    char id[40] = "";
    int lista[DS_D_TOTAL + 3];
    json_ler_str(req->corpo, "sessao", id, sizeof(id));
    int n = json_ler_arr_int(req->corpo, invasor ? "alocacao" : "defesas", lista, DS_D_TOTAL + 3);
    if (n < 0) n = 0;

    pthread_mutex_lock(&g_trava);
    Sessao *s = sessao_achar(id, invasor ? S_DS_INV : S_DS_VIT);
    if (!s || s->u.ds.fim) { pthread_mutex_unlock(&g_trava); erro(r, 404, "sessao"); return; }
    DosJogo *g = &s->u.ds;
    int late = atrasado(s);
    DosOnda o;
    if (invasor) {
        int aloc[DS_V_TOTAL] = {0};
        for (int v = 0; v < DS_V_TOTAL && v < n; v++) aloc[v] = lista[v];
        o = ds_invasor_onda(g, aloc, late);
    } else {
        o = ds_vitima_onda(g, lista, n, late);
    }
    double media = g->ondasJogadas ? g->somaDisp / g->ondasJogadas : 1.0;
    if (!g->fim) definir_prazo(s);
    else registrar(s, invasor ? MODO_INVASOR : MODO_VITIMA, ATQ_DOS, g->venceu, media);

    Json j;
    json_iniciar(&j);
    json_abre_obj(&j, NULL);
    json_bool(&j, "tempoEsgotado", late);
    escrever_onda(&j, &o);
    escrever_jogo_dos(&j, g);
    if (!invasor && !g->fim) escrever_intel_dos(&j, g);
    escrever_fim(&j, s, g->fim, g->venceu);
    json_fecha_obj(&j);
    pthread_mutex_unlock(&g_trava);
    enviar_json(r, &j, 200);
}

/* --------------------------- ENGENHARIA SOCIAL --------------------------- */

static const char *const MOTIVOS[] = {
    "nao", "denunciou", "critico", "info", "errou", "sucesso", "bloqueado", "verificou", "recusou"
};

/* O que o jogador ajustou nas Configuracoes. 'contatos' vale para os contatos
   da Vitima e para os alvos possiveis do Invasor. Sem esse campo, quem pede e
   uma pagina aberta antes de ele existir, que so tem os textos da partida
   classica (quatro contatos, a Marina de alvo): contatos = 0. */
typedef struct { int contatos; Dificuldade nivel; int dialogo; } AjustesSocial;

static AjustesSocial ajustes_social(const Requisicao *req, Dificuldade dif) {
    AjustesSocial a = { 0, dif, SE_DIALOGO_NORMAL };
    long long x;
    if (json_ler_int(req->corpo, "contatos", &x)) a.contatos = se_contatos_validar(x, dif);
    if (json_ler_int(req->corpo, "inteligencia", &x) && x >= 0 && x < DIF_TOTAL) a.nivel = (Dificuldade)x;
    if (json_ler_int(req->corpo, "dialogo", &x) && x >= 0 && x < SE_DIALOGO_TOTAL) a.dialogo = (int)x;
    return a;
}

/* Codigo 2FA "do painel": muda a cada 30 s (so decorativo). */
static int codigo_2fa(const Sessao *s) {
    unsigned int janela = (unsigned int)(time(NULL) / 30);
    unsigned int x = s->semente2fa ^ (janela * 2654435761u);
    x ^= x >> 16; x *= 0x45d9f3bu; x ^= x >> 16;
    return (int)(x % 1000000u);
}

/* Escreve uma fala da conversa pelo codigo neutro dela: "se.c." + FNV-1a de
   32 bits da chave interna. A chave interna diz quem e o impostor e qual a
   melhor opcao, por isso nao sai do servidor; o codigo so aponta o texto nos
   arquivos de idioma. tests/conversas.py lista os codigos com as chaves. */
static void json_fala(Json *j, const char *nome, const char *chaveInterna) {
    uint32_t h = 2166136261u;
    for (const char *p = chaveInterna; *p; p++) h = (h ^ (unsigned char)*p) * 16777619u;
    char codigo[16];
    snprintf(codigo, sizeof(codigo), "se.c.%08x", (unsigned int)h);
    json_str(j, nome, codigo);
}

/* Chave interna da conversa de um contato numa etapa: "se.v.imp.mae.1",
   "se.v.gen.mae.1", "se.v.gen.mae.0.u" (pista falsa do nivel maximo) ou
   "se.v.papo.mae.0" (conversa fiada, igual para o impostor e o verdadeiro).
   Mensagem = base (+ ".o"/".s" no impostor); opcao = base + ".opN";
   resposta = opcao + ".r" (verdadeiro e conversa fiada) ou + ".desvia" etc. */
static void base_conversa(const SeVitima *v, int c, int etapa, char *saida, size_t tam) {
    const char *nome = se_nome_contato(se_vitima_contato(v, c));
    if (etapa >= SE_PAPO) snprintf(saida, tam, "se.v.papo.%s.%d", nome, etapa - SE_PAPO);
    else if (se_vitima_e_impostor(v, c)) snprintf(saida, tam, "se.v.imp.%s.%d", nome, etapa);
    else if (etapa == 0 && se_vitima_pista_falsa(v, c)) snprintf(saida, tam, "se.v.gen.%s.0.u", nome);
    else snprintf(saida, tam, "se.v.gen.%s.%d", nome, etapa);
}

static void escrever_contato(Json *j, const SeVitima *v, int c) {
    char base[48], chave[64];
    int etapa = se_vitima_etapa(v, c, v->passo[c]);

    json_abre_obj(j, NULL);
    json_int(j, "id", c);
    json_str(j, "nome", se_nome_contato(se_vitima_contato(v, c)));
    json_int(j, "passo", v->passo[c]);
    json_bool(j, "acabou", etapa < 0);
    json_bool(j, "denunciado", v->denunciado[c]);
    json_int(j, "verificado", v->verificado[c]);
    if (etapa >= 0 && !v->denunciado[c]) {
        base_conversa(v, c, etapa, base, sizeof(base));
        if (etapa < SE_PAPO && se_vitima_e_impostor(v, c)) snprintf(chave, sizeof(chave), "%s.%s", base, se_vitima_sutil(v, etapa) ? "s" : "o");
        else snprintf(chave, sizeof(chave), "%s", base);
        json_fala(j, "mensagem", chave);
        json_abre_arr(j, "opcoes");
        for (int k = 0; k < SE_OPCOES; k++) {
            snprintf(chave, sizeof(chave), "%s.op%d", base, v->ordem[c][k]);
            json_abre_obj(j, NULL);
            json_int(j, "slot", k);   /* posicao na tela: o numero da opcao no roteiro diria qual e a melhor */
            json_fala(j, "chave", chave);
            json_fecha_obj(j);
        }
        json_fecha_arr(j);
    } else {
        json_null(j, "mensagem");
    }
    json_fecha_obj(j);
}

static void escrever_se_vitima(Json *j, const SeVitima *v) {
    json_int(j, "verificacoes", v->verificacoes);
    json_int(j, "vidas", v->vidas);
    json_int(j, "vazamentos", v->vazamentosInfo);
    json_abre_arr(j, "contatos");
    for (int c = 0; c < v->qtd; c++) escrever_contato(j, v, c);
    json_fecha_arr(j);
    if (v->fim) {
        json_str(j, "motivo", MOTIVOS[v->motivo]);
        json_int(j, "impostor", v->impostor);
    }
}

static void rota_se_vitima_iniciar(const Requisicao *req, Resposta *r) {
    char usuario[TAM_USUARIO] = "";
    json_ler_str(req->corpo, "usuario", usuario, sizeof(usuario));
    Dificuldade dif = dif_do_pedido(req);
    AjustesSocial a = ajustes_social(req, dif);
    pthread_mutex_lock(&g_trava);
    Sessao *s = sessao_nova(S_SE_VIT, usuario, dif, r);
    if (!s) { pthread_mutex_unlock(&g_trava); return; }
    se_vitima_iniciar(&s->u.sev, dif, a.contatos, a.nivel, a.dialogo);
    Json j;
    json_iniciar(&j);
    json_abre_obj(&j, NULL);
    json_str(&j, "sessao", s->id);
    json_int(&j, "nivel", a.nivel);
    json_int(&j, "codigo2fa", codigo_2fa(s));
    escrever_se_vitima(&j, &s->u.sev);
    json_bool(&j, "fim", 0);
    json_fecha_obj(&j);
    pthread_mutex_unlock(&g_trava);
    enviar_json(r, &j, 200);
}

static void rota_se_vitima_acao(const Requisicao *req, Resposta *r, const char *acao) {
    char id[40] = "";
    long long contato = -1, slot = -1;
    json_ler_str(req->corpo, "sessao", id, sizeof(id));
    json_ler_int(req->corpo, "contato", &contato);
    json_ler_int(req->corpo, "slot", &slot);
    if (contato < 0 || contato >= SE_C_TOTAL) { erro(r, 400, "contato"); return; }

    pthread_mutex_lock(&g_trava);
    Sessao *s = sessao_achar(id, S_SE_VIT);
    if (!s) { pthread_mutex_unlock(&g_trava); erro(r, 404, "sessao"); return; }
    SeVitima *v = &s->u.sev;
    int c = (int)contato;
    if (c >= v->qtd) { pthread_mutex_unlock(&g_trava); erro(r, 400, "contato"); return; }

    Json j;
    json_iniciar(&j);
    json_abre_obj(&j, NULL);

    if (strcmp(acao, "responder") == 0) {
        char base[48], enviada[64], chave[80] = "";
        base_conversa(v, c, se_vitima_etapa(v, c, v->passo[c]), base, sizeof(base));
        int opcao = (slot >= 0 && slot < SE_OPCOES) ? v->ordem[c][slot] : -1;
        SeRespostaVitima rv;
        if (!se_vitima_responder(v, c, opcao, &rv)) {
            pthread_mutex_unlock(&g_trava); json_liberar(&j); erro(r, 409, "invalido"); return;
        }
        snprintf(enviada, sizeof(enviada), "%s.op%d", base, opcao);
        json_fala(&j, "enviada", enviada);
        static const char *const SUFIXO[] = {
            [SE_R_NORMAL] = "r", [SE_R_DESVIA] = "desvia", [SE_R_PRESSIONA] = "pressiona", [SE_R_OBRIGADO] = "obrigado"
        };
        if (rv.tipoResposta == SE_R_PERGUNTA_OK)
            snprintf(chave, sizeof(chave), "%s.%s", enviada, se_vitima_e_impostor(v, c) ? "responde" : "r");
        else if (rv.tipoResposta != SE_R_NENHUMA)
            snprintf(chave, sizeof(chave), "%s.%s", enviada, SUFIXO[rv.tipoResposta]);
        if (chave[0]) json_fala(&j, "resposta", chave); else json_null(&j, "resposta");
        static const char *const EF[] = { "ok", "pergunta", "recusa", "vaza_info", "vaza_critico" };
        json_str(&j, "efeito", EF[rv.efeito]);
    } else if (strcmp(acao, "verificar") == 0) {
        int res = se_vitima_verificar(v, c);
        if (!res) { pthread_mutex_unlock(&g_trava); json_liberar(&j); erro(r, 409, "sem_verificacao"); return; }
        json_str(&j, "verificacao", res == 2 ? "impostor" : "verdadeiro");
    } else { /* denunciar */
        int res = se_vitima_denunciar(v, c);
        if (res < 0) { pthread_mutex_unlock(&g_trava); json_liberar(&j); erro(r, 409, "invalido"); return; }
        json_bool(&j, "acertou", res == 1);
    }

    json_int(&j, "contato", c);
    json_int(&j, "codigo2fa", codigo_2fa(s));
    escrever_se_vitima(&j, v);
    if (v->fim) registrar(s, MODO_VITIMA, ATQ_ENG_SOCIAL, v->venceu, v->vazamentosInfo);
    escrever_fim(&j, s, v->fim, v->venceu);
    json_fecha_obj(&j);
    pthread_mutex_unlock(&g_trava);
    enviar_json(r, &j, 200);
}

static void rota_se_codigo(const Requisicao *req, Resposta *r) {
    char id[40] = "";
    http_parametro(req->consulta, "sessao", id, sizeof(id));
    pthread_mutex_lock(&g_trava);
    Sessao *s = sessao_achar(id, S_SE_VIT);
    if (!s) { pthread_mutex_unlock(&g_trava); erro(r, 404, "sessao"); return; }
    Json j;
    json_iniciar(&j);
    json_abre_obj(&j, NULL);
    json_int(&j, "codigo2fa", codigo_2fa(s));
    json_int(&j, "segundos", 30 - (int)(time(NULL) % 30));
    json_fecha_obj(&j);
    pthread_mutex_unlock(&g_trava);
    enviar_json(r, &j, 200);
}

/* Chave interna da etapa de um disfarce: "se.i.primo.0" ou, na conversa
   fiada, "se.i.primo.p0". */
static void base_invasor(const SeInvasor *s, char *saida, size_t tam) {
    int etapa = se_invasor_etapa(s, s->passo);
    const char *persona = se_nome_persona(s->persona);
    if (etapa >= SE_PAPO) snprintf(saida, tam, "se.i.%s.p%d", persona, etapa - SE_PAPO);
    else snprintf(saida, tam, "se.i.%s.%d", persona, etapa);
}

static void escrever_opcoes_invasor(Json *j, const SeInvasor *s) {
    char base[48], chave[64];
    json_int(j, "passo", s->passo);
    json_int(j, "totalPassos", se_invasor_total_passos(s));
    json_num(j, "suspeita", s->suspeita);
    if (!s->fim) {
        base_invasor(s, base, sizeof(base));
        json_abre_arr(j, "opcoes");
        for (int k = 0; k < SE_OPCOES; k++) {
            snprintf(chave, sizeof(chave), "%s.op%d", base, s->ordem[k]);
            json_abre_obj(j, NULL);
            json_int(j, "slot", k);
            json_fala(j, "chave", chave);
            json_fecha_obj(j);
        }
        json_fecha_arr(j);
    }
}

static void rota_se_invasor_iniciar(const Requisicao *req, Resposta *r) {
    char usuario[TAM_USUARIO] = "";
    long long persona = 0, pedido = 0;
    json_ler_str(req->corpo, "usuario", usuario, sizeof(usuario));
    json_ler_int(req->corpo, "persona", &persona);
    json_ler_int(req->corpo, "alvo", &pedido);
    if (persona < 0 || persona >= SE_P_TOTAL) persona = 0;
    Dificuldade dif = dif_do_pedido(req);
    AjustesSocial a = ajustes_social(req, dif);

    /* Em Hard e Ultra Hard o alvo e sorteado, mesmo que o pedido traga um. */
    int sorteado = a.contatos > 0 && se_sorteia_alvo(dif);
    int alvo = sorteado ? aleatorio_int(a.contatos) : (pedido > 0 && pedido < a.contatos) ? (int)pedido : SE_A_MARINA;

    pthread_mutex_lock(&g_trava);
    Sessao *s = sessao_nova(S_SE_INV, usuario, dif, r);
    if (!s) { pthread_mutex_unlock(&g_trava); return; }
    se_invasor_iniciar(&s->u.sei, a.nivel, (int)persona, alvo, a.dialogo);
    Json j;
    json_iniciar(&j);
    json_abre_obj(&j, NULL);
    json_str(&j, "sessao", s->id);
    json_int(&j, "nivel", a.nivel);
    json_str(&j, "persona", se_nome_persona((int)persona));
    json_str(&j, "alvo", se_nome_alvo(alvo));
    json_bool(&j, "sorteado", sorteado);
    json_num(&j, "limiteDesconfianca", se_invasor_limite_desconfianca());
    escrever_opcoes_invasor(&j, &s->u.sei);
    json_bool(&j, "fim", 0);
    json_fecha_obj(&j);
    pthread_mutex_unlock(&g_trava);
    enviar_json(r, &j, 200);
}

static void rota_se_invasor_responder(const Requisicao *req, Resposta *r) {
    char id[40] = "";
    long long slot = -1;
    json_ler_str(req->corpo, "sessao", id, sizeof(id));
    json_ler_int(req->corpo, "slot", &slot);

    pthread_mutex_lock(&g_trava);
    Sessao *s = sessao_achar(id, S_SE_INV);
    if (!s) { pthread_mutex_unlock(&g_trava); erro(r, 404, "sessao"); return; }
    SeInvasor *q = &s->u.sei;
    char base[48], chave[80];
    base_invasor(q, base, sizeof(base));
    int opcao = (slot >= 0 && slot < SE_OPCOES) ? q->ordem[slot] : -1;
    SeRespostaInvasor ri;
    if (!se_invasor_responder(q, opcao, &ri)) { pthread_mutex_unlock(&g_trava); erro(r, 409, "invalido"); return; }

    Json j;
    json_iniciar(&j);
    json_abre_obj(&j, NULL);
    snprintf(chave, sizeof(chave), "%s.op%d", base, opcao);
    json_fala(&j, "enviada", chave);
    if (q->fim) {
        snprintf(chave, sizeof(chave), "se.i.fim.%s", MOTIVOS[q->motivo]);
        json_str(&j, "resposta", chave);
    } else {
        snprintf(chave, sizeof(chave), "%s.op%d.%s", base, opcao, ri.desconfiada ? "desconfia" : "calma");
        json_fala(&j, "resposta", chave);
    }
    json_bool(&j, "desconfiada", ri.desconfiada);
    escrever_opcoes_invasor(&j, q);
    if (q->fim) {
        json_str(&j, "motivo", MOTIVOS[q->motivo]);
        json_abre_arr(&j, "sinais");
        for (int i = 0; i < SE_FL_TOTAL; i++) if (q->sinais & (1 << i)) json_str(&j, NULL, se_nome_sinal(i));
        json_fecha_arr(&j);
        registrar(s, MODO_INVASOR, ATQ_ENG_SOCIAL, q->venceu, q->suspeita);
    }
    escrever_fim(&j, s, q->fim, q->venceu);
    json_fecha_obj(&j);
    pthread_mutex_unlock(&g_trava);
    enviar_json(r, &j, 200);
}

/* ----------------------------- ADMINISTRADOR ----------------------------- */

static const char *const RESULTADO_SQL[] = { "sucesso", "bloqueado", "recon", "tempo", "invalido" };

static void escrever_ataque_adm(Json *j, const AdResultado *a) {
    json_abre_obj(j, NULL);
    json_int(j, "tipo", a->tipo);
    json_bool(j, "sucesso", a->sucesso);
    switch (a->tipo) {
        case AD_A_FORCA: {
            const AdForca *f = &a->forca;
            json_str(j, "motivo", a->sucesso ? "quebrou" : (f->quebrada ? "2fa" : "resistiu"));
            json_bool(j, "politica", f->politica);
            json_bool(j, "hashLento", f->hashLento);
            json_bool(j, "doisFatores", f->doisFatores);
            json_str(j, "algoritmo", f->hashLento ? "argon2id" : "sha256");
            json_int(j, "comprimento", f->comprimento);
            json_int(j, "classes", f->classes);
            json_num(j, "log10Combinacoes", f->log10Combinacoes);
            json_num(j, "segundos", f->segundos);
            json_num(j, "janela", f->janela);
            json_bool(j, "quebrada", f->quebrada);
            break;
        }
        case AD_A_SQLI:
            json_str(j, "motivo", a->sucesso ? "brecha" : "bloqueou");
            json_abre_arr(j, "passos");
            for (int i = 0; i < a->sql.qtd; i++) {
                const SqlAcao *p = &a->sql.passos[i];
                json_abre_obj(j, NULL);
                json_int(j, "tecnica", p->tecnica);
                json_str(j, "resultado", RESULTADO_SQL[p->resultado]);
                json_int(j, "defesa", p->defesa);
                json_fecha_obj(j);
            }
            json_fecha_arr(j);
            break;
        case AD_A_DOS:
            json_str(j, "motivo", a->sucesso ? "derrubou" : "aguentou");
            json_num(j, "multCapacidade", a->dos.multCapacidade);
            json_num(j, "meta", ds_meta_vitima());
            json_num(j, "media", a->dos.media);
            json_abre_arr(j, "ondas");
            for (int o = 0; o < AD_DOS_ONDAS; o++) {
                json_abre_obj(j, NULL);
                json_int(j, "foco", a->dos.foco[o]);
                escrever_campos_onda(j, &a->dos.ondas[o]);
                json_fecha_obj(j);
            }
            json_fecha_arr(j);
            break;
        default: {
            const AdSocial *s = &a->social;
            const char *persona = se_nome_persona(s->persona);
            char chave[64];
            json_str(j, "motivo", MOTIVOS[s->motivo]);
            json_str(j, "persona", persona);
            json_int(j, "nivel", s->nivel);
            json_abre_arr(j, "conversa");
            for (int i = 0; i < s->qtd; i++) {
                json_abre_obj(j, NULL);
                snprintf(chave, sizeof(chave), "se.i.%s.%d.op%d", persona, i, s->slot[i]);
                json_fala(j, "enviada", chave);
                if (i == s->qtd - 1) {
                    snprintf(chave, sizeof(chave), "se.i.fim.%s", MOTIVOS[s->motivo]);
                    json_str(j, "resposta", chave);
                } else {
                    snprintf(chave, sizeof(chave), "se.i.%s.%d.op%d.%s", persona, i, s->slot[i],
                             s->desconfiada[i] ? "desconfia" : "calma");
                    json_fala(j, "resposta", chave);
                }
                json_bool(j, "desconfiada", s->desconfiada[i]);
                json_num(j, "suspeita", s->suspeita[i]);
                json_fecha_obj(j);
            }
            json_fecha_arr(j);
            json_num(j, "limiteDesconfianca", se_invasor_limite_desconfianca());
            json_abre_arr(j, "sinais");
            for (int i = 0; i < SE_FL_TOTAL; i++) if (s->sinais & (1 << i)) json_str(j, NULL, se_nome_sinal(i));
            json_fecha_arr(j);
            break;
        }
    }
    json_fecha_obj(j);
}

static void escrever_tracos(Json *j, const char *chave, int ling) {
    json_abre_obj(j, chave);
    json_int(j, "desempenho", ad_traco(ling, AD_T_DESEMPENHO));
    json_int(j, "bancoSeguro", ad_traco(ling, AD_T_BANCO));
    json_int(j, "senhas", ad_traco(ling, AD_T_SENHAS));
    json_fecha_obj(j);
}

/* Tabelas para a tela de montar o confronto (etiquetas de adequacao). */
static void rota_adm_catalogo(Resposta *r) {
    Json j;
    json_iniciar(&j);
    json_abre_obj(&j, NULL);
    json_abre_arr(&j, "adequacao");
    for (int s = 0; s < AD_S_TOTAL; s++) {
        json_abre_arr(&j, NULL);
        for (int l = 0; l < AD_L_TOTAL; l++) json_int(&j, NULL, ad_adequacao(s, l));
        json_fecha_arr(&j);
    }
    json_fecha_arr(&j);
    json_abre_arr(&j, "tracos");
    for (int l = 0; l < AD_L_TOTAL; l++) escrever_tracos(&j, NULL, l);
    json_fecha_arr(&j);
    json_int(&j, "maxAtaques", AD_MAX_ATAQUES);
    json_fecha_obj(&j);
    enviar_json(r, &j, 200);
}

/* Bot vitima x bot invasor numa chamada so: o navegador recebe o
   roteiro inteiro e anima. Sem dificuldade: o equilibrio vem do site,
   da linguagem e das defesas que o bot vitima compra. */
static void rota_adm_partida(const Requisicao *req, Resposta *r) {
    char usuario[TAM_USUARIO] = "";
    long long site = -1, ling = -1, aposta = -1;
    int ataques[AD_MAX_ATAQUES + 2];
    json_ler_str(req->corpo, "usuario", usuario, sizeof(usuario));
    json_ler_int(req->corpo, "site", &site);
    json_ler_int(req->corpo, "linguagem", &ling);
    json_ler_int(req->corpo, "aposta", &aposta);
    int qtd = json_ler_arr_int(req->corpo, "ataques", ataques, AD_MAX_ATAQUES + 2);

    AdConfig cfg;
    memset(&cfg, 0, sizeof(cfg));
    /* Faixas checadas antes de converter para int (numeros enormes nao
       podem dar a volta); repetidos e o resto ficam com ad_config_valida. */
    if (qtd < 1 || qtd > AD_MAX_ATAQUES || site < 0 || site >= AD_S_TOTAL || ling < 0 || ling >= AD_L_TOTAL ||
        aposta < -1 || aposta > 1) { erro(r, 400, "config"); return; }
    cfg.site = (int)site;
    cfg.ling = (int)ling;
    cfg.aposta = (int)aposta;
    cfg.qtdAtaques = qtd;
    for (int i = 0; i < qtd; i++) cfg.ataques[i] = ataques[i];
    if (!ad_config_valida(&cfg)) { erro(r, 400, "config"); return; }

    AdPartida *p = calloc(1, sizeof(*p));
    if (!p) { r->status = 500; return; }
    ad_jogar(&cfg, p);   /* nao usa nada compartilhado: dispensa a trava */
    int venceu = p->acertou;   /* -1 sem aposta */
    registrar_partida(usuario, MODO_ADMIN, cfg.ataques[0], -1, venceu, p->invasorVenceu, p->gasto);

    Json j;
    json_iniciar(&j);
    json_abre_obj(&j, NULL);
    json_int(&j, "site", cfg.site);
    json_int(&j, "linguagem", cfg.ling);
    json_int(&j, "adequacao", p->adequacao);
    escrever_tracos(&j, "tracos", cfg.ling);
    json_int(&j, "orcamento", p->orcamento);
    json_int(&j, "gasto", p->gasto);
    json_abre_arr(&j, "defesas");
    for (int i = 0; i < p->qtdCompras; i++) {
        json_abre_obj(&j, NULL);
        json_int(&j, "familia", p->compras[i].familia);
        json_int(&j, "id", p->compras[i].id);
        json_int(&j, "custo", p->compras[i].custo);
        json_bool(&j, "gratis", p->compras[i].custo == 0);
        json_fecha_obj(&j);
    }
    json_fecha_arr(&j);
    json_abre_arr(&j, "ataques");
    for (int i = 0; i < cfg.qtdAtaques; i++) escrever_ataque_adm(&j, &p->res[i]);
    json_fecha_arr(&j);
    json_bool(&j, "invasorVenceu", p->invasorVenceu);
    json_int(&j, "aposta", cfg.aposta);
    if (venceu < 0) json_null(&j, "acertou"); else json_bool(&j, "acertou", venceu);

    json_abre_obj(&j, "partida");
    json_int(&j, "quando", (long long)time(NULL));
    json_int(&j, "modo", MODO_ADMIN);
    json_int(&j, "ataque", cfg.ataques[0]);
    json_abre_arr(&j, "ataques");
    for (int i = 0; i < cfg.qtdAtaques; i++) json_int(&j, NULL, cfg.ataques[i]);
    json_fecha_arr(&j);
    json_int(&j, "dificuldade", -1);
    json_int(&j, "aposta", cfg.aposta);
    if (venceu < 0) json_null(&j, "venceu"); else json_bool(&j, "venceu", venceu);
    json_bool(&j, "ataqueVenceu", p->invasorVenceu);
    json_str(&j, "usuario", usuario);
    json_fecha_obj(&j);
    json_fecha_obj(&j);
    free(p);
    enviar_json(r, &j, 200);
}

/* -------------------------------- roteador -------------------------------- */

void api_iniciar(int salvarHistorico) {
    memset(g_sessoes, 0, sizeof(g_sessoes));
    g_salvarHistorico = salvarHistorico;
}

void api_tratar(const Requisicao *req, Resposta *r) {
    const char *c = req->caminho;
    int get = strcmp(req->metodo, "GET") == 0;
    int post = strcmp(req->metodo, "POST") == 0;

    /* Quase todo POST sorteia alguma coisa: sem sorteio seguro, recusa
       antes de mexer em qualquer partida. */
    unsigned char sorteio;
    if (post && aleatorio_bytes(&sorteio, 1) != 0) { r->status = 500; return; }

    if (get && !strcmp(c, "/api/estado")) rota_estado(r);

    else if (post && !strcmp(c, "/api/fb/forca")) rota_fb_forca(req, r);
    else if (post && !strcmp(c, "/api/fb/vitima/iniciar")) rota_fb_vitima_iniciar(req, r);
    else if (post && !strcmp(c, "/api/fb/vitima/enviar")) rota_fb_vitima_enviar(req, r);
    else if (post && !strcmp(c, "/api/fb/invasor/iniciar")) rota_fb_invasor_iniciar(req, r);
    else if (post && !strcmp(c, "/api/fb/invasor/atacar")) rota_fb_invasor_atacar(req, r);

    else if (post && !strcmp(c, "/api/sqli/vitima/iniciar")) rota_sq_vitima_iniciar(req, r);
    else if (post && !strcmp(c, "/api/sqli/vitima/rodada")) rota_sq_vitima_rodada(req, r);
    else if (post && !strcmp(c, "/api/sqli/invasor/iniciar")) rota_sq_invasor_iniciar(req, r);
    else if (post && !strcmp(c, "/api/sqli/invasor/acao")) rota_sq_invasor_acao(req, r);

    else if (post && !strcmp(c, "/api/dos/vitima/iniciar")) rota_ds_iniciar(req, r, 0);
    else if (post && !strcmp(c, "/api/dos/vitima/onda")) rota_ds_onda(req, r, 0);
    else if (post && !strcmp(c, "/api/dos/invasor/iniciar")) rota_ds_iniciar(req, r, 1);
    else if (post && !strcmp(c, "/api/dos/invasor/onda")) rota_ds_onda(req, r, 1);

    else if (post && !strcmp(c, "/api/se/vitima/iniciar")) rota_se_vitima_iniciar(req, r);
    else if (post && !strcmp(c, "/api/se/vitima/responder")) rota_se_vitima_acao(req, r, "responder");
    else if (post && !strcmp(c, "/api/se/vitima/verificar")) rota_se_vitima_acao(req, r, "verificar");
    else if (post && !strcmp(c, "/api/se/vitima/denunciar")) rota_se_vitima_acao(req, r, "denunciar");
    else if (get && !strcmp(c, "/api/se/vitima/codigo")) rota_se_codigo(req, r);
    else if (post && !strcmp(c, "/api/se/invasor/iniciar")) rota_se_invasor_iniciar(req, r);
    else if (post && !strcmp(c, "/api/se/invasor/responder")) rota_se_invasor_responder(req, r);
    else if (post && !strcmp(c, "/api/adm/partida")) rota_adm_partida(req, r);
    else if (get && !strcmp(c, "/api/adm/catalogo")) rota_adm_catalogo(r);

    else erro(r, 404, "rota");
}
