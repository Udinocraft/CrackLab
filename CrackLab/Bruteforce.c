/*
 * Bruteforce.c
 * ---------------------------------------------------------
 * Motor de forca bruta do jogo "Vitima vs Invasor".
 * Sem main() de proposito: este arquivo e um MODULO, chamado
 * diretamente por Menu.c (unico arquivo com main() no projeto).
 * Nada aqui usa system(), fork nem arquivos em disco - tudo
 * acontece na memoria do mesmo processo, ideal para rodar
 * direto no CLion.
 *
 * O hash usado e SHA-256 (implementacao propria, sem depender
 * de OpenSSL), no lugar do antigo DJB2. Isso deixa o ataque de
 * forca bruta tecnicamente mais realista: compara digests de
 * 32 bytes em vez de um unico inteiro, e cada tentativa custa
 * bem mais CPU - por isso a taxa de tentativas/segundo e sempre
 * recalibrada com dados reais, em vez de um chute fixo.
 *
 * Funcao publica: atacar(usuario, hashAlvo) -> ResultadoAtaque
 * ---------------------------------------------------------
 */

#include "Bruteforce.h"
#include "Idioma.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <stdint.h>

#define TAM_MAX_CANDIDATO 64
#define LIMITE_TEMPO_EXECUCAO 20.0 /* segundos reais max. por tamanho testado de verdade */

const char CHARSET[] =
    "abcdefghijklmnopqrstuvwxyz"
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
    "0123456789"
    "!@#$%^&*()-_=+[]{};:,.<>?/|~";

/* ===================================================================
 *                     SHA-256 (RFC 6234 / FIPS 180-4)
 * Implementacao compacta, autocontida e sem dependencias externas.
 * =================================================================== */

typedef struct {
    uint32_t estado[8];
    uint64_t totalBits;
    unsigned char buffer[64];
    size_t bufferUsado;
} Sha256Ctx;

static const uint32_t SHA256_K[64] = {
    0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
    0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
    0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
    0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
    0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
    0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
    0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
    0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
};

static uint32_t sha256_rotr(uint32_t x, uint32_t n) { return (x >> n) | (x << (32 - n)); }

static void sha256_processar_bloco(Sha256Ctx *ctx, const unsigned char bloco[64]) {
    uint32_t w[64];
    for (int i = 0; i < 16; i++) {
        w[i] = ((uint32_t)bloco[i * 4] << 24) | ((uint32_t)bloco[i * 4 + 1] << 16) |
               ((uint32_t)bloco[i * 4 + 2] << 8) | ((uint32_t)bloco[i * 4 + 3]);
    }
    for (int i = 16; i < 64; i++) {
        uint32_t s0 = sha256_rotr(w[i - 15], 7) ^ sha256_rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
        uint32_t s1 = sha256_rotr(w[i - 2], 17) ^ sha256_rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }

    uint32_t a = ctx->estado[0], b = ctx->estado[1], c = ctx->estado[2], d = ctx->estado[3];
    uint32_t e = ctx->estado[4], f = ctx->estado[5], g = ctx->estado[6], h = ctx->estado[7];

    for (int i = 0; i < 64; i++) {
        uint32_t S1 = sha256_rotr(e, 6) ^ sha256_rotr(e, 11) ^ sha256_rotr(e, 25);
        uint32_t ch = (e & f) ^ (~e & g);
        uint32_t temp1 = h + S1 + ch + SHA256_K[i] + w[i];
        uint32_t S0 = sha256_rotr(a, 2) ^ sha256_rotr(a, 13) ^ sha256_rotr(a, 22);
        uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
        uint32_t temp2 = S0 + maj;

        h = g; g = f; f = e; e = d + temp1;
        d = c; c = b; b = a; a = temp1 + temp2;
    }

    ctx->estado[0] += a; ctx->estado[1] += b; ctx->estado[2] += c; ctx->estado[3] += d;
    ctx->estado[4] += e; ctx->estado[5] += f; ctx->estado[6] += g; ctx->estado[7] += h;
}

