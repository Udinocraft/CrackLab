#ifndef PLACAR_H
#define PLACAR_H

/*
 * Placar.h
 * ---------------------------------------------------------
 * Registro das partidas em "cracklab_historico.txt" (uma linha
 * por partida), usado so quando o servidor roda no proprio
 * computador. Ao chegar a 1 MiB, o arquivo passa a se chamar
 * "cracklab_historico.1.txt" e outro comeca. O placar mostrado na interface (pontos de cada
 * lado, vitorias, sequencias) e calculado no navegador.
 * Cada partida tem um lado vencedor:
 *   - defesa resistiu -> ponto da VITIMA
 *   - ataque venceu   -> ponto do INVASOR
 * Seguro para varias threads.
 * ---------------------------------------------------------
 */

typedef enum { MODO_VITIMA, MODO_INVASOR, MODO_ADMIN } Modo;   /* ADMIN: so assiste (bot x bot) */

typedef enum {
    ATQ_FORCA_BRUTA,
    ATQ_SQL_INJECTION,
    ATQ_DOS,
    ATQ_ENG_SOCIAL,
    ATQ_TOTAL
} TipoAtaque;

/* Nome do jogador em UTF-8: o campo da tela aceita 40 unidades UTF-16,
   que ocupam ate 120 bytes. */
#define TAM_USUARIO 128

typedef struct {
    long long quando;            /* timestamp (time_t) */
    int modo;                    /* Modo */
    int ataque;                  /* TipoAtaque */
    int dificuldade;             /* Dificuldade (ou nivel do bot na eng. social) */
    int usuarioVenceu;           /* 1 = o jogador venceu */
    int ataqueVenceu;            /* 1 = ponto do INVASOR, 0 = ponto da VITIMA */
    double pontos;               /* metrica do modo (ex.: log10 combinacoes, uptime...) */
    char usuario[TAM_USUARIO];
} Partida;

/* Acrescenta a partida ao arquivo (so no modo local). O placar que
   aparece na tela fica no navegador de cada jogador. */
void placar_registrar(const Partida *p);

#endif /* PLACAR_H */
