/*
 * ForcaBruta.c
 * ---------------------------------------------------------
 * Simulacao do modo Forca Bruta. Ver ForcaBruta.h.
 * Nenhum ataque real acontece aqui: so analise da senha e
 * calculo de tempo estimado a partir das taxas medidas.
 * ---------------------------------------------------------
 */

#include "ForcaBruta.h"
#include "Hash.h"
#include "Sha256.h"
#include "Aleatorio.h"
#include "argon2.h"

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include <time.h>

const char CHARSET[] =
    "abcdefghijklmnopqrstuvwxyz"
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
    "0123456789"
    "!@#$%^&*()-_=+[]{};:,.<>?/|~";

#define TAM_MINUSCULAS 26
#define TAM_MAIUSCULAS 26
#define TAM_DIGITOS    10
#define TAM_SIMBOLOS   33   /* pontuacao ASCII imprimivel + espaco */

/* Poder do atacante simulado no modo invasor (fixo): o desafio
   ali e acertar o plano, nao a dificuldade do atacante. */
#define MULTIPLICADOR_INVASOR 3e7
#define JANELA_INVASOR (3.0 * 86400.0)   /* 3 dias simulados */

static double g_taxaArgon = 1000.0;  /* valores padrao ate medir */
static double g_taxaSha = 2.0e6;

/* ----------------------------- taxas ----------------------------- */

static double agora(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + (double)t.tv_nsec / 1e9;
}

void fb_medir_taxas(void) {
    unsigned char salt[SALT_TAM] = {0}, saida[HASH_TAM];
    char texto[24];
    int n = 0;
    double inicio = agora(), s = 0.0;
    do {
        int len = snprintf(texto, sizeof(texto), "medida%d", n);
        argon2id_hash_raw(ARGON2_JOGO_T, ARGON2_JOGO_M, ARGON2_JOGO_P,
                          texto, (size_t)len, salt, SALT_TAM, saida, HASH_TAM);
        n++;
        s = agora() - inicio;
    } while (s < 0.2 || n < 20);
    g_taxaArgon = n / s;
    g_taxaSha = sha256_medir_taxa();
}

double fb_taxa_argon_local(void) { return g_taxaArgon; }
double fb_taxa_sha_local(void) { return g_taxaSha; }

/* ---------------------------- analise ---------------------------- */

static int tamanho_alfabeto(int classes) {
    int t = 0;
    if (classes & CL_MINUSCULA) t += TAM_MINUSCULAS;
    if (classes & CL_MAIUSCULA) t += TAM_MAIUSCULAS;
    if (classes & CL_DIGITO)    t += TAM_DIGITOS;
    if (classes & CL_SIMBOLO)   t += TAM_SIMBOLOS;
    return t;
}

/* Maior trecho de 'linha' (ou dela invertida) que aparece em 's',
   ignorando maiusculas/minusculas. Devolve a soma dos excessos
   (tamanho - 1) dos trechos com 4+ caracteres. */
static int reducao_teclado(const char *s, int len) {
    static const char *const LINHAS[] = { "qwertyuiop", "asdfghjkl", "zxcvbnm", "1234567890" };
    int reducao = 0;
    int i = 0;
    while (i < len) {
        int melhor = 0;
        for (int l = 0; l < 4; l++) {
            const char *linha = LINHAS[l];
            int tl = (int)strlen(linha);
            for (int dir = -1; dir <= 1; dir += 2) {
                for (int p = 0; p < tl; p++) {
                    int k = 0;
                    while (i + k < len) {
                        int q = p + dir * k;
                        if (q < 0 || q >= tl) break;
                        if (tolower((unsigned char)s[i + k]) != linha[q]) break;
                        k++;
                    }
                    if (k > melhor) melhor = k;
                }
            }
        }
        if (melhor >= 4) { reducao += melhor - 1; i += melhor; }
        else i++;
    }
    return reducao;
}

/* Sequencias de codigos consecutivos ("abcd", "4321") com 3+ chars. */
static int reducao_sequencia(const char *s, int len, int *achou) {
    int reducao = 0;
    int i = 0;
    *achou = 0;
    while (i < len - 2) {
        int passo = (unsigned char)s[i + 1] - (unsigned char)s[i];
        if ((passo == 1 || passo == -1) && isalnum((unsigned char)s[i])) {
            int k = 1;
            while (i + k < len && (unsigned char)s[i + k] - (unsigned char)s[i + k - 1] == passo &&
                   isalnum((unsigned char)s[i + k]))
                k++;
            if (k >= 3) {
                reducao += k - 1;
                if (k >= 4 || k == len) *achou = 1;
                i += k;
                continue;
            }
        }
        i++;
    }
    return reducao;
}

