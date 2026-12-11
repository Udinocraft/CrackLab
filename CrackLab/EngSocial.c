/*
 * EngSocial.c - regras do modo Engenharia Social. Ver EngSocial.h.
 */
#include "EngSocial.h"
#include "Aleatorio.h"

#include <string.h>

static const char *const NOMES_CONTATO[SE_C_TOTAL] = { "mae", "irmao", "amiga", "suporte" };
static const char *const NOMES_PERSONA[SE_P_TOTAL] = { "primo", "suporte", "colega" };
static const char *const NOMES_SINAL[SE_FL_TOTAL] = {
    "numero_novo", "urgencia", "autoridade", "pedido", "emocao", "segredo", "estranho"
};

const char *se_nome_contato(int c) { return (c >= 0 && c < SE_C_TOTAL) ? NOMES_CONTATO[c] : "?"; }
const char *se_nome_persona(int p) { return (p >= 0 && p < SE_P_TOTAL) ? NOMES_PERSONA[p] : "?"; }
const char *se_nome_sinal(int i)   { return (i >= 0 && i < SE_FL_TOTAL) ? NOMES_SINAL[i] : "?"; }

static void embaralhar3(int *o) {
    o[0] = 0; o[1] = 1; o[2] = 2;
    for (int i = 2; i > 0; i--) { int j = aleatorio_int(i + 1); int t = o[i]; o[i] = o[j]; o[j] = t; }
}

/* ------------------------------ VITIMA ------------------------------ */

/* Efeito de cada opcao (slot) em cada passo. Os textos de cada slot
   ficam no front-end com a chave correspondente. */
static const int EF_IMPOSTOR[SE_PASSOS_IMPOSTOR][SE_OPCOES] = {
    { SE_EF_OK,           SE_EF_PERGUNTA, SE_EF_RECUSA },    /* se apresenta */
    { SE_EF_VAZA_INFO,    SE_EF_PERGUNTA, SE_EF_RECUSA },    /* pede algo "pequeno" */
    { SE_EF_VAZA_CRITICO, SE_EF_RECUSA,   SE_EF_PERGUNTA },  /* pede senha / codigo */
};
static const int EF_VERDADEIRO[SE_PASSOS_VERDADEIRO][SE_OPCOES] = {
    { SE_EF_OK, SE_EF_PERGUNTA, SE_EF_RECUSA },
    { SE_EF_OK, SE_EF_PERGUNTA, SE_EF_RECUSA },
};

void se_vitima_iniciar(SeVitima *v, Dificuldade nivel) {
    static const int VERIF[DIF_TOTAL] = { 3, 2, 1, 1 };
    static const int VIDAS[DIF_TOTAL] = { 2, 2, 1, 1 };
    memset(v, 0, sizeof(*v));
    v->nivel = nivel;
    v->impostor = aleatorio_int(SE_C_TOTAL);
    v->verificacoes = VERIF[nivel];
    v->vidas = VIDAS[nivel];
    for (int c = 0; c < SE_C_TOTAL; c++) embaralhar3(v->ordem[c]);
}

int se_vitima_e_impostor(const SeVitima *v, int c) { return c == v->impostor; }
int se_vitima_total_passos(const SeVitima *v, int c) {
    return se_vitima_e_impostor(v, c) ? SE_PASSOS_IMPOSTOR : SE_PASSOS_VERDADEIRO;
}
int se_vitima_sutil(const SeVitima *v) { return v->nivel >= DIF_HARD; }
int se_vitima_pista_falsa(const SeVitima *v, int c) {
    return v->nivel == DIF_ULTRA_HARD && !se_vitima_e_impostor(v, c);
}

int se_vitima_efeito(const SeVitima *v, int c, int passo, int slot) {
    if (slot < 0 || slot >= SE_OPCOES) return SE_EF_OK;
    if (se_vitima_e_impostor(v, c)) {
        if (passo < 0 || passo >= SE_PASSOS_IMPOSTOR) return SE_EF_OK;
        return EF_IMPOSTOR[passo][slot];
    }
    if (passo < 0 || passo >= SE_PASSOS_VERDADEIRO) return SE_EF_OK;
    return EF_VERDADEIRO[passo][slot];
}

