#ifndef ALEATORIO_H
#define ALEATORIO_H

#include <stddef.h>

/*
 * Aleatorio.h
 * ---------------------------------------------------------
 * Numeros aleatorios do CrackLab.
 *  - aleatorio_bytes: bytes criptograficamente seguros (salt do
 *    Argon2id, ids de sessao). Le de /dev/urandom.
 *  - aleatorio_int: inteiro em [0, n) para sorteios do jogo
 *    (senha do bot, ataques do bot, roteiros...). Tambem usa
 *    /dev/urandom, entao e seguro chamar de varias threads.
 * ---------------------------------------------------------
 */

int aleatorio_bytes(void *buf, size_t n);   /* 0 = ok, -1 = erro */
int aleatorio_int(int n);                   /* 0..n-1 (n <= 0 -> 0) */
double aleatorio_real(void);                /* [0, 1) */

#endif /* ALEATORIO_H */
