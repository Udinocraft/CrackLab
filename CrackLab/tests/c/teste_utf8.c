/* Ida e volta de todos os caracteres Unicode e recusa do que nao e UTF-8 (Utf8.c). */
#include "Utf8.h"
#include "teste.h"

#include <string.h>

/* Le 's' e confere o caractere e quantos bytes ele ocupou. */
static int le(const char *s, uint32_t esperado, int bytes) {
    uint32_t c = 0;
    return utf8_ler(s, &c) == bytes && c == esperado;
}

int main(void) {
    int erros = 0;
    for (uint32_t c = 1; c <= 0x10FFFF; c++) {
        if (c >= 0xD800 && c <= 0xDFFF) continue;   /* substitutos nao sao caracteres */
        char b[UTF8_MAX + 1] = {0};
        int n = utf8_escrever(c, b);
        int certo = c < 0x80 ? 1 : c < 0x800 ? 2 : c < 0x10000 ? 3 : 4;
        if (n != certo || !le(b, c, n)) erros++;
    }
    CONFERE(erros == 0);

    CONFERE(le("", 0, 0));                              /* fim da string */
    CONFERE(le("a\xCC\x81", 'a', 1));                   /* acento combinante e outro caractere */
    CONFERE(le("\x80", UTF8_TROCA, 1));                 /* continuacao solta */
    CONFERE(le("\xE2\x82", UTF8_TROCA, 1));             /* cortado no fim da string */
    CONFERE(le("\xE2\x82z", UTF8_TROCA, 1));            /* cortado no meio */
    CONFERE(le("\xC1\x81", UTF8_TROCA, 1));             /* 'A' em 2 bytes */
    CONFERE(le("\xE0\x80\xAF", UTF8_TROCA, 1));         /* '/' em 3 bytes */
    CONFERE(le("\xF0\x82\x82\xAC", UTF8_TROCA, 1));     /* euro em 4 bytes */
    CONFERE(le("\xED\xB8\x80", UTF8_TROCA, 1));         /* substituto */
    CONFERE(le("\xF4\x90\x80\x80", UTF8_TROCA, 1));     /* acima de U+10FFFF */
    CONFERE(le("\xF8\x88\x80\x80\x80", UTF8_TROCA, 1)); /* 5 bytes */
    CONFERE(le("\xFF", UTF8_TROCA, 1));
    return g_falhas != 0;
}
