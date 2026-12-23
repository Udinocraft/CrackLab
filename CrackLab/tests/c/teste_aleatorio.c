/* Numeros aleatorios: so getentropy(), sem arquivos nem rand(), e parada segura se ela falhar (Aleatorio.c). */
#define _DEFAULT_SOURCE
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/random.h>
#include <sys/wait.h>
#include <unistd.h>

static int g_falhar, g_chamadas, g_proibidas;
static int getentropy_teste(void *p, size_t n) {
    g_chamadas++;
    if (g_falhar) { errno = EIO; return -1; }
    return getentropy(p, n);
}
static FILE *fopen_teste(const char *c, const char *m) { g_proibidas++; return fopen(c, m); }
static int rand_teste(void) { g_proibidas++; return rand(); }
#define getentropy getentropy_teste
#define fopen fopen_teste
#define rand rand_teste
#include "Aleatorio.c"
#undef getentropy
#undef fopen
#undef rand
#include "teste.h"

/* Codigo de saida de 'f' num processo separado. */
static int sair_de(void (*f)(void)) {
    fflush(stdout);
    pid_t p = fork();
    if (p == 0) { freopen("/dev/null", "w", stderr); f(); _exit(0); }
    int st;
    waitpid(p, &st, 0);
    return WIFEXITED(st) ? WEXITSTATUS(st) : -1;
}
static void sortear_int(void) { aleatorio_int(10); }
static void sortear_real(void) { aleatorio_real(); }

int main(void) {
    /* bytes: preenche tudo e nao repete */
    unsigned char a[16] = {0}, b[16] = {0};
    CONFERE(aleatorio_bytes(a, sizeof(a)) == 0 && aleatorio_bytes(b, sizeof(b)) == 0);
    CONFERE(memcmp(a, b, sizeof(a)) != 0);

    /* inteiros: dentro da faixa e sem vies que apareca em 60 mil sorteios */
    int vezes[6] = {0};
    for (int i = 0; i < 60000; i++) { int x = aleatorio_int(6); CONFERE(x >= 0 && x < 6); vezes[x]++; }
    for (int i = 0; i < 6; i++) CONFERE(vezes[i] > 9400 && vezes[i] < 10600);   /* 6 desvios-padrao */
    CONFERE(aleatorio_int(1) == 0 && aleatorio_int(0) == 0 && aleatorio_int(-5) == 0);

    double soma = 0;
    for (int i = 0; i < 20000; i++) { double r = aleatorio_real(); CONFERE(r >= 0.0 && r < 1.0); soma += r; }
    CONFERE(soma / 20000 > 0.48 && soma / 20000 < 0.52);

    /* a fonte falha: quem pede bytes recebe o erro, e um sorteio para o programa em vez de sair previsivel */
    g_falhar = 1;
    CONFERE(aleatorio_bytes(a, sizeof(a)) == -1);
    CONFERE(sair_de(sortear_int) == 1);
    CONFERE(sair_de(sortear_real) == 1);

    CONFERE(g_chamadas > 80000);
    CONFERE(g_proibidas == 0);
    return g_falhas != 0;
}