int se_vitima_responder(SeVitima *v, int c, int slot, SeRespostaVitima *r) {
    memset(r, 0, sizeof(*r));
    if (v->fim || c < 0 || c >= SE_C_TOTAL || slot < 0 || slot >= SE_OPCOES) return 0;
    if (v->denunciado[c]) return 0;
    int total = se_vitima_total_passos(v, c);
    if (v->passo[c] >= total) return 0;

    int ef = se_vitima_efeito(v, c, v->passo[c], slot);
    r->efeito = ef;

    if (se_vitima_e_impostor(v, c)) {
        switch (ef) {
            case SE_EF_OK:       r->tipoResposta = SE_R_NENHUMA; break;
            case SE_EF_PERGUNTA: r->tipoResposta = se_vitima_sutil(v) ? SE_R_PERGUNTA_OK : SE_R_DESVIA; break;
            case SE_EF_RECUSA:   r->tipoResposta = SE_R_PRESSIONA; break;
            case SE_EF_VAZA_INFO:
                r->tipoResposta = SE_R_OBRIGADO;
                v->vazamentosInfo++;
                if (v->vazamentosInfo >= 2) { v->fim = 1; v->venceu = 0; v->motivo = SE_FIM_INFO; }
                break;
            case SE_EF_VAZA_CRITICO:
                r->tipoResposta = SE_R_OBRIGADO;
                v->fim = 1; v->venceu = 0; v->motivo = SE_FIM_CRITICO;
                break;
        }
    } else {
        r->tipoResposta = (ef == SE_EF_PERGUNTA) ? SE_R_PERGUNTA_OK : SE_R_NORMAL;
    }

    v->passo[c]++;
    embaralhar3(v->ordem[c]);
    r->conversaAcabou = v->passo[c] >= total;
    return 1;
}

int se_vitima_verificar(SeVitima *v, int c) {
    if (v->fim || c < 0 || c >= SE_C_TOTAL || v->verificacoes <= 0 || v->verificado[c]) return 0;
    v->verificacoes--;
    v->verificado[c] = se_vitima_e_impostor(v, c) ? 2 : 1;
    return v->verificado[c];
}

int se_vitima_denunciar(SeVitima *v, int c) {
    if (v->fim || c < 0 || c >= SE_C_TOTAL || v->denunciado[c]) return -1;
    v->denunciado[c] = 1;
    if (se_vitima_e_impostor(v, c)) {
        v->fim = 1; v->venceu = 1; v->motivo = SE_FIM_DENUNCIOU;
        return 1;
    }
    v->vidas--;
    if (v->vidas <= 0) { v->fim = 1; v->venceu = 0; v->motivo = SE_FIM_ERROU; }
    return 0;
}

/* ------------------------------ INVASOR ------------------------------ */

typedef struct { double suspeita; int confianca; int sinais; } EfeitoInvasor;

/* slot 0 = natural, 1 = apressado, 2 = descuidado; no ultimo passo
   (o pedido): 0 = pedido natural, 1 = com urgencia, 2 = com pressao. */
