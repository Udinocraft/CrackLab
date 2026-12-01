/*
 * Placar.c
 * ---------------------------------------------------------
 * Placar e historico de partidas do CrackLab.
 * Cada partida tem um lado vencedor:
 *   - senha resistiu  -> ponto da VITIMA
 *   - senha quebrada  -> ponto do CRACKER
 * Alem disso, conta as vitorias/derrotas do proprio jogador,
 * qualquer que seja o modo escolhido.
 * O historico e salvo em "cracklab_historico.txt" (uma linha
 * por partida) e recarregado quando o jogo abre.
 *
 * Apresentacao melhorada: barra colorida VITIMA x CRACKER,
 * taxa de vitoria do jogador e sequencia atual/melhor
 * sequencia de vitorias.
 * ---------------------------------------------------------
 */

#include "Placar.h"
#include "Idioma.h"
#include "Config.h"
#include "Cores.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

#define ARQUIVO_HISTORICO "cracklab_historico.txt"
#define MAX_PARTIDAS 1000
#define MOSTRAR_ULTIMAS 15
#define LARGURA_BARRA 30

static Partida g_partidas[MAX_PARTIDAS];
static int g_total = 0;

void placar_carregar(void) {
    FILE *f = fopen(ARQUIVO_HISTORICO, "r");
    if (!f) return;

    char linha[256];
    while (g_total < MAX_PARTIDAS && fgets(linha, sizeof(linha), f)) {
        Partida p;
        memset(&p, 0, sizeof(p));
        long long quando = 0;
        char usuario[64] = {0};

        int lidos = sscanf(linha, "%lld|%d|%d|%d|%d|%lu|%lf|%63[^\n]",
                           &quando, &p.modo, &p.dificuldade, &p.usuarioVenceu,
                           &p.quebrada, &p.tentativas, &p.segundos, usuario);
        if (lidos < 7) continue;
        if (p.modo < 0 || p.modo > MODO_CRACKER) continue;
        if (p.dificuldade < 0 || p.dificuldade >= DIF_TOTAL) continue;

        p.quando = quando;
        strncpy(p.usuario, usuario, sizeof(p.usuario) - 1);
        g_partidas[g_total++] = p;
    }
    fclose(f);
}

void placar_registrar(const Partida *p) {
    if (g_total == MAX_PARTIDAS) { /* descarta a mais antiga da memoria */
        memmove(&g_partidas[0], &g_partidas[1], sizeof(Partida) * (MAX_PARTIDAS - 1));
        g_total--;
    }
    g_partidas[g_total++] = *p;

    FILE *f = fopen(ARQUIVO_HISTORICO, "a");
    if (!f) return; /* sem permissao de escrita: o jogo segue so em memoria */

    char usuario[64];
    strncpy(usuario, p->usuario, sizeof(usuario) - 1);
    usuario[sizeof(usuario) - 1] = '\0';
    for (char *c = usuario; *c; c++)
        if (*c == '|' || *c == '\n' || *c == '\r') *c = '_';

    fprintf(f, "%lld|%d|%d|%d|%d|%lu|%.4f|%s\n", p->quando, p->modo, p->dificuldade,
            p->usuarioVenceu, p->quebrada, p->tentativas, p->segundos, usuario);
    fclose(f);
}

/* Desenha "[#####VITIMA....CRACKER#####]" proporcional ao placar,
   metade verde (vitima) e metade vermelha (cracker). */
static void desenhar_barra_placar(int pontosVitima, int pontosCracker) {
    int total = pontosVitima + pontosCracker;
    int ladoVitima = (total > 0) ? (int)((double)pontosVitima / total * LARGURA_BARRA + 0.5) : LARGURA_BARRA / 2;
    if (ladoVitima > LARGURA_BARRA) ladoVitima = LARGURA_BARRA;

    printf("  [");
    printf("%s", COR_VITIMA);
    for (int i = 0; i < ladoVitima; i++) putchar('#');
    printf("%s", COR_CRACKER);
    for (int i = ladoVitima; i < LARGURA_BARRA; i++) putchar('#');
    printf("%s]\n", COR_RESET);
}

/* Calcula a sequencia atual (positiva = vitorias, negativa = derrotas)
   e a melhor sequencia de vitorias ja registrada. */
