/*
 * EngSocial.c - regras do modo Engenharia Social. Ver EngSocial.h.
 */
#include "EngSocial.h"
#include "Aleatorio.h"

#include <string.h>

static const char *const NOMES_CONTATO[SE_C_TOTAL] = {
    "mae", "irmao", "amiga", "suporte", "pai", "socia", "cliente", "contador", "banco", "entrega"
};
static const char *const NOMES_PERSONA[SE_P_TOTAL] = { "primo", "suporte", "colega" };
static const char *const NOMES_SINAL[SE_FL_TOTAL] = {
    "numero_novo", "urgencia", "autoridade", "pedido", "emocao", "segredo", "estranho"
};
static const struct { const char *nome; int resistencia; } ALVOS[SE_A_TOTAL] = {
    [SE_A_MARINA] = { "marina", 50 }, [SE_A_CAIO]   = { "caio", 10 }, [SE_A_CIDA]  = { "cida", 90 },
    [SE_A_BETO]   = { "beto", 30 },   [SE_A_LIVIA]  = { "livia", 70 }, [SE_A_RENATA] = { "renata", 100 },
    [SE_A_DUDA]   = { "duda", 20 },   [SE_A_OTAVIO] = { "otavio", 80 }, [SE_A_SONIA] = { "sonia", 40 },
    [SE_A_HUGO]   = { "hugo", 60 },
};

const char *se_nome_contato(int c) { return (c >= 0 && c < SE_C_TOTAL) ? NOMES_CONTATO[c] : "?"; }
const char *se_nome_persona(int p) { return (p >= 0 && p < SE_P_TOTAL) ? NOMES_PERSONA[p] : "?"; }
const char *se_nome_sinal(int i)   { return (i >= 0 && i < SE_FL_TOTAL) ? NOMES_SINAL[i] : "?"; }
const char *se_nome_alvo(int a)    { return (a >= 0 && a < SE_A_TOTAL) ? ALVOS[a].nome : "?"; }
int se_alvo_resistencia(int a)     { return (a >= 0 && a < SE_A_TOTAL) ? ALVOS[a].resistencia : 0; }

int se_contatos_padrao(Dificuldade d) {
    static const int PADRAO[DIF_TOTAL] = { 5, 6, 8, 10 };
    return PADRAO[config_validar(d)];
}
int se_contatos_validar(long long pedido, Dificuldade d) {
    if (pedido <= 0) return se_contatos_padrao(d);
    return pedido < SE_CONTATOS_MIN ? SE_CONTATOS_MIN : pedido > SE_CONTATOS_MAX ? SE_CONTATOS_MAX : (int)pedido;
}
int se_sorteia_alvo(Dificuldade d) { return d >= DIF_HARD; }

static void embaralhar(int *o, int n) {
    for (int i = 0; i < n; i++) o[i] = i;
    for (int i = n - 1; i > 0; i--) { int j = aleatorio_int(i + 1); int t = o[i]; o[i] = o[j]; o[j] = t; }
}

static int dialogo_valido(int d) { return (d >= 0 && d < SE_DIALOGO_TOTAL) ? d : SE_DIALOGO_NORMAL; }

/* Um roteiro e a lista de etapas de uma conversa, terminada em -1. */
static int etapa_de(const int *roteiro, int passo) {
    if (passo < 0) return -1;
    for (int i = 0; i < passo; i++) if (roteiro[i] < 0) return -1;
    return roteiro[passo];
}
static int tamanho_de(const int *roteiro) {
    int n = 0;
    while (roteiro[n] >= 0) n++;
    return n;
}

/* ------------------------------ VITIMA ------------------------------ */

/* A historia do impostor tem tres etapas (se apresenta, pede algo
   "pequeno", pede a senha ou o codigo); a do contato verdadeiro, duas. */
static const int ROTEIRO_IMPOSTOR[SE_DIALOGO_TOTAL][6] = {
    [SE_DIALOGO_POUCO]  = { 0, 2, -1 },
    [SE_DIALOGO_NORMAL] = { 0, 1, 2, -1 },
    [SE_DIALOGO_MUITO]  = { 0, SE_PAPO, 1, SE_PAPO + 1, 2, -1 },
};
static const int ROTEIRO_VERDADEIRO[SE_DIALOGO_TOTAL][5] = {
    [SE_DIALOGO_POUCO]  = { 0, -1 },
    [SE_DIALOGO_NORMAL] = { 0, 1, -1 },
    [SE_DIALOGO_MUITO]  = { 0, SE_PAPO, 1, SE_PAPO + 1, -1 },
};

