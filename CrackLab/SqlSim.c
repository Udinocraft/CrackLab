/*
 * SqlSim.c - ver SqlSim.h. Apenas regras de jogo; nada de SQL real.
 */
#include "SqlSim.h"
#include "Aleatorio.h"

#include <string.h>

static const int CUSTO[SQ_D_TOTAL] = { 6, 3, 1, 2, 2, 2, 2, 1 };
static const int DANO[SQ_T_TOTAL]  = { 1, 2, 1, 1, 1, 2, 2 };

/* BLOQUEIO[d][t] = 1: a defesa d sempre bloqueia a tecnica t. */
static const unsigned char BLOQUEIO[SQ_D_TOTAL][SQ_T_TOTAL] = {
    /*               LOGIN UNIAO ERRO CEGA TEMPO EMPIL SEGUNDA */
    [SQ_D_PARAM]         = { 1, 1, 1, 1, 1, 1, 0 },
    [SQ_D_PARAM_INTERNO] = { 0, 0, 0, 0, 0, 0, 1 },
    [SQ_D_ERROS]         = { 0, 0, 1, 0, 0, 0, 0 },
    [SQ_D_PRIVILEGIO]    = { 0, 1, 0, 0, 0, 1, 0 },
    [SQ_D_VALIDACAO]     = { 1, 0, 0, 1, 0, 0, 0 },
    [SQ_D_WAF]           = { 0, 0, 0, 0, 0, 0, 0 },   /* parcial: ver sq_waf_atua */
    [SQ_D_LIMITE]        = { 0, 0, 0, 1, 1, 0, 0 },
    [SQ_D_TIMEOUT]       = { 0, 0, 0, 0, 1, 0, 0 },
};
static const unsigned char WAF_ATUA[SQ_T_TOTAL] = { 1, 1, 1, 0, 0, 1, 0 };

int sq_custo(SqlDefesa d) { return (d >= 0 && d < SQ_D_TOTAL) ? CUSTO[d] : 99; }
int sq_dano(SqlTecnica t) { return (t >= 0 && t < SQ_T_TOTAL) ? DANO[t] : 0; }
int sq_bloqueia(SqlDefesa d, SqlTecnica t) { return BLOQUEIO[d][t]; }
int sq_waf_atua(SqlTecnica t) { return WAF_ATUA[t]; }

/* Primeira defesa ativa que bloqueia t (-1 se nenhuma). O WAF
   bloqueia com chance 'chanceWaf' (0..1). */
static int quem_bloqueia(const int *ativas, SqlTecnica t, double chanceWaf) {
    for (int d = 0; d < SQ_D_TOTAL; d++)
        if (ativas[d] && BLOQUEIO[d][t]) return d;
    if (ativas[SQ_D_WAF] && WAF_ATUA[t] && aleatorio_real() < chanceWaf) return SQ_D_WAF;
    return -1;
}

static int bloqueio_garantido(const int *ativas, SqlTecnica t) {
    for (int d = 0; d < SQ_D_TOTAL; d++) if (ativas[d] && BLOQUEIO[d][t]) return 1;
    return 0;
}

/* ------------------------------ VITIMA ------------------------------ */

int sq_orcamento_rodada(Dificuldade d) {
    static const int ORC[DIF_TOTAL] = { 6, 5, 5, 4 };
    return ORC[d];
}

void sq_vitima_iniciar(SqlVitima *v, Dificuldade d) {
    memset(v, 0, sizeof(*v));
    v->dif = d;
    v->rodada = 1;
    v->totalRodadas = 3;
    v->integridadeMax = v->integridade = (d >= DIF_HARD) ? 5 : 4;
    v->orcamento = sq_orcamento_rodada(d);
}

/* Bot atacante escolhe tecnica. Quanto maior a dificuldade, mais ele
   "faz reconhecimento" e mira nas brechas da sua defesa. */
static int bot_escolhe_tecnica(const SqlVitima *v, const int *jaEscolhidas, int qtd) {
    static const double MIRA[DIF_TOTAL] = { 0.0, 0.5, 0.75, 1.0 };
    int abertas[SQ_T_TOTAL], nAbertas = 0, livres[SQ_T_TOTAL], nLivres = 0;
    for (int t = 0; t < SQ_T_TOTAL; t++) {
        int repetida = 0;
        for (int i = 0; i < qtd; i++) if (jaEscolhidas[i] == t) repetida = 1;
        if (repetida) continue;
        livres[nLivres++] = t;
        if (!bloqueio_garantido(v->ativas, (SqlTecnica)t)) abertas[nAbertas++] = t;
    }
    if (nAbertas > 0 && aleatorio_real() < MIRA[v->dif]) return abertas[aleatorio_int(nAbertas)];
    return livres[aleatorio_int(nLivres)];
}

