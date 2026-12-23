/*
 * Json.c - ver Json.h.
 */
#include "Json.h"
#include "Utf8.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* ------------------------------ escrita ------------------------------ */

static void garantir(Json *j, size_t extra) {
    if (j->erro) return;
    if (j->tam + extra + 1 <= j->cap) return;
    size_t nova = j->cap ? j->cap * 2 : 1024;
    while (nova < j->tam + extra + 1) nova *= 2;
    char *p = realloc(j->dados, nova);
    if (!p) { j->erro = 1; return; }
    j->dados = p;
    j->cap = nova;
}

static void anexar(Json *j, const char *s, size_t n) {
    garantir(j, n);
    if (j->erro) return;
    memcpy(j->dados + j->tam, s, n);
    j->tam += n;
    j->dados[j->tam] = '\0';
}

static void anexar_c(Json *j, const char *s) { anexar(j, s, strlen(s)); }

static void anexar_string_escapada(Json *j, const char *s) {
    anexar(j, "\"", 1);
    for (const unsigned char *p = (const unsigned char *)(s ? s : ""); *p; p++) {
        char tmp[8];
        switch (*p) {
            case '"':  anexar(j, "\\\"", 2); break;
            case '\\': anexar(j, "\\\\", 2); break;
            case '\n': anexar(j, "\\n", 2); break;
            case '\r': anexar(j, "\\r", 2); break;
            case '\t': anexar(j, "\\t", 2); break;
            case '<':  anexar(j, "\\u003c", 6); break;  /* seguro p/ embutir em HTML */
            case '>':  anexar(j, "\\u003e", 6); break;
            default:
                if (*p < 0x20) { snprintf(tmp, sizeof(tmp), "\\u%04x", *p); anexar_c(j, tmp); }
                else anexar(j, (const char *)p, 1);
        }
    }
    anexar(j, "\"", 1);
}

static void prefixo(Json *j, const char *chave) {
    if (j->nivel > 0 && j->precisaVirgula[j->nivel]) anexar(j, ",", 1);
    if (j->nivel > 0) j->precisaVirgula[j->nivel] = 1;
    if (chave) { anexar_string_escapada(j, chave); anexar(j, ":", 1); }
}

void json_iniciar(Json *j) { memset(j, 0, sizeof(*j)); garantir(j, 256); if (j->dados) j->dados[0] = '\0'; }
void json_liberar(Json *j) { free(j->dados); memset(j, 0, sizeof(*j)); }

static void abre(Json *j, const char *chave, const char *c) {
    prefixo(j, chave);
    anexar_c(j, c);
    if (j->nivel < JSON_MAX_NIVEL - 1) j->nivel++;
    j->precisaVirgula[j->nivel] = 0;
}
static void fecha(Json *j, const char *c) { if (j->nivel > 0) j->nivel--; anexar_c(j, c); }

void json_abre_obj(Json *j, const char *chave) { abre(j, chave, "{"); }
void json_fecha_obj(Json *j) { fecha(j, "}"); }
void json_abre_arr(Json *j, const char *chave) { abre(j, chave, "["); }
void json_fecha_arr(Json *j) { fecha(j, "]"); }

void json_str(Json *j, const char *chave, const char *valor) { prefixo(j, chave); anexar_string_escapada(j, valor); }
void json_int(Json *j, const char *chave, long long valor) {
    char b[32]; snprintf(b, sizeof(b), "%lld", valor); prefixo(j, chave); anexar_c(j, b);
}
void json_num(Json *j, const char *chave, double valor) {
    char b[48];
    if (!isfinite(valor)) valor = valor > 0 ? 1e300 : 0.0;
    snprintf(b, sizeof(b), "%.6g", valor);
    prefixo(j, chave); anexar_c(j, b);
}
void json_bool(Json *j, const char *chave, int valor) { prefixo(j, chave); anexar_c(j, valor ? "true" : "false"); }
void json_null(Json *j, const char *chave) { prefixo(j, chave); anexar_c(j, "null"); }

/* ------------------------------ leitura ------------------------------ */

static const char *pular_espacos(const char *p) {
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
    return p;
}

/* Valor dos 4 digitos hexadecimais de um \uXXXX, ou -1. */
static long ler_hex4(const char *p) {
    long v = 0;
    for (int i = 0; i < 4; i++) {
        char h = p[i];
        int d = h >= '0' && h <= '9' ? h - '0'
              : h >= 'a' && h <= 'f' ? h - 'a' + 10
              : h >= 'A' && h <= 'F' ? h - 'A' + 10 : -1;
        if (d < 0) return -1;
        v = v * 16 + d;
    }
    return v;
}

/* Le uma string JSON a partir de p (que aponta para '"'). Copia para
   'saida' (se nao for NULL) decodificando escapes. O que nao couber em
   'tam' fica de fora sem cortar um caractere ao meio, e o que nao for
   Unicode valido vira U+FFFD: o texto copiado e sempre UTF-8 valido.
   Devolve o ponteiro apos a aspa final ou NULL em erro. */