/* Efeito de cada opcao (slot) em cada etapa. Os textos de cada slot
   ficam no front-end com a chave correspondente. */
static const int EF_IMPOSTOR[3][SE_OPCOES] = {
    { SE_EF_OK,           SE_EF_PERGUNTA, SE_EF_RECUSA },    /* se apresenta */
    { SE_EF_VAZA_INFO,    SE_EF_PERGUNTA, SE_EF_RECUSA },    /* pede algo "pequeno" */
    { SE_EF_VAZA_CRITICO, SE_EF_RECUSA,   SE_EF_PERGUNTA },  /* pede senha / codigo */
};
static const int EF_VERDADEIRO[SE_OPCOES] = { SE_EF_OK, SE_EF_PERGUNTA, SE_EF_RECUSA };

/* Conversa fiada: a segunda sonda um habito do jogador, e a opcao 0 conta.
   So pesa com o impostor que ja tem o e-mail do painel. Antes disso a
   resposta parece inofensiva e nao avisa nada: o aviso entregaria quem ele e. */
static int papo_vaza(const SeVitima *v, int c, int etapa, int slot) {
    return etapa == SE_PAPO + 1 && slot == 0 && v->vazamentosInfo > 0 && se_vitima_e_impostor(v, c);
}

#define CONTATOS_CLASSICOS 4

void se_vitima_iniciar(SeVitima *v, Dificuldade dif, int contatos, Dificuldade nivel, int dialogo) {
    static const int VERIF[DIF_TOTAL] = { 3, 2, 1, 1 };
    static const int VIDAS[DIF_TOTAL] = { 2, 2, 1, 1 };
    memset(v, 0, sizeof(*v));
    v->nivel = nivel;
    v->dialogo = dialogo_valido(dialogo);
    v->verificacoes = VERIF[dif];
    v->vidas = VIDAS[dif];
    if (contatos == 0) {
        v->qtd = CONTATOS_CLASSICOS;
        for (int c = 0; c < v->qtd; c++) v->quem[c] = c;
    } else {
        v->qtd = se_contatos_validar(contatos, dif);
        embaralhar(v->quem, SE_C_TOTAL);
    }
    v->impostor = aleatorio_int(v->qtd);
    for (int c = 0; c < v->qtd; c++) embaralhar(v->ordem[c], SE_OPCOES);
}

static const int *roteiro_vitima(const SeVitima *v, int c) {
    return se_vitima_e_impostor(v, c) ? ROTEIRO_IMPOSTOR[v->dialogo] : ROTEIRO_VERDADEIRO[v->dialogo];
}

int se_vitima_contato(const SeVitima *v, int c) { return (c >= 0 && c < v->qtd) ? v->quem[c] : -1; }
int se_vitima_e_impostor(const SeVitima *v, int c) { return c == v->impostor; }
int se_vitima_total_passos(const SeVitima *v, int c) { return tamanho_de(roteiro_vitima(v, c)); }
int se_vitima_etapa(const SeVitima *v, int c, int passo) { return etapa_de(roteiro_vitima(v, c), passo); }

/* No nivel medio o impostor comeca convincente e se entrega quando pede algo. */
int se_vitima_sutil(const SeVitima *v, int etapa) {
    return v->nivel >= DIF_HARD || (v->nivel == DIF_OK && etapa == 0);
}
int se_vitima_pista_falsa(const SeVitima *v, int c) {
    return v->nivel == DIF_ULTRA_HARD && !se_vitima_e_impostor(v, c);
}

int se_vitima_efeito(const SeVitima *v, int c, int passo, int slot) {
    int etapa = se_vitima_etapa(v, c, passo);
    if (slot < 0 || slot >= SE_OPCOES || etapa < 0) return SE_EF_OK;
    if (etapa >= SE_PAPO) return papo_vaza(v, c, etapa, slot) ? SE_EF_VAZA_INFO : SE_EF_OK;
    return se_vitima_e_impostor(v, c) ? EF_IMPOSTOR[etapa][slot] : EF_VERDADEIRO[slot];
}

