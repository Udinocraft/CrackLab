#ifndef DOSSIM_H
#define DOSSIM_H

#include "Config.h"

/*
 * DosSim.h
 * ---------------------------------------------------------
 * Modo "DoS" - SIMULACAO abstrata de carga x capacidade de um
 * servidor ficticio. Nao gera trafego de rede nenhum: "trafego"
 * aqui sao numeros num modelo simples.
 *
 * A partida tem ONDAS. Antes de cada onda ha uma fase de
 * planejamento com o tempo da dificuldade; depois a onda roda
 * (alguns "ticks") e mostra o grafico de carga.
 *
 * VITIMA: escolha defesas dentro do orcamento da onda para manter
 *   o site no ar para os usuarios legitimos (disponibilidade).
 * INVASOR: distribua seus pontos de ataque entre os 3 vetores;
 *   o bot defensor reage ao que voce fez na onda anterior. Derrube
 *   a disponibilidade media abaixo da meta.
 * ---------------------------------------------------------
 */

typedef enum { DS_V_VOLUME, DS_V_PROTOCOLO, DS_V_APLICACAO, DS_V_TOTAL } DosVetor;

typedef enum {
    DS_D_CDN,        /* CDN / limpeza de trafego */
    DS_D_FIREWALL,   /* regras de firewall / protecao de protocolo */
    DS_D_LIMITE,     /* limite de requisicoes por cliente */
    DS_D_CACHE,      /* cache de paginas */
    DS_D_ESCALA,     /* autoescala (mais capacidade) */
    DS_D_DESAFIO,    /* desafio anti-bot (atrapalha um pouco usuarios reais) */
    DS_D_TOTAL
} DosDefesa;

#define DS_TICKS_ONDA 8
#define DS_TOTAL_ONDAS 5
#define DS_PONTOS_INVASOR 10

typedef struct {
    double carga;        /* carga total recebida (unidades) */
    double capacidade;
    double disponibilidade; /* 0..1 dos usuarios legitimos atendidos */
} DosTick;

typedef struct {
    DosTick ticks[DS_TICKS_ONDA];
    double ataque[DS_V_TOTAL];      /* forca por vetor nesta onda */
    int defesas[DS_D_TOTAL];        /* defesas ativas nesta onda */
    double disponibilidadeOnda;
} DosOnda;

typedef struct {
    Dificuldade dif;
    int modoInvasor;
    int onda;                       /* 1..DS_TOTAL_ONDAS (proxima a jogar) */
    double somaDisp;
    int ondasJogadas;
    double proximoAtaque[DS_V_TOTAL];  /* vitima: ataque ja sorteado da proxima onda */
    double ultimaAlocacao[DS_V_TOTAL]; /* invasor: o que o jogador fez na onda anterior */
    int fim, venceu;
} DosJogo;

int ds_custo(DosDefesa d);
int ds_orcamento(Dificuldade d);     /* orcamento por onda da vitima */
double ds_meta_vitima(void);         /* disponibilidade minima para a vitima vencer */
double ds_meta_invasor(void);        /* disponibilidade maxima para o invasor vencer */

/* Nivel de informacao que a vitima recebe sobre a proxima onda:
   0 = tudo (forca por vetor), 1 = so o vetor principal, 2 = nada. */
int ds_nivel_intel(Dificuldade d);
int ds_vetor_principal(const DosJogo *j);

void ds_iniciar(DosJogo *j, Dificuldade d, int modoInvasor);

/* Vitima joga uma onda com as defesas escolhidas (respeita o orcamento). */
DosOnda ds_vitima_onda(DosJogo *j, const int *defesas, int qtd, int atrasado);

/* Invasor joga uma onda com a alocacao de pontos [volume, protocolo, aplicacao]. */
DosOnda ds_invasor_onda(DosJogo *j, const int *alocacao, int atrasado);

/* Pecas do modelo, usadas tambem pelo modo Administrador. */
DosOnda ds_rodar_onda(const double *ataque, const int *defesas, double multCapacidade);
/* Reparte 'total' entre os vetores, com 'foco' recebendo a maior parte. */
void ds_distribuir_ataque(double total, int foco, double *saida);
/* Vetor que mais passa pelas defesas dadas. */
int ds_vetor_mais_aberto(const int *defesas);

#endif /* DOSSIM_H */
