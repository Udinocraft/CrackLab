/*
 * Aleatorio.c - ver Aleatorio.h
 */
#define _DEFAULT_SOURCE   /* getentropy() */
#include "Aleatorio.h"

#include <stdint.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/random.h>

int aleatorio_bytes(void *buf, size_t n) { return getentropy(buf, n) == 0 ? 0 : -1; }

static uint32_t sortear(void) {
    uint32_t x;
    if (aleatorio_bytes(&x, sizeof(x)) != 0) {
        fputs("getentropy() falhou no meio de um sorteio: encerrando para nao seguir com valores previsiveis.\n", stderr);
        _exit(1);
    }
    return x;
}

int aleatorio_int(int n) {
    if (n <= 1) return 0;
    uint32_t limite = UINT32_MAX - (UINT32_MAX % (uint32_t)n); /* evita vies do modulo */
    uint32_t x;
    do { x = sortear(); } while (x >= limite);
    return (int)(x % (uint32_t)n);
}

double aleatorio_real(void) { return (double)sortear() / 4294967296.0; }