int se_vitima_responder(SeVitima *v, int c, int slot, SeRespostaVitima *r) {
    memset(r, 0, sizeof(*r));
    if (v->fim || c < 0 || c >= v->qtd || slot < 0 || slot >= SE_OPCOES) return 0;
    if (v->denunciado[c]) return 0;
    int etapa = se_vitima_etapa(v, c, v->passo[c]);
    if (etapa < 0) return 0;

    int ef = se_vitima_efeito(v, c, v->passo[c], slot);
    r->efeito = ef;

    if (etapa >= SE_PAPO) {
        r->tipoResposta = SE_R_NORMAL;
    } else if (se_vitima_e_impostor(v, c)) {
        switch (ef) {
            case SE_EF_PERGUNTA: r->tipoResposta = se_vitima_sutil(v, etapa) ? SE_R_PERGUNTA_OK : SE_R_DESVIA; break;
            case SE_EF_RECUSA:   r->tipoResposta = SE_R_PRESSIONA; break;
            case SE_EF_VAZA_INFO:
            case SE_EF_VAZA_CRITICO: r->tipoResposta = SE_R_OBRIGADO; break;
            default:             r->tipoResposta = SE_R_NENHUMA; break;
        }
    } else {
        r->tipoResposta = (ef == SE_EF_PERGUNTA) ? SE_R_PERGUNTA_OK : SE_R_NORMAL;
    }

    if (ef == SE_EF_VAZA_INFO && ++v->vazamentosInfo >= 2) { v->fim = 1; v->venceu = 0; v->motivo = SE_FIM_INFO; }
    if (ef == SE_EF_VAZA_CRITICO) { v->fim = 1; v->venceu = 0; v->motivo = SE_FIM_CRITICO; }

    v->passo[c]++;
    embaralhar(v->ordem[c], SE_OPCOES);
    r->conversaAcabou = se_vitima_etapa(v, c, v->passo[c]) < 0;
    return 1;
}

int se_vitima_verificar(SeVitima *v, int c) {
    if (v->fim || c < 0 || c >= v->qtd || v->verificacoes <= 0 || v->verificado[c]) return 0;
    v->verificacoes--;
    v->verificado[c] = se_vitima_e_impostor(v, c) ? 2 : 1;
    return v->verificado[c];
}

