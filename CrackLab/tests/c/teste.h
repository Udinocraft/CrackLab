/* Ajudante minimo dos testes em C: CONFERE anota a falha e segue. */
#ifndef TESTE_H
#define TESTE_H

#include <stdio.h>

static int g_falhas;

#define CONFERE(cond) do { \
    if (!(cond)) { g_falhas++; printf("%s:%d: falhou: %s\n", __FILE__, __LINE__, #cond); } \
} while (0)

#endif /* TESTE_H */