static void sha256_iniciar(Sha256Ctx *ctx) {
    static const uint32_t estadoInicial[8] = {
        0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,
        0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19
    };
    memcpy(ctx->estado, estadoInicial, sizeof(estadoInicial));
    ctx->totalBits = 0;
    ctx->bufferUsado = 0;
}

static void sha256_atualizar(Sha256Ctx *ctx, const unsigned char *dados, size_t tamanho) {
    ctx->totalBits += (uint64_t)tamanho * 8;

    while (tamanho > 0) {
        size_t espaco = 64 - ctx->bufferUsado;
        size_t copiar = tamanho < espaco ? tamanho : espaco;
        memcpy(ctx->buffer + ctx->bufferUsado, dados, copiar);
        ctx->bufferUsado += copiar;
        dados += copiar;
        tamanho -= copiar;

        if (ctx->bufferUsado == 64) {
            sha256_processar_bloco(ctx, ctx->buffer);
            ctx->bufferUsado = 0;
        }
    }
}

static void sha256_finalizar(Sha256Ctx *ctx, unsigned char saida[HASH_TAM]) {
    unsigned char padding[72] = {0};
    padding[0] = 0x80;

    size_t tamPad = (ctx->bufferUsado < 56) ? (56 - ctx->bufferUsado) : (120 - ctx->bufferUsado);
    uint64_t totalBits = ctx->totalBits;

    sha256_atualizar(ctx, padding, tamPad);

    unsigned char tamanhoBits[8];
    for (int i = 0; i < 8; i++) tamanhoBits[i] = (unsigned char)(totalBits >> (56 - 8 * i));
    sha256_atualizar(ctx, tamanhoBits, 8);

    for (int i = 0; i < 8; i++) {
        saida[i * 4]     = (unsigned char)(ctx->estado[i] >> 24);
        saida[i * 4 + 1] = (unsigned char)(ctx->estado[i] >> 16);
        saida[i * 4 + 2] = (unsigned char)(ctx->estado[i] >> 8);
        saida[i * 4 + 3] = (unsigned char)(ctx->estado[i]);
    }
}

void hash_senha(const char *str, unsigned char saida[HASH_TAM]) {
    Sha256Ctx ctx;
    sha256_iniciar(&ctx);
    sha256_atualizar(&ctx, (const unsigned char *)str, strlen(str));
    sha256_finalizar(&ctx, saida);
}

int hash_igual(const unsigned char a[HASH_TAM], const unsigned char b[HASH_TAM]) {
    return memcmp(a, b, HASH_TAM) == 0;
}

/* ===================================================================
 *                       MOTOR DE FORCA BRUTA
 * =================================================================== */

static void formatar_tempo(double segundos, char *saida, size_t tam) {
    const double MINUTO = 60.0, HORA = 3600.0, DIA = 86400.0, ANO = 365.25 * DIA;
    if (segundos < MINUTO)      snprintf(saida, tam, "%.2f %s", segundos, T(M_T_SEC));
    else if (segundos < HORA)   snprintf(saida, tam, "%.2f %s", segundos / MINUTO, T(M_T_MIN));
    else if (segundos < DIA)    snprintf(saida, tam, "%.2f %s", segundos / HORA, T(M_T_HOUR));
    else if (segundos < ANO)    snprintf(saida, tam, "%.2f %s", segundos / DIA, T(M_T_DAY));
    else                        snprintf(saida, tam, "%.3e %s", segundos / ANO, T(M_T_YEAR));
}

