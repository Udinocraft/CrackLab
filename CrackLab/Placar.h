#ifndef PLACAR_H
#define PLACAR_H

/*
 * Placar.h
 * ---------------------------------------------------------
 * Placar e historico de partidas, salvo em
 * "cracklab_historico.txt" (uma linha por partida).
 * Cada partida tem um lado vencedor:
 *   - defesa resistiu -> ponto da VITIMA
 *   - ataque venceu   -> ponto do INVASOR
 * e conta tambem vitorias/derrotas do proprio jogador.
 * Funcoes seguras para varias threads (o servidor HTTP atende
 * cada requisicao numa thread).
 * ---------------------------------------------------------
 */

typedef enum { MODO_VITIMA, MODO_INVASOR } Modo;

typedef enum {
    ATQ_FORCA_BRUTA,
    ATQ_SQL_INJECTION,
    ATQ_DOS,
    ATQ_ENG_SOCIAL,
    ATQ_TOTAL
} TipoAtaque;

typedef struct {
    long long quando;            /* timestamp (time_t) */
    int modo;                    /* Modo */
    int ataque;                  /* TipoAtaque */
    int dificuldade;             /* Dificuldade (ou nivel do bot na eng. social) */
    int usuarioVenceu;           /* 1 = o jogador venceu */
    int ataqueVenceu;            /* 1 = ponto do INVASOR, 0 = ponto da VITIMA */
    double pontos;               /* metrica do modo (ex.: log10 combinacoes, uptime...) */
    char usuario[64];
} Partida;

typedef struct {
    int pontosVitima, pontosInvasor;
    int vitorias, derrotas;
    int sequenciaAtual;          /* >0 vitorias seguidas, <0 derrotas seguidas */
    int melhorSequencia;
    int total;
} ResumoPlacar;

void placar_carregar(void);
void placar_registrar(const Partida *p);
ResumoPlacar placar_resumo(void);

/* Copia as 'max' partidas mais recentes (mais nova primeiro).
   Devolve quantas copiou. */
int placar_ultimas(Partida *saida, int max);

#endif /* PLACAR_H */
