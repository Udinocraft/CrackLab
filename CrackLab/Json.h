#ifndef JSON_H
#define JSON_H

#include <stddef.h>

/*
 * Json.h
 * ---------------------------------------------------------
 * JSON minimo para a API do CrackLab, sem dependencias.
 *  - Escrita: monta objetos/arrays num buffer que cresce sozinho.
 *  - Leitura: le campos do objeto de nivel superior do corpo da
 *    requisicao (string, numero, bool, array de inteiros).
 * ---------------------------------------------------------
 */

#define JSON_MAX_NIVEL 32

typedef struct {
    char *dados;
    size_t tam, cap;
    int nivel;
    int precisaVirgula[JSON_MAX_NIVEL];
    int erro;
} Json;

void json_iniciar(Json *j);
void json_liberar(Json *j);

/* 'chave' = NULL quando o valor esta dentro de um array (ou na raiz). */
void json_abre_obj(Json *j, const char *chave);
void json_fecha_obj(Json *j);
void json_abre_arr(Json *j, const char *chave);
void json_fecha_arr(Json *j);
void json_str(Json *j, const char *chave, const char *valor);
void json_int(Json *j, const char *chave, long long valor);
void json_num(Json *j, const char *chave, double valor);
void json_bool(Json *j, const char *chave, int valor);
void json_null(Json *j, const char *chave);

/* Leitura. Retornam 1 se a chave existe com o tipo certo, 0 se nao.
   Strings chegam sempre em UTF-8 valido: o que passa de 'tam' e cortado
   entre dois caracteres. */
int json_ler_str(const char *json, const char *chave, char *saida, size_t tam);
int json_ler_int(const char *json, const char *chave, long long *saida);
int json_ler_num(const char *json, const char *chave, double *saida);
int json_ler_bool(const char *json, const char *chave, int *saida);
/* Array de inteiros: devolve quantos leu (0..max) ou -1 se ausente. */
int json_ler_arr_int(const char *json, const char *chave, int *saida, int max);

#endif /* JSON_H */
