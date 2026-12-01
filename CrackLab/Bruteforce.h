#ifndef BRUTEFORCE_H
#define BRUTEFORCE_H

#include <stddef.h>

/* Conjunto de caracteres usado tanto para criar quanto para
   atacar senhas (definido em Bruteforce.c). */
extern const char CHARSET[];

/* Tamanho em bytes de um digest SHA-256. */
#define HASH_TAM 32

/* Hash criptografico SHA-256 (RFC 6234 / FIPS 180-4), implementado
   do zero em Bruteforce.c. Substitui o antigo DJB2: nao guarda a
   senha em texto puro na memoria/struct, e o ataque de forca bruta
   agora precisa comparar digests de 32 bytes em vez de um unico
   "unsigned long", exatamente como aconteceria contra um hash real. */
void hash_senha(const char *str, unsigned char saida[HASH_TAM]);

/* Compara dois digests SHA-256. Retorna 1 se forem iguais. */
int hash_igual(const unsigned char a[HASH_TAM], const unsigned char b[HASH_TAM]);

typedef struct {
    int quebrada;                /* 1 = senha encontrada, 0 = resistiu ao ataque */
    char senhaEncontrada[32];    /* valida somente se quebrada == 1 */
    unsigned long tentativas;    /* total de combinacoes testadas de verdade */
    double segundosGastos;       /* tempo real gasto no ataque */
} ResultadoAtaque;

/* Ataca com toda a forca o hash SHA-256 informado. Imprime o
   progresso no stdout e devolve o resultado para quem chamou
   decidir o vencedor do jogo. */
ResultadoAtaque atacar(const char *usuario, const unsigned char hashAlvo[HASH_TAM]);

#endif /* BRUTEFORCE_H */