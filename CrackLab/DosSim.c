/*
 * DosSim.c - ver DosSim.h. Modelo numerico simples; sem rede.
 */
#include "DosSim.h"
#include "Aleatorio.h"

#include <string.h>

static const int CUSTO[DS_D_TOTAL] = { 3, 2, 2, 1, 3, 2 };

/* Quanto cada defesa reduz cada vetor (0..1). */
static const double MITIGA[DS_D_TOTAL][DS_V_TOTAL] = {
    /*                 VOLUME PROTOC APLIC */
    [DS_D_CDN]      = { 0.85, 0.40, 0.10 },
    [DS_D_FIREWALL] = { 0.10, 0.80, 0.00 },
    [DS_D_LIMITE]   = { 0.00, 0.10, 0.60 },
    [DS_D_CACHE]    = { 0.00, 0.00, 0.40 },
    [DS_D_ESCALA]   = { 0.00, 0.00, 0.00 },
    [DS_D_DESAFIO]  = { 0.00, 0.00, 0.80 },
};
/* Peso de cada unidade de ataque na carga do servidor. */
static const double PESO[DS_V_TOTAL] = { 1.0, 1.2, 1.5 };

#define CAPACIDADE_BASE 100.0
#define LEGITIMO_BASE    45.0

int ds_custo(DosDefesa d) { return (d >= 0 && d < DS_D_TOTAL) ? CUSTO[d] : 99; }
int ds_orcamento(Dificuldade d) { static const int O[DIF_TOTAL] = { 7, 6, 6, 6 }; return O[d]; }
/* Orcamento do bot defensor (modo invasor): cresce com a dificuldade. */
static int orcamento_bot(Dificuldade d) { static const int O[DIF_TOTAL] = { 3, 4, 5, 6 }; return O[d]; }
double ds_meta_vitima(void) { return 0.75; }
double ds_meta_invasor(void) { return 0.60; }
int ds_nivel_intel(Dificuldade d) { return d == DIF_EASY ? 0 : (d == DIF_OK ? 1 : 2); }

int ds_vetor_principal(const DosJogo *j) {
    int m = 0;
    for (int v = 1; v < DS_V_TOTAL; v++) if (j->proximoAtaque[v] > j->proximoAtaque[m]) m = v;
    return m;
}

/* Roda os ticks de uma onda com ataque e defesas dados. A capacidade
   base do servidor e multiplicada por 'multCapacidade' (modo
   Administrador: linguagem mais ou menos eficiente). */
DosOnda ds_rodar_onda(const double *ataque, const int *defesas, double multCapacidade) {
    DosOnda o;
    memset(&o, 0, sizeof(o));
    memcpy(o.ataque, ataque, sizeof(o.ataque));
    memcpy(o.defesas, defesas, sizeof(o.defesas));

    double resta[DS_V_TOTAL];
    for (int v = 0; v < DS_V_TOTAL; v++) {
        double passa = 1.0;
        for (int d = 0; d < DS_D_TOTAL; d++) if (defesas[d]) passa *= (1.0 - MITIGA[d][v]);
        resta[v] = ataque[v] * passa;
    }
    double capacidade = CAPACIDADE_BASE * multCapacidade * (defesas[DS_D_ESCALA] ? 1.8 : 1.0);
    double perdaLegit = (defesas[DS_D_DESAFIO] ? 0.12 : 0.0) + (defesas[DS_D_LIMITE] ? 0.04 : 0.0);

    double soma = 0.0;
    for (int k = 0; k < DS_TICKS_ONDA; k++) {
        /* ataque sobe no inicio, pico no meio, cai no fim */
        static const double FORMA[DS_TICKS_ONDA] = { 0.5, 0.8, 1.0, 1.15, 1.15, 1.0, 0.85, 0.7 };
        double ruido = 0.9 + 0.2 * aleatorio_real();
        double legit = LEGITIMO_BASE * (0.9 + 0.2 * aleatorio_real());
        double carga = legit;
        for (int v = 0; v < DS_V_TOTAL; v++) carga += resta[v] * PESO[v] * FORMA[k] * ruido;

        double disp = (carga <= capacidade) ? 1.0 : capacidade / carga;
        if (carga > capacidade * 1.6) disp *= 0.5;   /* sobrecarga forte: servidor engasga */
        disp *= (1.0 - perdaLegit);

        o.ticks[k].carga = carga;
        o.ticks[k].capacidade = capacidade;
        o.ticks[k].disponibilidade = disp;
        soma += disp;
    }
    o.disponibilidadeOnda = soma / DS_TICKS_ONDA;
    return o;
}

int ds_vetor_mais_aberto(const int *defesas) {
    int foco = 0;
    double melhorPassa = -1.0;
    for (int v = 0; v < DS_V_TOTAL; v++) {
        double passa = PESO[v];
        for (int d = 0; d < DS_D_TOTAL; d++) if (defesas[d]) passa *= (1.0 - MITIGA[d][v]);
        if (passa > melhorPassa) { melhorPassa = passa; foco = v; }
    }
    return foco;
}

void ds_distribuir_ataque(double total, int foco, double *saida) {
    double pesos[DS_V_TOTAL];
    double soma = 0.0;
    for (int v = 0; v < DS_V_TOTAL; v++) { pesos[v] = (v == foco ? 3.0 : 0.6 + aleatorio_real()); soma += pesos[v]; }
    for (int v = 0; v < DS_V_TOTAL; v++) saida[v] = total * pesos[v] / soma;
}

/* Ataque do bot (modo vitima): forca cresce a cada onda; em Hard/Ultra
   ele muda o foco para o vetor que voce menos protegeu. */