static const char *ler_string(const char *p, char *saida, size_t tam) {
    if (*p != '"') return NULL;
    p++;
    size_t n = 0;
    int cabe = saida != NULL;
    while (*p && *p != '"') {
        uint32_t c;
        if (*p != '\\') {
            p += utf8_ler(p, &c);
        } else {
            p++;
            switch (*p) {
                case 'n': c = '\n'; break;
                case 'r': c = '\r'; break;
                case 't': c = '\t'; break;
                case 'b': c = '\b'; break;
                case 'f': c = '\f'; break;
                case 'u': {
                    long cp = ler_hex4(p + 1);
                    if (cp < 0) return NULL;
                    p += 4;
                    /* fora do BMP (emojis) o JSON manda um par substituto: \uD83D\uDE00 */
                    if (cp >= 0xD800 && cp <= 0xDBFF && p[1] == '\\' && p[2] == 'u') {
                        long baixo = ler_hex4(p + 3);
                        if (baixo >= 0xDC00 && baixo <= 0xDFFF) {
                            cp = 0x10000 + ((cp - 0xD800) << 10) + (baixo - 0xDC00);
                            p += 6;
                        }
                    }
                    /* metade solta de um par nao e caractere; \u0000 encerraria a string em C */
                    c = (cp == 0 || (cp >= 0xD800 && cp <= 0xDFFF)) ? UTF8_TROCA : (uint32_t)cp;
                    break;
                }
                case '\0': return NULL;
                default: p += utf8_ler(p, &c) - 1;   /* \" \\ \/ */
            }
            p++;
        }
        char b[UTF8_MAX];
        size_t nb = (size_t)utf8_escrever(c, b);
        cabe = cabe && n + nb < tam;   /* depois do primeiro que nao coube, nada mais entra */
        if (cabe) { memcpy(saida + n, b, nb); n += nb; }
    }
    if (*p != '"') return NULL;
    if (saida && tam) saida[n] = '\0';
    return p + 1;
}

static const char *pular_valor(const char *p) {
    p = pular_espacos(p);
    if (*p == '"') return ler_string(p, NULL, 0);
    if (*p == '{' || *p == '[') {
        char abre = *p, fecha = (*p == '{') ? '}' : ']';
        int prof = 0;
        while (*p) {
            if (*p == '"') { p = ler_string(p, NULL, 0); if (!p) return NULL; continue; }
            if (*p == abre) prof++;
            else if (*p == fecha) { prof--; if (prof == 0) return p + 1; }
            p++;
        }
        return NULL;
    }
    while (*p && *p != ',' && *p != '}' && *p != ']') p++;
    return p;
}

/* Acha o valor de 'chave' no objeto de nivel superior. */
static const char *achar(const char *json, const char *chave) {
    if (!json) return NULL;
    const char *p = pular_espacos(json);
    if (*p != '{') return NULL;
    p++;
    char nome[64];
    while (1) {
        p = pular_espacos(p);
        if (*p == '}') return NULL;
        p = ler_string(p, nome, sizeof(nome));
        if (!p) return NULL;
        p = pular_espacos(p);
        if (*p != ':') return NULL;
        p = pular_espacos(p + 1);
        if (strcmp(nome, chave) == 0) return p;
        p = pular_valor(p);
        if (!p) return NULL;
        p = pular_espacos(p);
        if (*p == ',') { p++; continue; }
        return NULL;
    }
}

int json_ler_str(const char *json, const char *chave, char *saida, size_t tam) {
    const char *p = achar(json, chave);
    if (!p || *p != '"') return 0;
    return ler_string(p, saida, tam) != NULL;
}

int json_ler_num(const char *json, const char *chave, double *saida) {
    const char *p = achar(json, chave);
    if (!p) return 0;
    char *fim;
    double v = strtod(p, &fim);
    if (fim == p || !isfinite(v)) return 0;
    *saida = v;
    return 1;
}

int json_ler_int(const char *json, const char *chave, long long *saida) {
    double v;
    if (!json_ler_num(json, chave, &v)) return 0;
    if (v > 9e15 || v < -9e15) return 0;
    *saida = (long long)v;
    return 1;
}

int json_ler_bool(const char *json, const char *chave, int *saida) {
    const char *p = achar(json, chave);
    if (!p) return 0;
    if (strncmp(p, "true", 4) == 0) { *saida = 1; return 1; }
    if (strncmp(p, "false", 5) == 0) { *saida = 0; return 1; }
    return 0;
}

int json_ler_arr_int(const char *json, const char *chave, int *saida, int max) {
    const char *p = achar(json, chave);
    if (!p || *p != '[') return -1;
    p++;
    int n = 0;
    while (1) {
        p = pular_espacos(p);
        if (*p == ']') return n;
        char *fim;
        double v = strtod(p, &fim);
        if (fim == p) return n;
        if (n < max && v > -1e9 && v < 1e9) saida[n++] = (int)v;
        p = pular_espacos(fim);
        if (*p == ',') { p++; continue; }
        return n;
    }
}