SqlRodada sq_vitima_rodada(SqlVitima *v, const int *compras, int qtdCompras, int atrasado) {
    SqlRodada r;
    memset(&r, 0, sizeof(r));
    if (v->fim) return r;

    if (!atrasado) {
        for (int i = 0; i < qtdCompras; i++) {
            int d = compras[i];
            if (d < 0 || d >= SQ_D_TOTAL || v->ativas[d]) continue;
            if (CUSTO[d] > v->orcamento) continue;
            v->orcamento -= CUSTO[d];
            v->ativas[d] = 1;
            r.compradas[d] = 1;
        }
    }

    static const double CHANCE_WAF[DIF_TOTAL] = { 0.9, 0.7, 0.5, 0.3 }; /* bot melhor = evita mais o WAF */
    r.qtd = 2;
    int escolhidas[SQ_MAX_ATAQUES_RODADA];
    for (int i = 0; i < r.qtd; i++) {
        int t = bot_escolhe_tecnica(v, escolhidas, i);
        escolhidas[i] = t;
        SqlAtaque *a = &r.ataques[i];
        a->tecnica = t;
        a->bloqueadoPor = quem_bloqueia(v->ativas, (SqlTecnica)t, CHANCE_WAF[v->dif]);
        a->bloqueado = a->bloqueadoPor >= 0;
        a->dano = a->bloqueado ? 0 : DANO[t];
        v->integridade -= a->dano;
        if (a->bloqueado) v->ultimoBloqueio[t] = 1;
    }

    if (v->integridade <= 0) {
        v->integridade = 0;
        v->fim = 1;
        v->venceu = 0;
    } else if (v->rodada >= v->totalRodadas) {
        v->fim = 1;
        v->venceu = 1;
    } else {
        v->rodada++;
        v->orcamento += sq_orcamento_rodada(v->dif); /* saldo acumula */
    }
    return r;
}

/* ------------------------------ INVASOR ------------------------------ */

int sq_mostra_bloqueador(Dificuldade d) { return d == DIF_EASY || d == DIF_OK; }

void sq_invasor_iniciar(SqlInvasor *s, Dificuldade d) {
    static const int QTD_DEFESAS[DIF_TOTAL] = { 2, 3, 4, 5 };
    static const int TENTATIVAS[DIF_TOTAL]  = { 7, 6, 5, 4 };
    memset(s, 0, sizeof(*s));
    s->dif = d;
    s->tentativas = TENTATIVAS[d];

    /* Sorteia defesas ate ter a quantidade certa, garantindo que ao
       menos uma tecnica fique sem bloqueio garantido (sempre ha
       uma brecha para achar). */
    do {
        memset(s->defesas, 0, sizeof(s->defesas));
        int n = 0;
        while (n < QTD_DEFESAS[d]) {
            int def = aleatorio_int(SQ_D_TOTAL);
            if (def == SQ_D_PARAM && d == DIF_EASY) continue; /* Easy: site bem descuidado */
            if (!s->defesas[def]) { s->defesas[def] = 1; n++; }
        }
        int abertas = 0;
        for (int t = 0; t < SQ_T_TOTAL; t++) if (!bloqueio_garantido(s->defesas, (SqlTecnica)t)) abertas++;
        if (abertas > 0) break;
    } while (1);
}

SqlAcao sq_invasor_agir(SqlInvasor *s, int tecnica, int atrasado) {
    SqlAcao a = { SQ_R_INVALIDO, -1, tecnica };
    if (s->fim) return a;

    if (atrasado) {
        a.resultado = SQ_R_TEMPO;
    } else if (tecnica == -1) {
        int ocultas[SQ_D_TOTAL], n = 0;
        for (int d = 0; d < SQ_D_TOTAL; d++) if (s->defesas[d] && !s->reveladas[d]) ocultas[n++] = d;
        a.resultado = SQ_R_RECON;
        if (n > 0) { a.defesa = ocultas[aleatorio_int(n)]; s->reveladas[a.defesa] = 1; }
    } else if (tecnica >= 0 && tecnica < SQ_T_TOTAL) {
        static const double CHANCE_WAF[DIF_TOTAL] = { 0.3, 0.5, 0.6, 0.7 };
        s->testadas[tecnica] = 1;
        int d = quem_bloqueia(s->defesas, (SqlTecnica)tecnica, CHANCE_WAF[s->dif]);
        if (d < 0) {
            a.resultado = SQ_R_SUCESSO;
        } else {
            a.resultado = SQ_R_BLOQUEADO;
            if (sq_mostra_bloqueador(s->dif)) { a.defesa = d; s->reveladas[d] = 1; }
        }
    } else {
        return a; /* invalido: nao gasta tentativa */
    }

    s->tentativas--;
    if (a.resultado == SQ_R_SUCESSO) { s->fim = 1; s->venceu = 1; }
    else if (s->tentativas <= 0) { s->fim = 1; s->venceu = 0; }
    return a;
}