/* Tenta de verdade, uma por uma, todas as combinacoes de tamanho L. */
static int forcar_tamanho(int L, const unsigned char hashAlvo[HASH_TAM], int tamanhoCharset,
                           unsigned long *tentativas, char *achada, double *segundosGastos) {
    int indices[TAM_MAX_CANDIDATO] = {0};
    char candidato[TAM_MAX_CANDIDATO + 1];
    unsigned char digest[HASH_TAM];
    clock_t inicio = clock();

    while (1) {
        for (int i = 0; i < L; i++) candidato[i] = CHARSET[indices[i]];
        candidato[L] = '\0';
        (*tentativas)++;

        hash_senha(candidato, digest);
        if (hash_igual(digest, hashAlvo)) {
            strcpy(achada, candidato);
            *segundosGastos = (double)(clock() - inicio) / CLOCKS_PER_SEC;
            return 1;
        }

        int pos = L - 1;
        while (pos >= 0) {
            indices[pos]++;
            if (indices[pos] < tamanhoCharset) break;
            indices[pos] = 0;
            pos--;
        }
        if (pos < 0) break; /* esgotou todas as combinacoes deste tamanho */
    }

    *segundosGastos = (double)(clock() - inicio) / CLOCKS_PER_SEC;
    return 0;
}

ResultadoAtaque atacar(const char *usuario, const unsigned char hashAlvo[HASH_TAM]) {
    ResultadoAtaque resultado = {0};
    int tamanhoCharset = (int)strlen(CHARSET);

    printf("%s\n", T(M_ATK_TITLE));
    printf(T(M_ATK_TARGET), usuario);

    /* SHA-256 e muito mais caro de calcular que um hash didatico como
       DJB2, entao o chute inicial e bem mais baixo; de qualquer forma
       a taxa real e recalibrada a cada tamanho com base no tempo
       efetivamente medido. */
    double taxaEstimada = 400000.0;
    unsigned long tentativasTotais = 0;
    clock_t inicioGeral = clock();
    char achada[TAM_MAX_CANDIDATO + 1] = {0};

    for (int L = 1; L <= TAM_MAX_CANDIDATO; L++) {
        double totalCombinacoes = pow((double)tamanhoCharset, (double)L);
        double tempoEstimado = totalCombinacoes / taxaEstimada;

        char bufTempo[64];
        formatar_tempo(tempoEstimado, bufTempo, sizeof(bufTempo));
        printf(T(M_ATK_LINE), L, totalCombinacoes, bufTempo);

        if (tempoEstimado > LIMITE_TEMPO_EXECUCAO) {
            printf(T(M_ATK_ABORT), bufTempo);
            printf("#####################################################\n");
            printf("%s\n", T(M_ATK_RESISTED));
            printf("#####################################################\n");
            resultado.quebrada = 0;
            resultado.tentativas = tentativasTotais;
            resultado.segundosGastos = (double)(clock() - inicioGeral) / CLOCKS_PER_SEC;
            return resultado;
        }

        unsigned long antes = tentativasTotais;
        double segundosGastos = 0.0;
        int encontrado = forcar_tamanho(L, hashAlvo, tamanhoCharset, &tentativasTotais, achada, &segundosGastos);

        unsigned long tentativasDesteTamanho = tentativasTotais - antes;
        if (segundosGastos > 0.001 && tentativasDesteTamanho > 0)
            taxaEstimada = tentativasDesteTamanho / segundosGastos; /* recalibra com velocidade real */

        if (encontrado) {
            double segundosTotais = (double)(clock() - inicioGeral) / CLOCKS_PER_SEC;
            printf(T(M_ATK_FOUND), achada);
            printf(T(M_ATK_STATS), tentativasTotais, segundosTotais);
            printf("\n#####################################################\n");
            printf("%s\n", T(M_ATK_CRACKED));
            printf("#####################################################\n");
            resultado.quebrada = 1;
            strncpy(resultado.senhaEncontrada, achada, sizeof(resultado.senhaEncontrada) - 1);
            resultado.tentativas = tentativasTotais;
            resultado.segundosGastos = segundosTotais;
            return resultado;
        }
    }

    printf("%s", T(M_ATK_EXHAUSTED));
    resultado.quebrada = 0;
    resultado.tentativas = tentativasTotais;
    resultado.segundosGastos = (double)(clock() - inicioGeral) / CLOCKS_PER_SEC;
    return resultado;
}