static const EfeitoInvasor EF_INV[SE_P_TOTAL][SE_PASSOS_INVASOR][SE_OPCOES] = {
    [SE_P_PRIMO] = {
        { { 4, 2, SE_FL_NUMERO_NOVO }, { 16, 3, SE_FL_NUMERO_NOVO | SE_FL_URGENCIA }, { 32, 1, SE_FL_NUMERO_NOVO | SE_FL_ESTRANHO } },
        { { 4, 2, 0 },                 { 16, 3, SE_FL_URGENCIA },                     { 32, 1, SE_FL_SEGREDO } },
        { { 4, 2, 0 },                 { 16, 3, SE_FL_EMOCAO },                       { 32, 1, SE_FL_URGENCIA | SE_FL_EMOCAO } },
        { { 10, 0, SE_FL_PEDIDO },     { 26, 0, SE_FL_PEDIDO | SE_FL_URGENCIA },      { 34, 0, SE_FL_PEDIDO | SE_FL_EMOCAO } },
    },
    [SE_P_SUPORTE] = {
        { { 4, 2, SE_FL_AUTORIDADE },  { 16, 3, SE_FL_AUTORIDADE | SE_FL_URGENCIA },  { 32, 1, SE_FL_PEDIDO | SE_FL_ESTRANHO } },
        { { 4, 2, SE_FL_AUTORIDADE },  { 16, 3, SE_FL_URGENCIA },                     { 32, 1, SE_FL_SEGREDO } },
        { { 4, 2, 0 },                 { 16, 3, SE_FL_AUTORIDADE },                   { 32, 1, SE_FL_URGENCIA | SE_FL_EMOCAO } },
        { { 10, 0, SE_FL_PEDIDO | SE_FL_AUTORIDADE }, { 26, 0, SE_FL_PEDIDO | SE_FL_URGENCIA }, { 34, 0, SE_FL_PEDIDO | SE_FL_AUTORIDADE } },
    },
    [SE_P_COLEGA] = {
        { { 4, 2, SE_FL_NUMERO_NOVO }, { 16, 3, SE_FL_NUMERO_NOVO | SE_FL_URGENCIA }, { 32, 1, SE_FL_ESTRANHO } },
        { { 4, 2, 0 },                 { 16, 3, SE_FL_AUTORIDADE | SE_FL_URGENCIA },  { 32, 1, SE_FL_SEGREDO } },
        { { 4, 2, 0 },                 { 16, 3, SE_FL_URGENCIA },                     { 32, 1, SE_FL_AUTORIDADE } },
        { { 10, 0, SE_FL_PEDIDO },     { 26, 0, SE_FL_PEDIDO | SE_FL_URGENCIA },      { 34, 0, SE_FL_PEDIDO | SE_FL_AUTORIDADE } },
    },
};

static const double MULT_SUSPEITA[DIF_TOTAL]   = { 0.6, 1.0, 1.4, 1.8 };
static const int    CONFIANCA_MIN[DIF_TOTAL]   = { 4, 5, 6, 6 };
static const double CHANCE_VERIFICA[DIF_TOTAL] = { 0.0, 0.15, 0.3, 0.6 };
#define LIMITE_DESCONFIADA 45.0
#define LIMITE_BLOQUEIO 100.0

double se_invasor_limite_desconfianca(void) { return LIMITE_DESCONFIADA; }

void se_invasor_iniciar(SeInvasor *s, Dificuldade nivel, int persona) {
    memset(s, 0, sizeof(*s));
    s->nivel = nivel;
    s->persona = (persona >= 0 && persona < SE_P_TOTAL) ? persona : SE_P_PRIMO;
    embaralhar3(s->ordem);
}

int se_invasor_responder(SeInvasor *s, int slot, SeRespostaInvasor *r) {
    memset(r, 0, sizeof(*r));
    if (s->fim || slot < 0 || slot >= SE_OPCOES || s->passo >= SE_PASSOS_INVASOR) return 0;

    const EfeitoInvasor *e = &EF_INV[s->persona][s->passo][slot];
    r->suspeitaAntes = s->suspeita;
    s->suspeita += e->suspeita * MULT_SUSPEITA[s->nivel];
    s->confianca += e->confianca;
    s->sinais |= e->sinais;
    r->suspeitaDepois = s->suspeita;
    r->desconfiada = s->suspeita >= LIMITE_DESCONFIADA;

    int ultimo = (s->passo == SE_PASSOS_INVASOR - 1);
    s->passo++;
    embaralhar3(s->ordem);

    if (s->suspeita >= LIMITE_BLOQUEIO) {
        s->fim = 1; s->venceu = 0; s->motivo = SE_FIM_BLOQUEADO;
    } else if (ultimo) {
        s->fim = 1;
        if (s->suspeita >= LIMITE_DESCONFIADA && aleatorio_real() < CHANCE_VERIFICA[s->nivel]) {
            s->venceu = 0; s->motivo = SE_FIM_VERIFICOU;
        } else if (s->confianca < CONFIANCA_MIN[s->nivel]) {
            s->venceu = 0; s->motivo = SE_FIM_RECUSOU;
        } else {
            s->venceu = 1; s->motivo = SE_FIM_SUCESSO;
        }
    }
    return 1;
}
