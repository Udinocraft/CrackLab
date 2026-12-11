/*
 * Aleatorio.c - ver Aleatorio.h
 */
#include "Aleatorio.h"

#include <stdio.h>
#include <stdint.h>
#include <time.h>
#include <stdlib.h>

int aleatorio_bytes(void *buf, size_t n) {
    FILE *f = fopen("/dev/urandom", "rb");
    if (f) {
        size_t lidos = fread(buf, 1, n, f);
        fclose(f);
        if (lidos == n) return 0;
    }
    /* Fallback (nao deveria acontecer em Linux/macOS): rand() nao e
       seguro, mas mantem o jogo funcionando. */
    static int semeado = 0;
    if (!semeado) { srand((unsigned)time(NULL)); semeado = 1; }
    unsigned char *p = (unsigned char *)buf;
    for (size_t i = 0; i < n; i++) p[i] = (unsigned char)(rand() & 0xFF);
    return -1;
}

int aleatorio_int(int n) {
    if (n <= 1) return 0;
    uint32_t limite = UINT32_MAX - (UINT32_MAX % (uint32_t)n); /* evita vies do modulo */
    uint32_t x;
    do { aleatorio_bytes(&x, sizeof(x)); } while (x >= limite);
    return (int)(x % (uint32_t)n);
}

double aleatorio_real(void) {
    uint32_t x;
    aleatorio_bytes(&x, sizeof(x));
    return (double)x / 4294967296.0;
}
