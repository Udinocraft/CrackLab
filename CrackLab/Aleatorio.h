#ifndef ALEATORIO_H
#define ALEATORIO_H

#include <stddef.h>

/*
 * Aleatorio.h
 * ---------------------------------------------------------
 * Numeros aleatorios do CrackLab. Tudo vem do gerador seguro do
 * sistema (getentropy), sem abrir arquivos e sem reserva: se ele
 * falhar, nada inseguro entra no lugar. Pode ser usado de varias
 * threads.
 *  - aleatorio_bytes: salt do Argon2id, ids de sessao. Devolve o
 *    erro, e quem chama tem que desistir do que ia fazer.
 *  - aleatorio_int / aleatorio_real: sorteios do jogo (senha do
 *    bot, ataques do bot, roteiros...). Nao tem como devolver erro:
 *    se a fonte falhar, encerram o programa. Por isso o main() e a
 *    API conferem a fonte antes de comecar.
 * ---------------------------------------------------------
 */

/* Preenche 'n' bytes (ate 256). 0 = ok, -1 = erro: nao use o buffer. */
int aleatorio_bytes(void *buf, size_t n) __attribute__((warn_unused_result));
int aleatorio_int(int n);                   /* 0..n-1 (n <= 0 -> 0) */
double aleatorio_real(void);                /* [0, 1) */

#endif /* ALEATORIO_H */
