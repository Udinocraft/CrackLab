/*
 * Placar.c - ver Placar.h.
 *
 * Formato do arquivo (campos separados por '|'):
 *   v3|quando|modo|ataque|dif|venceu|ataqueVenceu|pontos|usuario
 */

#include "Placar.h"
#include "Config.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

#define ARQUIVO_HISTORICO "cracklab_historico.txt"

static pthread_mutex_t g_trava = PTHREAD_MUTEX_INITIALIZER;

void placar_registrar(const Partida *p) {
    Partida copia = *p;
    copia.usuario[sizeof(copia.usuario) - 1] = '\0';
    for (char *c = copia.usuario; *c; c++)
        if (*c == '|' || *c == '\n' || *c == '\r') *c = '_';
    if (!copia.usuario[0]) strcpy(copia.usuario, "-");

    pthread_mutex_lock(&g_trava);
    FILE *f = fopen(ARQUIVO_HISTORICO, "a");
    if (f) { /* sem permissao de escrita: o registro e so ignorado */
        fprintf(f, "v3|%lld|%d|%d|%d|%d|%d|%.4f|%s\n", copia.quando, copia.modo, copia.ataque,
                copia.dificuldade, copia.usuarioVenceu, copia.ataqueVenceu, copia.pontos, copia.usuario);
        fclose(f);
    }
    pthread_mutex_unlock(&g_trava);
}
