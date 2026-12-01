#ifndef CONFIG_H
#define CONFIG_H

#include <stddef.h>

/* Niveis de dificuldade: definem o tempo do jogo. */
typedef enum {
    DIF_EASY,       /* 60 segundos */
    DIF_OK,         /* 30 segundos */
    DIF_HARD,       /* 10 segundos */
    DIF_ULTRA_HARD, /*  3 segundos */
    DIF_TOTAL
} Dificuldade;

void config_definir_dificuldade(Dificuldade d);
Dificuldade config_dificuldade(void);

/* Tempo em segundos de uma dificuldade / da dificuldade atual. */
int config_tempo_de(Dificuldade d);
int config_tempo_segundos(void);

/* Nome fixo ("Easy", "Ok", "Hard", "Ultra Hard") e rotulo com
   tempo ("Easy (60s)"). */
const char *config_nome(Dificuldade d);
void config_rotulo(Dificuldade d, char *saida, size_t tam);

/* A partir de qual dificuldade o indicador visual de forca da
   senha (modo vitima) fica escondido. Em Hard e Ultra Hard o
   jogador nao tem mais essa ajuda: tempo curto demais para
   contar com feedback de forca. */
int config_mostrar_indicador_forca(Dificuldade d);

#endif /* CONFIG_H */