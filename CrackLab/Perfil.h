#ifndef PERFIL_H
#define PERFIL_H

#include "Bruteforce.h"

typedef struct {
    char usuario[64];
    unsigned char hash[HASH_TAM]; /* digest SHA-256 da senha, nunca a senha em texto puro */
    int sucesso;                  /* 1 = perfil criado; 0 = tempo esgotado (so no modo vitima) */
} Perfil;

/* Humano cria usuario + senha, com cronometro (tempo definido pela
   dificuldade) so para a senha. */
Perfil modo_vitima(void);

/* Bot cria uma senha sozinho - mais forte quanto maior a dificuldade
   escolhida - e o humano so espera, podendo consultar o manual do
   brute force digitando "manual". */
Perfil modo_invasor(void);

#endif /* PERFIL_H */