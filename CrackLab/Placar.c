/*
 * Placar.c - ver Placar.h.
 *
 * Formato do arquivo (campos separados por '|'):
 *   antigo (v2.x): quando|modo|dif|venceu|quebrada|tentativas|segundos|usuario
 *   novo   (v3):   v3|quando|modo|ataque|dif|venceu|ataqueVenceu|pontos|usuario
 * As linhas antigas continuam sendo lidas (viram partidas de forca bruta).
 */

#include "Placar.h"
#include "Config.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

#define ARQUIVO_HISTORICO "cracklab_historico.txt"
#define MAX_PARTIDAS 1000

static Partida g_partidas[MAX_PARTIDAS];
static int g_total = 0;
static pthread_mutex_t g_trava = PTHREAD_MUTEX_INITIALIZER;

static void adicionar_memoria(const Partida *p) {
    if (g_total == MAX_PARTIDAS) {
        memmove(&g_partidas[0], &g_partidas[1], sizeof(Partida) * (MAX_PARTIDAS - 1));
        g_total--;
    }
    g_partidas[g_total++] = *p;
}

/* Divide 'linha' em ate 'max' campos por '|'. O ultimo campo fica
   com o resto da linha (o usuario nunca contem '|'). */
static int dividir(char *linha, char **campos, int max) {
    int n = 0;
    char *p = linha;
    while (n < max) {
        campos[n++] = p;
        char *sep = strchr(p, '|');
        if (!sep || n == max) break;
        *sep = '\0';
        p = sep + 1;
    }
    return n;
}

void placar_carregar(void) {
    FILE *f = fopen(ARQUIVO_HISTORICO, "r");
    if (!f) return;

    char linha[256];
    pthread_mutex_lock(&g_trava);
    while (fgets(linha, sizeof(linha), f)) {
        linha[strcspn(linha, "\r\n")] = '\0';
        char *c[9] = {0};
        Partida p;
        memset(&p, 0, sizeof(p));

        if (strncmp(linha, "v3|", 3) == 0) {
            if (dividir(linha + 3, c, 8) < 8) continue;
            p.quando = atoll(c[0]);
            p.modo = atoi(c[1]);
            p.ataque = atoi(c[2]);
            p.dificuldade = atoi(c[3]);
            p.usuarioVenceu = atoi(c[4]) != 0;
            p.ataqueVenceu = atoi(c[5]) != 0;
            p.pontos = atof(c[6]);
            strncpy(p.usuario, c[7], sizeof(p.usuario) - 1);
        } else {
            if (dividir(linha, c, 8) < 7) continue;
            p.quando = atoll(c[0]);
            p.modo = atoi(c[1]);
            p.ataque = ATQ_FORCA_BRUTA;
            p.dificuldade = atoi(c[2]);
            p.usuarioVenceu = atoi(c[3]) != 0;
            p.ataqueVenceu = atoi(c[4]) != 0;
            strncpy(p.usuario, c[7] ? c[7] : "-", sizeof(p.usuario) - 1);
        }
        if (p.modo < MODO_VITIMA || p.modo > MODO_INVASOR) continue;
        if (p.ataque < 0 || p.ataque >= ATQ_TOTAL) continue;
        if (p.dificuldade < 0 || p.dificuldade >= DIF_TOTAL) continue;
        adicionar_memoria(&p);
    }
    pthread_mutex_unlock(&g_trava);
    fclose(f);
}

void placar_registrar(const Partida *p) {
    Partida copia = *p;
    copia.usuario[sizeof(copia.usuario) - 1] = '\0';
    for (char *c = copia.usuario; *c; c++)
        if (*c == '|' || *c == '\n' || *c == '\r') *c = '_';
    if (!copia.usuario[0]) strcpy(copia.usuario, "-");

    pthread_mutex_lock(&g_trava);
    adicionar_memoria(&copia);
    FILE *f = fopen(ARQUIVO_HISTORICO, "a");
    if (f) { /* sem permissao de escrita: o jogo segue so em memoria */
        fprintf(f, "v3|%lld|%d|%d|%d|%d|%d|%.4f|%s\n", copia.quando, copia.modo, copia.ataque,
                copia.dificuldade, copia.usuarioVenceu, copia.ataqueVenceu, copia.pontos, copia.usuario);
        fclose(f);
    }
    pthread_mutex_unlock(&g_trava);
}

ResumoPlacar placar_resumo(void) {
    ResumoPlacar r;
    memset(&r, 0, sizeof(r));
    pthread_mutex_lock(&g_trava);
    r.total = g_total;
    int corrente = 0;
    for (int i = 0; i < g_total; i++) {
        if (g_partidas[i].ataqueVenceu) r.pontosInvasor++; else r.pontosVitima++;
        if (g_partidas[i].usuarioVenceu) {
            r.vitorias++;
            if (++corrente > r.melhorSequencia) r.melhorSequencia = corrente;
        } else {
            r.derrotas++;
            corrente = 0;
        }
    }
    if (g_total > 0) {
        int ultima = g_partidas[g_total - 1].usuarioVenceu;
        int n = 0;
        for (int i = g_total - 1; i >= 0 && g_partidas[i].usuarioVenceu == ultima; i--) n++;
        r.sequenciaAtual = ultima ? n : -n;
    }
    pthread_mutex_unlock(&g_trava);
    return r;
}

int placar_ultimas(Partida *saida, int max) {
    pthread_mutex_lock(&g_trava);
    int n = 0;
    for (int i = g_total - 1; i >= 0 && n < max; i--) saida[n++] = g_partidas[i];
    pthread_mutex_unlock(&g_trava);
    return n;
}