AnaliseSenha fb_analisar(const char *senha) {
    AnaliseSenha a;
    memset(&a, 0, sizeof(a));

    /* So os bytes ASCII contam para sequencias/teclado; caracteres
       nao-ASCII (e, c, emoji...) contam como "simbolo". */
    char ascii[256];
    int lenAscii = 0;
    int distintos[256] = {0};
    int qtdDistintos = 0;

    for (const unsigned char *p = (const unsigned char *)senha; *p; p++) {
        if ((*p & 0xC0) == 0x80) continue;          /* byte de continuacao UTF-8 */
        a.comprimento++;
        if (*p >= 0x80) { a.classes |= CL_SIMBOLO; continue; }
        if (lenAscii < (int)sizeof(ascii) - 1) ascii[lenAscii++] = (char)*p;
        if (!distintos[*p]) { distintos[*p] = 1; qtdDistintos++; }
        if (islower(*p)) a.classes |= CL_MINUSCULA;
        else if (isupper(*p)) a.classes |= CL_MAIUSCULA;
        else if (isdigit(*p)) a.classes |= CL_DIGITO;
        else a.classes |= CL_SIMBOLO;
    }
    ascii[lenAscii] = '\0';

    if (a.comprimento == 0) return a;

    a.tamanhoAlfabeto = tamanho_alfabeto(a.classes);
    double logAlf = log10((double)a.tamanhoAlfabeto);

    if (a.classes == CL_DIGITO) a.padroes |= PD_SO_DIGITO;

    int achouSeq = 0;
    int reducao = reducao_sequencia(ascii, lenAscii, &achouSeq);
    if (achouSeq) a.padroes |= PD_SEQUENCIA;

    int redTeclado = reducao_teclado(ascii, lenAscii);
    if (redTeclado > 0) a.padroes |= PD_TECLADO;
    if (redTeclado > reducao) reducao = redTeclado;

    double compEfetivo = a.comprimento - reducao;
    if (compEfetivo < 1) compEfetivo = 1;
    double log10C = compEfetivo * logAlf;

    /* Poucos caracteres diferentes: o atacante so precisa combinar
       esses poucos -> espaco bem menor. */
    if (a.comprimento >= 3 && (qtdDistintos <= 2 || qtdDistintos * 3 <= a.comprimento)) {
        a.padroes |= PD_REPETICAO;
        double alt = qtdDistintos * logAlf + log10((double)a.comprimento) +
                     a.comprimento * log10((double)(qtdDistintos > 1 ? qtdDistintos : 1));
        if (alt < log10C) log10C = alt;
    }

    a.log10Combinacoes = log10C;
    a.bitsEntropia = log10C / log10(2.0);

    int pont = (int)(a.bitsEntropia / 12.0);
    if (pont > 6) pont = 6;
    if (pont < 0) pont = 0;
    a.pontuacao = pont;
    a.classificacao = a.bitsEntropia < 36.0 ? 0 : (a.bitsEntropia < 60.0 ? 1 : 2);
    return a;
}

/* --------------------------- simulacao --------------------------- */

double fb_multiplicador_atacante(Dificuldade d) {
    switch (d) {
        case DIF_EASY:       return 1e5;
        case DIF_OK:         return 1e6;
        case DIF_HARD:       return 1e7;
        case DIF_ULTRA_HARD:
        default:             return 1e8;
    }
}

static double pot10_limitado(double expoente) {
    if (expoente > 300) expoente = 300;
    return pow(10.0, expoente);
}

/* Tempo medio = metade do espaco / taxa (em log10 para nao estourar). */
static SimulacaoForca simular_com(double log10Comb, double multiplicador) {
    SimulacaoForca s;
    memset(&s, 0, sizeof(s));
    s.janela = FB_JANELA_SEGUNDOS;
    s.taxaArgon = g_taxaArgon * multiplicador;
    s.taxaArgonProd = s.taxaArgon * ((double)ARGON2_JOGO_M * ARGON2_JOGO_T) /
                                    ((double)ARGON2_PROD_M * ARGON2_PROD_T);
    s.taxaSha = g_taxaSha * multiplicador;

    double l2 = log10(2.0);
    s.segArgon     = pot10_limitado(log10Comb - l2 - log10(s.taxaArgon));
    s.segArgonProd = pot10_limitado(log10Comb - l2 - log10(s.taxaArgonProd));
    s.segSha       = pot10_limitado(log10Comb - l2 - log10(s.taxaSha));

    s.quebrada = s.segArgon <= s.janela;
    if (s.quebrada) s.fracaoPercorrida = 0.5;
    else s.fracaoPercorrida = s.janela / (2.0 * s.segArgon); /* < 0.5 */
    return s;
}

SimulacaoForca fb_simular(double log10Combinacoes, Dificuldade d) {
    return simular_com(log10Combinacoes, fb_multiplicador_atacante(d));
}

/* ---------------------------- senha do bot ---------------------------- */

static const char *const GRUPOS[4] = {
    "abcdefghijklmnopqrstuvwxyz",
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ",
    "0123456789",
    "!@#$%^&*()-_=+[]{};:,.<>?/|~"
};

