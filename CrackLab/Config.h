#ifndef CONFIG_H
#define CONFIG_H

#include <stddef.h>

/*
 * Config.h
 * ---------------------------------------------------------
 * Dificuldade do jogo. Nos modos Forca Bruta, SQL Injection e
 * DoS ela define o TEMPO de cada decisao/rodada. Na Engenharia
 * Social nao ha tempo: ela vira so o NIVEL DO BOT.
 * ---------------------------------------------------------
 */

typedef enum {
    DIF_EASY,       /* 60 segundos */
    DIF_OK,         /* 30 segundos */
    DIF_HARD,       /* 10 segundos */
    DIF_ULTRA_HARD, /*  3 segundos */
    DIF_TOTAL
} Dificuldade;

void config_definir_dificuldade(Dificuldade d);
Dificuldade config_dificuldade(void);

int config_tempo_de(Dificuldade d);
int config_tempo_segundos(void);

const char *config_nome(Dificuldade d);

/* Em Hard e Ultra Hard o indicador de forca da senha fica escondido. */
int config_mostrar_indicador_forca(Dificuldade d);

/* Converte inteiro vindo da API em Dificuldade valida. */
Dificuldade config_validar(int valor);

#endif /* CONFIG_H */