int se_vitima_denunciar(SeVitima *v, int c) {
    if (v->fim || c < 0 || c >= v->qtd || v->denunciado[c]) return -1;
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

/* Etapas: 0 se apresenta, 1 puxa assunto, 2 prepara o pedido, 3 pede o
   codigo. Com pouco dialogo, cada disfarce pula a que faz menos falta. */
static const int ROTEIRO_CURTO[SE_P_TOTAL][4] = {
    [SE_P_PRIMO] = { 0, 2, 3, -1 }, [SE_P_SUPORTE] = { 0, 1, 3, -1 }, [SE_P_COLEGA] = { 0, 2, 3, -1 },
};
static const int ROTEIRO_NORMAL[SE_PASSOS_INVASOR + 1] = { 0, 1, 2, 3, -1 };
static const int ROTEIRO_LONGO[SE_PASSOS_INVASOR_MAX + 1] = { 0, 1, SE_PAPO, 2, SE_PAPO + 1, 3, -1 };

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

/* Conversa fiada: natural, quase nao pesa; cada descuido a mais, sim. */
static const EfeitoInvasor EF_INV_PAPO[2][SE_OPCOES] = {
    { { 1, 1, 0 }, { 12, 1, SE_FL_URGENCIA }, { 26, 0, SE_FL_ESTRANHO } },
    { { 1, 1, 0 }, { 12, 1, SE_FL_URGENCIA }, { 26, 0, SE_FL_SEGREDO } },
};

static const double MULT_SUSPEITA[DIF_TOTAL]   = { 0.6, 1.0, 1.4, 1.8 };
static const int    FOLGA_CONFIANCA[DIF_TOTAL] = { 2, 1, 0, 0 };   /* quanto falta para uma conversa toda natural */
static const double CHANCE_VERIFICA[DIF_TOTAL] = { 0.0, 0.15, 0.3, 0.6 };
#define LIMITE_DESCONFIADA 45.0
#define LIMITE_BLOQUEIO 100.0

double se_invasor_limite_desconfianca(void) { return LIMITE_DESCONFIADA; }

static const int *roteiro_invasor(const SeInvasor *s) {
    return s->dialogo == SE_DIALOGO_POUCO ? ROTEIRO_CURTO[s->persona]
         : s->dialogo == SE_DIALOGO_MUITO ? ROTEIRO_LONGO : ROTEIRO_NORMAL;
}
int se_invasor_total_passos(const SeInvasor *s) { return tamanho_de(roteiro_invasor(s)); }
int se_invasor_etapa(const SeInvasor *s, int passo) { return etapa_de(roteiro_invasor(s), passo); }

static const EfeitoInvasor *efeito_invasor(const SeInvasor *s, int etapa, int slot) {
    return etapa >= SE_PAPO ? &EF_INV_PAPO[etapa - SE_PAPO][slot] : &EF_INV[s->persona][etapa][slot];
}

/* A Marina (50) e a referencia: x1. Vai de x0,68 (Caio) a x1,4 (Renata). */
static double mult_alvo(int alvo) { return 0.6 + 0.8 * se_alvo_resistencia(alvo) / 100.0; }

/* Uma conversa toda natural sempre basta; uma toda descuidada, nunca. */
static int confianca_minima(const SeInvasor *s) {
    int natural = 0, descuidada = 0;
    for (int i = 0; i < se_invasor_total_passos(s); i++) {
        natural += efeito_invasor(s, se_invasor_etapa(s, i), 0)->confianca;
        descuidada += efeito_invasor(s, se_invasor_etapa(s, i), 2)->confianca;
    }
    int minima = natural - FOLGA_CONFIANCA[s->nivel];
    return minima > descuidada ? minima : descuidada + 1;
}

void se_invasor_iniciar(SeInvasor *s, Dificuldade nivel, int persona, int alvo, int dialogo) {
    memset(s, 0, sizeof(*s));
    s->nivel = nivel;
    s->persona = (persona >= 0 && persona < SE_P_TOTAL) ? persona : SE_P_PRIMO;
    s->alvo = (alvo >= 0 && alvo < SE_A_TOTAL) ? alvo : SE_A_MARINA;
    s->dialogo = dialogo_valido(dialogo);
    embaralhar(s->ordem, SE_OPCOES);
}

int se_invasor_responder(SeInvasor *s, int slot, SeRespostaInvasor *r) {
    memset(r, 0, sizeof(*r));
    int etapa = se_invasor_etapa(s, s->passo);
    if (s->fim || slot < 0 || slot >= SE_OPCOES || etapa < 0) return 0;

    const EfeitoInvasor *e = efeito_invasor(s, etapa, slot);
    r->suspeitaAntes = s->suspeita;
    s->suspeita += e->suspeita * MULT_SUSPEITA[s->nivel] * mult_alvo(s->alvo);
    s->confianca += e->confianca;
    s->sinais |= e->sinais;
    r->suspeitaDepois = s->suspeita;
    r->desconfiada = s->suspeita >= LIMITE_DESCONFIADA;

    s->passo++;
    int ultimo = se_invasor_etapa(s, s->passo) < 0;
    embaralhar(s->ordem, SE_OPCOES);

    if (s->suspeita >= LIMITE_BLOQUEIO) {
        s->fim = 1; s->venceu = 0; s->motivo = SE_FIM_BLOQUEADO;
    } else if (ultimo) {
        s->fim = 1;
        if (s->suspeita >= LIMITE_DESCONFIADA && aleatorio_real() < CHANCE_VERIFICA[s->nivel]) {
            s->venceu = 0; s->motivo = SE_FIM_VERIFICOU;
        } else if (s->confianca < confianca_minima(s)) {
            s->venceu = 0; s->motivo = SE_FIM_RECUSOU;
        } else {
            s->venceu = 1; s->motivo = SE_FIM_SUCESSO;
        }
    }
    return 1;
}