static void sortear_ataque(DosJogo *j, const int *defesasUltima) {
    static const double BASE[DIF_TOTAL] = { 110, 135, 155, 175 };
    double total = BASE[j->dif] * (1.0 + 0.12 * (j->onda - 1));
    int foco = aleatorio_int(DS_V_TOTAL);
    if (defesasUltima && j->dif >= DIF_HARD) foco = ds_vetor_mais_aberto(defesasUltima);
    ds_distribuir_ataque(total, foco, j->proximoAtaque);
}

void ds_iniciar(DosJogo *j, Dificuldade d, int modoInvasor) {
    memset(j, 0, sizeof(*j));
    j->dif = d;
    j->modoInvasor = modoInvasor;
    j->onda = 1;
    if (!modoInvasor) sortear_ataque(j, NULL);
}

static void fechar_onda(DosJogo *j, const DosOnda *o) {
    j->somaDisp += o->disponibilidadeOnda;
    j->ondasJogadas++;
    if (j->ondasJogadas >= DS_TOTAL_ONDAS) {
        double media = j->somaDisp / j->ondasJogadas;
        j->fim = 1;
        j->venceu = j->modoInvasor ? (media <= ds_meta_invasor()) : (media >= ds_meta_vitima());
    } else {
        j->onda++;
    }
}

DosOnda ds_vitima_onda(DosJogo *j, const int *defesas, int qtd, int atrasado) {
    DosOnda o;
    memset(&o, 0, sizeof(o));
    if (j->fim || j->modoInvasor) return o;

    int ativas[DS_D_TOTAL] = {0};
    int orc = ds_orcamento(j->dif);
    if (!atrasado) {
        for (int i = 0; i < qtd; i++) {
            int d = defesas[i];
            if (d < 0 || d >= DS_D_TOTAL || ativas[d] || CUSTO[d] > orc) continue;
            orc -= CUSTO[d];
            ativas[d] = 1;
        }
    }
    o = ds_rodar_onda(j->proximoAtaque, ativas, 1.0);
    fechar_onda(j, &o);
    if (!j->fim) sortear_ataque(j, ativas);
    return o;
}

/* Bot defensor (modo invasor): escolhe defesas para a onda.
   Easy: aleatorio. Ok/Hard/Ultra: reage ao foco da sua ultima onda,
   com chance crescente de acertar. */
static void bot_defende(const DosJogo *j, int *ativas) {
    static const double REAGE[DIF_TOTAL] = { 0.0, 0.5, 0.8, 1.0 };
    int orc = orcamento_bot(j->dif);
    memset(ativas, 0, sizeof(int) * DS_D_TOTAL);

    int temHistorico = j->ondasJogadas > 0;
    int foco = 0;
    for (int v = 1; v < DS_V_TOTAL; v++) if (j->ultimaAlocacao[v] > j->ultimaAlocacao[foco]) foco = v;

    int prioridade[3 + 1 + DS_D_TOTAL];   /* contra o foco, contra o segundo vetor e o sorteio (com repetidas) */
    int n = 0;
    if (temHistorico && aleatorio_real() < REAGE[j->dif]) {
        static const int CONTRA[DS_V_TOTAL][3] = {
            { DS_D_CDN, DS_D_ESCALA, DS_D_FIREWALL },
            { DS_D_FIREWALL, DS_D_CDN, DS_D_ESCALA },
            { DS_D_DESAFIO, DS_D_CACHE, DS_D_LIMITE },
        };
        for (int i = 0; i < 3; i++) prioridade[n++] = CONTRA[foco][i];
        /* Ultra: tambem cobre o segundo vetor mais usado */
        if (j->dif == DIF_ULTRA_HARD) {
            int seg = (foco + 1) % DS_V_TOTAL;
            for (int v = 0; v < DS_V_TOTAL; v++)
                if (v != foco && j->ultimaAlocacao[v] > j->ultimaAlocacao[seg]) seg = v;
            prioridade[n++] = CONTRA[seg][0];
        }
    }
    int sorteio[DS_D_TOTAL];
    for (int d = 0; d < DS_D_TOTAL; d++) sorteio[d] = d;
    for (int i = DS_D_TOTAL - 1; i > 0; i--) { int k = aleatorio_int(i + 1); int t = sorteio[i]; sorteio[i] = sorteio[k]; sorteio[k] = t; }
    for (int d = 0; d < DS_D_TOTAL; d++) prioridade[n++] = sorteio[d];

    for (int i = 0; i < n; i++) {
        int d = prioridade[i];
        if (!ativas[d] && CUSTO[d] <= orc) { ativas[d] = 1; orc -= CUSTO[d]; }
    }
}

DosOnda ds_invasor_onda(DosJogo *j, const int *alocacao, int atrasado) {
    DosOnda o;
    memset(&o, 0, sizeof(o));
    if (j->fim || !j->modoInvasor) return o;

    int pts[DS_V_TOTAL] = {0};
    int total = 0;
    if (!atrasado) {
        for (int v = 0; v < DS_V_TOTAL; v++) {
            int p = alocacao[v] < 0 ? 0 : alocacao[v];
            if (total + p > DS_PONTOS_INVASOR) p = DS_PONTOS_INVASOR - total;
            pts[v] = p;
            total += p;
        }
    }
    if (total == 0) { pts[0] = pts[1] = 3; pts[2] = 4; } /* tempo esgotou: ataque padrao */

    double ataque[DS_V_TOTAL];
    for (int v = 0; v < DS_V_TOTAL; v++) ataque[v] = pts[v] * 26.0;

    int ativas[DS_D_TOTAL];
    bot_defende(j, ativas);
    o = ds_rodar_onda(ataque, ativas, 1.0);
    for (int v = 0; v < DS_V_TOTAL; v++) j->ultimaAlocacao[v] = pts[v];
    fechar_onda(j, &o);
    return o;
}