void fb_gerar_senha_bot(Dificuldade d, char *saida, size_t tam) {
    int minLen, maxLen, minClasses, maxClasses;
    switch (d) {
        case DIF_EASY:       minLen = 4;  maxLen = 6;  minClasses = 1; maxClasses = 2; break;
        case DIF_OK:         minLen = 7;  maxLen = 9;  minClasses = 2; maxClasses = 3; break;
        case DIF_HARD:       minLen = 9;  maxLen = 12; minClasses = 3; maxClasses = 4; break;
        case DIF_ULTRA_HARD:
        default:             minLen = 14; maxLen = 20; minClasses = 4; maxClasses = 4; break;
    }
    int len = minLen + aleatorio_int(maxLen - minLen + 1);
    if ((size_t)len >= tam) len = (int)tam - 1;

    /* Escolhe quais classes o bot usa (sempre comeca pelas minusculas,
       como uma pessoa faria). */
    int qtdClasses = minClasses + aleatorio_int(maxClasses - minClasses + 1);
    int usar[4] = {1, 0, 0, 0};
    int ordem[3] = {1, 2, 3};
    for (int i = 2; i > 0; i--) { int j = aleatorio_int(i + 1); int t = ordem[i]; ordem[i] = ordem[j]; ordem[j] = t; }
    for (int i = 0; i < qtdClasses - 1; i++) usar[ordem[i]] = 1;

    char grupoDe[64];
    int pos = 0;
    for (int g = 0; g < 4 && pos < len; g++) if (usar[g]) grupoDe[pos++] = (char)g; /* um de cada */
    while (pos < len) {
        int g;
        do { g = aleatorio_int(4); } while (!usar[g]);
        grupoDe[pos++] = (char)g;
    }
    for (int i = len - 1; i > 0; i--) { int j = aleatorio_int(i + 1); char t = grupoDe[i]; grupoDe[i] = grupoDe[j]; grupoDe[j] = t; }

    for (int i = 0; i < len; i++) {
        const char *grupo = GRUPOS[(int)grupoDe[i]];
        saida[i] = grupo[aleatorio_int((int)strlen(grupo))];
    }
    saida[len] = '\0';
}

/* --------------------------- plano do invasor --------------------------- */

double fb_multiplicador_invasor(void) { return MULTIPLICADOR_INVASOR; }
double fb_janela_invasor(void) { return JANELA_INVASOR; }

/* log10( soma de 10^t para t em termos[] ) sem estourar. */
static double log10_soma(const double *termos, int n) {
    if (n <= 0) return -INFINITY;
    double max = termos[0];
    for (int i = 1; i < n; i++) if (termos[i] > max) max = termos[i];
    double s = 0.0;
    for (int i = 0; i < n; i++) s += pow(10.0, termos[i] - max);
    return max + log10(s);
}

ResultadoPlano fb_avaliar_plano(const PlanoAtaque *plano, const AnaliseSenha *alvo, Dificuldade d) {
    (void)d;
    ResultadoPlano r;
    memset(&r, 0, sizeof(r));

    int classes = plano->classes & (CL_MINUSCULA | CL_MAIUSCULA | CL_DIGITO | CL_SIMBOLO);
    if (!classes) classes = CL_MINUSCULA;
    int cmin = plano->compMin < 1 ? 1 : plano->compMin;
    int cmax = plano->compMax < cmin ? cmin : plano->compMax;
    if (cmax > 64) cmax = 64;

    double logA = log10((double)tamanho_alfabeto(classes));
    double termos[64];
    int n = 0;
    for (int L = cmin; L <= cmax; L++) termos[n++] = L * logA;
    r.log10Espaco = log10_soma(termos, n);

    r.cobre = ((alvo->classes & ~classes) == 0) &&
              alvo->comprimento >= cmin && alvo->comprimento <= cmax;

    double log10Ate;
    if (r.cobre) {
        /* tamanhos menores inteiros + metade do tamanho certo */
        double t2[65];
        int m = 0;
        for (int L = cmin; L < alvo->comprimento; L++) t2[m++] = L * logA;
        t2[m++] = alvo->comprimento * logA - log10(2.0);
        log10Ate = log10_soma(t2, m);
    } else {
        log10Ate = r.log10Espaco; /* percorre tudo e nao acha */
    }

    /* simular_com usa "metade do espaco"; compensa somando log10(2). */
    r.sim = simular_com(log10Ate + log10(2.0), MULTIPLICADOR_INVASOR);
    r.sim.janela = JANELA_INVASOR;
    r.sim.quebrada = r.sim.segArgon <= r.sim.janela;
    r.sim.fracaoPercorrida = r.sim.quebrada ? 1.0 : r.sim.janela / r.sim.segArgon;
    if (!r.cobre) {
        r.sim.quebrada = 0;
        double total = r.sim.segArgon;
        r.sim.fracaoPercorrida = total > 0 ? (r.sim.janela / total) : 1.0;
        if (r.sim.fracaoPercorrida > 1.0) r.sim.fracaoPercorrida = 1.0;
    }
    return r;
}
