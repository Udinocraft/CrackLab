/*
 * Utf8.c - ver Utf8.h.
 */
#include "Utf8.h"

int utf8_ler(const char *s, uint32_t *c) {
    /* menor valor que precisa de n bytes: abaixo dele a forma e longa demais */
    static const uint32_t MINIMO[UTF8_MAX + 1] = {0, 0, 0x80, 0x800, 0x10000};
    const unsigned char *b = (const unsigned char *)s;
    if (b[0] < 0x80) { *c = b[0]; return b[0] != 0; }

    int n = b[0] >= 0xF0 ? 4 : b[0] >= 0xE0 ? 3 : 2;
    int valido = b[0] >= 0xC0 && b[0] < 0xF8;
    uint32_t v = b[0] & (0x7Fu >> n);
    for (int i = 1; valido && i < n; i++) {
        valido = (b[i] & 0xC0) == 0x80;   /* o '\0' final tambem para aqui */
        v = (v << 6) | (b[i] & 0x3Fu);
    }
    if (!valido || v < MINIMO[n] || v > 0x10FFFF || (v >= 0xD800 && v <= 0xDFFF)) {
        *c = UTF8_TROCA;
        return 1;
    }
    *c = v;
    return n;
}

int utf8_escrever(uint32_t c, char saida[UTF8_MAX]) {
    if (c < 0x80) { saida[0] = (char)c; return 1; }
    int n = c < 0x800 ? 2 : c < 0x10000 ? 3 : 4;
    for (int i = n - 1; i > 0; i--) { saida[i] = (char)(0x80 | (c & 0x3F)); c >>= 6; }
    saida[0] = (char)((0xF00u >> n) | c);   /* 110xxxxx, 1110xxxx ou 11110xxx */
    return n;
}
