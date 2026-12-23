/* Leitura de strings JSON: escapes, caracteres fora do BMP, bytes
   invalidos e corte em limite de caractere (Json.c). */
#include "Json.h"
#include "teste.h"

#include <string.h>

static char g_saida[64];

/* Le o campo "a" com um buffer de 'tam' bytes. */
static const char *ler(const char *json, size_t tam) {
    memset(g_saida, '#', sizeof(g_saida));
    return json_ler_str(json, "a", g_saida, tam) ? g_saida : "(erro)";
}
#define LE(json, esperado) CONFERE(strcmp(ler(json, sizeof(g_saida)), esperado) == 0)

int main(void) {
    /* continua valendo: texto comum e os escapes do JSON */
    LE("{\"a\":\"abc\"}", "abc");
    LE("{\"a\":\"\"}", "");
    LE("{\"a\":\"\\\"\\\\\\/\\b\\f\\n\\r\\t\"}", "\"\\/\b\f\n\r\t");
    LE("{\"a\":\"\\u0041\\u00e7\\u20AC\"}", "A\xC3\xA7\xE2\x82\xAC");
    LE("{\"x\":[1,{\"a\":\"nao\"}],\"a\":\"sim\"}", "sim");

    /* par substituto = um caractere so */
    LE("{\"a\":\"\\ud83d\\ude00\"}", "\xF0\x9F\x98\x80");
    LE("{\"a\":\"<\\uD83D\\uDE00>\"}", "<\xF0\x9F\x98\x80>");
    LE("{\"a\":\"\\ud800\\udc00\\udbff\\udfff\"}", "\xF0\x90\x80\x80\xF4\x8F\xBF\xBF");

    /* metade solta vira U+FFFD; o que vem depois dela continua */
    LE("{\"a\":\"\\ud83d\"}", "\xEF\xBF\xBD");
    LE("{\"a\":\"\\ud83dx\"}", "\xEF\xBF\xBDx");
    LE("{\"a\":\"\\ude00\\ud83d\"}", "\xEF\xBF\xBD\xEF\xBF\xBD");
    LE("{\"a\":\"\\ud83d\\u0041\"}", "\xEF\xBF\xBD" "A");
    LE("{\"a\":\"\\ud83d\\ud83d\\ude00\"}", "\xEF\xBF\xBD\xF0\x9F\x98\x80");

    /* \u0000 nao pode encerrar a string em C no meio */
    LE("{\"a\":\"ab\\u0000cd\"}", "ab\xEF\xBF\xBD" "cd");

    /* bytes que nao sao UTF-8 valido: soltos, longos demais, substitutos, acima de U+10FFFF */
    LE("{\"a\":\"\xFFz\"}", "\xEF\xBF\xBDz");
    LE("{\"a\":\"\xC3\"}", "\xEF\xBF\xBD");
    LE("{\"a\":\"\xC0\xAF\"}", "\xEF\xBF\xBD\xEF\xBF\xBD");
    LE("{\"a\":\"\xED\xA0\xBD\"}", "\xEF\xBF\xBD\xEF\xBF\xBD\xEF\xBF\xBD");
    LE("{\"a\":\"\xF4\x90\x80\x80\"}", "\xEF\xBF\xBD\xEF\xBF\xBD\xEF\xBF\xBD\xEF\xBF\xBD");
    LE("{\"a\":\"\xC3\xA7\xE2\x82\xAC\xF0\x9F\x98\x80\"}", "\xC3\xA7\xE2\x82\xAC\xF0\x9F\x98\x80");

    /* escape errado ou string sem fim: recusa */
    LE("{\"a\":\"\\u12G4\"}", "(erro)");
    LE("{\"a\":\"\\ud83d\\u12\"}", "(erro)");
    LE("{\"a\":\"abc", "(erro)");
    LE("{\"a\":\"abc\\", "(erro)");

    /* corte: so entra caractere inteiro, e nada depois do primeiro que nao coube */
    CONFERE(strcmp(ler("{\"a\":\"abcdef\"}", 4), "abc") == 0);
    CONFERE(strcmp(ler("{\"a\":\"ab\xC3\xA7z\"}", 4), "ab") == 0);
    CONFERE(strcmp(ler("{\"a\":\"ab\xC3\xA7z\"}", 5), "ab\xC3\xA7") == 0);
    CONFERE(strcmp(ler("{\"a\":\"a\xF0\x9F\x98\x80z\"}", 5), "a") == 0);
    CONFERE(strcmp(ler("{\"a\":\"a\xF0\x9F\x98\x80z\"}", 6), "a\xF0\x9F\x98\x80") == 0);
    CONFERE(strcmp(ler("{\"a\":\"a\\ud83d\\ude00z\"}", 5), "a") == 0);
    CONFERE(strcmp(ler("{\"a\":\"abc\"}", 1), "") == 0);
    /* o buffer nunca e ultrapassado */
    ler("{\"a\":\"\xE3\x81\x95\xE3\x81\x8F\xE3\x82\x89\"}", 8);
    CONFERE(strcmp(g_saida, "\xE3\x81\x95\xE3\x81\x8F") == 0 && g_saida[8] == '#');

    /* o texto cortado nao atrapalha o campo seguinte */
    long long n = 0;
    CONFERE(json_ler_int("{\"a\":\"\\ud83d\\ude00 texto comprido\",\"b\":7}", "b", &n) && n == 7);
    return g_falhas != 0;
}
