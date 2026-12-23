/*
 * Placar.c - ver Placar.h.
 *
 * Formato do arquivo (campos separados por '|'):
 *   v3|quando|modo|ataque|dif|venceu|ataqueVenceu|pontos|usuario
 *
 * Ao chegar a 1 MiB (umas 20 mil partidas) o arquivo vira
 * cracklab_historico.1.txt, no lugar do anterior, e outro comeca vazio:
 * os dois juntos ficam sempre em torno de 2 MiB, no maximo.
 */

#include "Placar.h"
#include "Config.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <sys/stat.h>

#define ARQUIVO_HISTORICO "cracklab_historico.txt"
#define ARQUIVO_ANTERIOR "cracklab_historico.1.txt"
#define MAX_HISTORICO (1024 * 1024)

static pthread_mutex_t g_trava = PTHREAD_MUTEX_INITIALIZER;

void placar_registrar(const Partida *p) {
    Partida copia = *p;
    copia.usuario[sizeof(copia.usuario) - 1] = '\0';
    for (char *c = copia.usuario; *c; c++)
        if (*c == '|' || *c == '\n' || *c == '\r') *c = '_';
    if (!copia.usuario[0]) strcpy(copia.usuario, "-");

    pthread_mutex_lock(&g_trava);
    struct stat st;
    if (stat(ARQUIVO_HISTORICO, &st) == 0 && st.st_size >= MAX_HISTORICO)
        rename(ARQUIVO_HISTORICO, ARQUIVO_ANTERIOR);   /* se falhar, segue no mesmo arquivo: nao perde partidas */
    FILE *f = fopen(ARQUIVO_HISTORICO, "a");
    if (f) { /* sem permissao de escrita: o registro e so ignorado */
        fprintf(f, "v3|%lld|%d|%d|%d|%d|%d|%.4f|%s\n", copia.quando, copia.modo, copia.ataque,
                copia.dificuldade, copia.usuarioVenceu, copia.ataqueVenceu, copia.pontos, copia.usuario);
        fclose(f);
    }
    pthread_mutex_unlock(&g_trava);
}