static void calcular_sequencias(int *sequenciaAtual, int *melhorSequencia) {
    *sequenciaAtual = 0;
    *melhorSequencia = 0;

    if (g_total == 0) return;

    /* sequencia atual: olha do fim para o comeco enquanto o resultado
       (vitoria ou derrota) se mantiver igual ao da ultima partida. */
    int ultimaFoiVitoria = g_partidas[g_total - 1].usuarioVenceu;
    int i = g_total - 1;
    int contagem = 0;
    while (i >= 0 && g_partidas[i].usuarioVenceu == ultimaFoiVitoria) { contagem++; i--; }
    *sequenciaAtual = ultimaFoiVitoria ? contagem : -contagem;

    /* melhor sequencia de vitorias: maior trecho consecutivo com usuarioVenceu == 1 */
    int corrente = 0, melhor = 0;
    for (int k = 0; k < g_total; k++) {
        if (g_partidas[k].usuarioVenceu) {
            corrente++;
            if (corrente > melhor) melhor = corrente;
        } else {
            corrente = 0;
        }
    }
    *melhorSequencia = melhor;
}

void placar_mostrar_resumo(void) {
    int pontosVitima = 0, pontosCracker = 0, vitorias = 0, derrotas = 0;

    for (int i = 0; i < g_total; i++) {
        if (g_partidas[i].quebrada) pontosCracker++; else pontosVitima++;
        if (g_partidas[i].usuarioVenceu) vitorias++; else derrotas++;
    }

    printf("\n%s%s%s%s\n", COR_NEGRITO, COR_MENU, T(M_SB_TITLE), COR_RESET);
    if (g_total == 0) {
        printf("%s%s%s\n", COR_CINZA, T(M_SB_EMPTY), COR_RESET);
        return;
    }

    printf("%s", COR_VITIMA);
    printf(T(M_SB_SIDES), pontosVitima, pontosCracker);
    printf("%s\n", COR_RESET);
    desenhar_barra_placar(pontosVitima, pontosCracker);

    printf("%s", COR_OURO);
    printf(T(M_SB_YOU), vitorias, derrotas);
    printf("%s\n", COR_RESET);

    double taxa = (vitorias + derrotas > 0) ? (100.0 * vitorias / (vitorias + derrotas)) : 0.0;
    printf(T(M_SB_WINRATE), taxa);
    printf("\n");

    int sequenciaAtual, melhorSequencia;
    calcular_sequencias(&sequenciaAtual, &melhorSequencia);

    if (sequenciaAtual > 0) {
        printf("%s", COR_VITIMA);
        printf(T(M_SB_STREAK_WIN), sequenciaAtual);
        printf("%s\n", COR_RESET);
    } else if (sequenciaAtual < 0) {
        printf("%s", COR_CRACKER);
        printf(T(M_SB_STREAK_LOSE), -sequenciaAtual);
        printf("%s\n", COR_RESET);
    }

    printf(T(M_SB_BEST_STREAK), melhorSequencia);
    printf("\n");
}

void placar_mostrar_historico(void) {
    placar_mostrar_resumo();
    if (g_total == 0) return;

    int quantas = g_total < MOSTRAR_ULTIMAS ? g_total : MOSTRAR_ULTIMAS;
    printf("\n%s", COR_MENU);
    printf(T(M_HIST_TITLE), quantas);
    printf("%s\n", COR_RESET);

    for (int i = g_total - 1; i >= g_total - quantas; i--) { /* mais recentes primeiro */
        const Partida *p = &g_partidas[i];
        char data[32] = "--/--/---- --:--";
        time_t t = (time_t)p->quando;
        struct tm *tm_local = localtime(&t);
        if (tm_local) strftime(data, sizeof(data), "%d/%m/%Y %H:%M", tm_local);

        char dif[32];
        config_rotulo((Dificuldade)p->dificuldade, dif, sizeof(dif));

        const char *corResultado = p->usuarioVenceu ? COR_VITIMA : COR_CRACKER;
        const char *corModo = (p->modo == MODO_VITIMA) ? COR_VITIMA : COR_CRACKER;

        printf("%s%s%s | %s%-8s%s | %s | %s%s%s | %lu %s\n",
               COR_CINZA, data, COR_RESET,
               corModo, p->modo == MODO_VITIMA ? T(M_MODE_VICTIM) : T(M_MODE_CRACKER), COR_RESET,
               dif,
               corResultado, p->usuarioVenceu ? T(M_RES_WON_SHORT) : T(M_RES_LOST_SHORT), COR_RESET,
               p->tentativas, T(M_TRIES));
    }
}