#ifndef HTTP_H
#define HTTP_H

#include <stddef.h>

/*
 * Http.h
 * ---------------------------------------------------------
 * Servidor HTTP/1.1 minimo (sockets POSIX + pthreads) que liga
 * o back-end em C a interface web:
 *   - "/api/..."  -> repassado ao tratador da API (JSON);
 *   - resto       -> arquivos estaticos da pasta web/.
 * So escuta em 127.0.0.1 por padrao (jogo local).
 * ---------------------------------------------------------
 */

#define HTTP_MAX_CORPO (64 * 1024)

typedef struct {
    char metodo[8];
    char caminho[256];   /* sem a query string */
    char consulta[512];  /* depois do '?', sem decodificar */
    const char *corpo;   /* terminado em '\0' (pode ser "") */
    size_t tamCorpo;
} Requisicao;

typedef struct {
    int status;
    const char *tipo;    /* Content-Type */
    char *corpo;         /* alocado com malloc; o servidor libera */
    size_t tam;
} Resposta;

typedef void (*TratadorApi)(const Requisicao *req, Resposta *resp);

/* Le um parametro da query string ("id=abc&x=1"). 1 se achou. */
int http_parametro(const char *consulta, const char *nome, char *saida, size_t tam);

/* Bloqueia servindo para sempre. Retorna != 0 em erro de socket. */
int http_servir(const char *host, int porta, const char *pastaWeb, TratadorApi api);

#endif /* HTTP_H */
