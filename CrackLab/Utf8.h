#ifndef UTF8_H
#define UTF8_H

#include <stdint.h>

/*
 * Utf8.h
 * ---------------------------------------------------------
 * Le e escreve caracteres Unicode em UTF-8. Usado na leitura do
 * JSON (nomes e senhas que chegam do navegador) e na analise de
 * forca de senha, que conta caracteres e nao bytes.
 * ---------------------------------------------------------
 */

#define UTF8_MAX 4            /* bytes que um caractere ocupa, no maximo */
#define UTF8_TROCA 0xFFFDu    /* entra no lugar do que nao e valido */

/* Le o primeiro caractere de 's' (string terminada em '\0') e devolve
   quantos bytes ele ocupa: 1 a 4, ou 0 no fim da string. Um byte que
   nao forma UTF-8 valido vale UTF8_TROCA e ocupa 1. */
int utf8_ler(const char *s, uint32_t *c);

/* Escreve 'c' em 'saida' (sem '\0') e devolve quantos bytes usou. */
int utf8_escrever(uint32_t c, char saida[UTF8_MAX]);

#endif /* UTF8_H */
