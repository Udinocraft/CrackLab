/*
 * Perfil.c
 * ---------------------------------------------------------
 * Modulo de criacao de perfil/senha do CrackLab.
 * Sem main() de proposito: e chamado por Menu.c.
 * O tempo limite vem da dificuldade escolhida (Config.h) e
 * todos os textos vem de Idioma.h.
 *
 * Novidades:
 *  - hash_senha agora e SHA-256 (ver Bruteforce.c/.h).
 *  - modo_vitima mostra um indicador visual (barra colorida) da
 *    forca da senha - mas esse indicador some em Hard e Ultra
 *    Hard, onde o tempo curto nao deixa espaco pra essa ajuda.
 *  - o bot do modo cracker (gerar_senha_bot) ficou mais esperto:
 *    a forca e o tamanho da senha dele escalam com a dificuldade
 *    escolhida, sempre misturando minusculas/maiusculas/numeros/
 *    simbolos em vez de confiar so na sorte do rand().
 * ---------------------------------------------------------
 */

#include "Perfil.h"
#include "Bruteforce.h"
#include "Config.h"
#include "Idioma.h"
#include "Cores.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <unistd.h>
#include <sys/select.h>

#define TAM_MAX 64

/* Le uma linha do teclado mostrando uma contagem regressiva ate
   'prazoFinal'. Retorna 1 se leu algo a tempo, 0 se o tempo
   esgotou antes de um ENTER. */
static int ler_com_cronometro(const char *rotulo, char *buffer, size_t tamanho, time_t prazoFinal) {
    while (1) {
        int restante = (int)(prazoFinal - time(NULL));
        if (restante <= 0) {
            printf("%s", T(M_TIME_UP));
            return 0;
        }

        char fmtRelogio[128];
        printf(corfmt(fmtRelogio, sizeof(fmtRelogio), COR_VITIMA, T(M_CLOCK)), restante, rotulo);
        fflush(stdout);

        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(STDIN_FILENO, &readfds);
        struct timeval tv = {1, 0}; /* verifica a cada 1s, atualizando o relogio */

        int pronto = select(STDIN_FILENO + 1, &readfds, NULL, NULL, &tv);
        if (pronto > 0 && FD_ISSET(STDIN_FILENO, &readfds)) {
            if (fgets(buffer, (int)tamanho, stdin) == NULL) return 0;
            buffer[strcspn(buffer, "\n")] = 0;
            printf("\n");
            return 1;
        }
    }
}

/* Desenha uma barrinha "[####......]" de 'largura' posicoes,
   preenchida de acordo com pontuacao/pontuacaoMax, na cor dada. */
static void desenhar_barra_forca(int pontuacao, int pontuacaoMax, int largura, const char *cor) {
    if (pontuacao > pontuacaoMax) pontuacao = pontuacaoMax;
    if (pontuacao < 0) pontuacao = 0;

    int preenchido = (int)((double)pontuacao / pontuacaoMax * largura + 0.5);

    printf("%s[", cor);
    for (int i = 0; i < largura; i++) putchar(i < preenchido ? '#' : '.');
    printf("]%s", COR_RESET);
}

/* Avalia a senha e, quando o indicador esta habilitado na
   dificuldade atual, mostra a barra colorida de forca. */
static void avaliar_forca(const char *senha) {
    int len = (int)strlen(senha);
    int minus = 0, maius = 0, digito = 0, simbolo = 0;

    for (int i = 0; i < len; i++) {
        unsigned char c = (unsigned char)senha[i];
        if (islower(c)) minus = 1;
        else if (isupper(c)) maius = 1;
        else if (isdigit(c)) digito = 1;
        else simbolo = 1;
    }

    int variedade = minus + maius + digito + simbolo;
    int pontuacao = 0;
    if (len >= 12) pontuacao += 2;
    else if (len >= 8) pontuacao += 1;
    pontuacao += variedade;
    const int PONTUACAO_MAX = 6; /* 2 (tamanho) + 4 (variedade) */

    const char *classificacao;
    const char *cor;
    if (pontuacao <= 2)      { classificacao = T(M_WEAK);   cor = COR_FRACA;  }
    else if (pontuacao <= 4) { classificacao = T(M_MEDIUM); cor = COR_MEDIA;  }
    else                     { classificacao = T(M_STRONG); cor = COR_FORTE; }

    printf("\n%s%s%s\n", COR_NEGRITO, T(M_EV_TITLE), COR_RESET);
    printf(T(M_EV_LEN), len);                                    printf("\n");
    printf(T(M_EV_CASE), minus ? T(M_YES) : T(M_NO), maius ? T(M_YES) : T(M_NO));   printf("\n");
    printf(T(M_EV_NUMSYM), digito ? T(M_YES) : T(M_NO), simbolo ? T(M_YES) : T(M_NO)); printf("\n");
    printf("%s", cor);
    printf(T(M_EV_CLASS), classificacao);
    printf("  ");
    desenhar_barra_forca(pontuacao, PONTUACAO_MAX, 10, cor);
    printf("\n%s================================%s\n", cor, COR_RESET);
}

/* ---------------------- MODO VITIMA ---------------------- */
Perfil modo_vitima(void) {
    Perfil p = {0};
    char usuario[64];
    const Dificuldade dif = config_dificuldade();
    const int tempo = config_tempo_segundos();

    printf("%s%s%s\n", COR_VITIMA, T(M_VIC_TITLE), COR_RESET);
    printf("%s", T(M_VIC_ASK_USER));
    fflush(stdout);
    if (fgets(usuario, sizeof(usuario), stdin) == NULL) {
        p.sucesso = 0;
        return p;
    }
    usuario[strcspn(usuario, "\n")] = 0;
    if (strlen(usuario) == 0) strncpy(usuario, T(M_DEFAULT_USER), sizeof(usuario) - 1);
    strncpy(p.usuario, usuario, sizeof(p.usuario) - 1); /* ja guardado: aparece no historico mesmo se o tempo acabar */

    char fmtIntro[256];
    printf(corfmt(fmtIntro, sizeof(fmtIntro), COR_VITIMA, T(M_VIC_TIMER_INTRO)), tempo);
    printf("\n%s", T(M_PRESS_START));
    fflush(stdout);
    getchar();

    time_t prazo = time(NULL) + tempo;

    char senha[TAM_MAX];
    if (!ler_com_cronometro(T(M_PASSWORD), senha, sizeof(senha), prazo) || strlen(senha) == 0) {
        p.sucesso = 0;
        return p;
    }

    if (config_mostrar_indicador_forca(dif))
        avaliar_forca(senha);

    hash_senha(senha, p.hash);
    p.sucesso = 1;

    printf("\n%s%s%s\n", COR_VITIMA, T(M_PROFILE_CREATED), COR_RESET);
    return p;
}

/* ---------------------- MODO CRACKER ---------------------- */

/* Embaralha os 'tamanho' primeiros bytes de 'v' (Fisher-Yates). */
static void embaralhar(char *v, int tamanho) {
    for (int i = tamanho - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        char tmp = v[i]; v[i] = v[j]; v[j] = tmp;
    }
}

/* Gera uma senha para o bot. Quanto maior a dificuldade escolhida
   pelo jogador, mais "esperto" o bot fica: a senha cresce e passa
   a garantir minuscula + maiuscula + numero + simbolo em vez de
   depender so da sorte, exatamente como um usuario cuidadoso
   faria de verdade. */
static void gerar_senha_bot(char *saida) {
    static const char LOWER[]  = "abcdefghijklmnopqrstuvwxyz";
    static const char UPPER[]  = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    static const char DIGITS[] = "0123456789";
    static const char SYMBOLS[] = "!@#$%^&*()-_=+[]{};:,.<>?/|~";
    int tamanhoCharset = (int)strlen(CHARSET);

    Dificuldade dif = config_dificuldade();
    int minLen, maxLen, garantirVariedade;

    switch (dif) {
        case DIF_EASY:
            minLen = 4; maxLen = 6; garantirVariedade = 0; break;
        case DIF_OK:
            minLen = 7; maxLen = 10; garantirVariedade = 1; break;
        case DIF_HARD:
            minLen = 12; maxLen = 16; garantirVariedade = 1; break;
        case DIF_ULTRA_HARD:
        default:
            minLen = 18; maxLen = 24; garantirVariedade = 1; break;
    }

    int tamanho = minLen + rand() % (maxLen - minLen + 1);
    int pos = 0;

    if (garantirVariedade) {
        /* Garante pelo menos um caractere de cada categoria antes de
           completar o resto aleatoriamente - um bot "burro" so
           sorteava do CHARSET inteiro e podia acabar com uma senha
           fraca por pura ma sorte; este nao corre esse risco. */
        saida[pos++] = LOWER[rand() % (int)strlen(LOWER)];
        saida[pos++] = UPPER[rand() % (int)strlen(UPPER)];
        saida[pos++] = DIGITS[rand() % (int)strlen(DIGITS)];
        saida[pos++] = SYMBOLS[rand() % (int)strlen(SYMBOLS)];
    }

    for (; pos < tamanho; pos++)
        saida[pos] = CHARSET[rand() % tamanhoCharset];

    saida[tamanho] = '\0';
    embaralhar(saida, tamanho);
}

static void mostrar_manual(void) {
    printf("\n%s%s%s\n", COR_AVISO, T(M_MANUAL_TITLE), COR_RESET);
    printf(T(M_MANUAL_BODY), (int)strlen(CHARSET));
    printf("===========================================================\n\n");
}

Perfil modo_invasor(void) {
    Perfil p = {0};
    const int tempo = config_tempo_segundos();

    printf("%s%s%s\n", COR_CRACKER, T(M_CRK_TITLE), COR_RESET);
    printf(T(M_CRK_INTRO), tempo);
    printf("\n%s", T(M_CRK_WAIT_START));
    fflush(stdout);
    getchar();

    srand((unsigned int)time(NULL));
    char senhaBot[32];
    gerar_senha_bot(senhaBot);

    time_t prazo = time(NULL) + tempo;
    while (1) {
        int restante = (int)(prazo - time(NULL));
        if (restante <= 0) {
            printf("%s", T(M_CRK_BOT_DONE_BAR));
            break;
        }

        char fmtEspera[160];
        printf(corfmt(fmtEspera, sizeof(fmtEspera), COR_CRACKER, T(M_CRK_WAITING)), restante);
        fflush(stdout);

        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(STDIN_FILENO, &readfds);
        struct timeval tv = {1, 0};

        int pronto = select(STDIN_FILENO + 1, &readfds, NULL, NULL, &tv);
        if (pronto > 0 && FD_ISSET(STDIN_FILENO, &readfds)) {
            char linha[32];
            if (fgets(linha, sizeof(linha), stdin)) {
                linha[strcspn(linha, "\n")] = 0;
                for (int i = 0; linha[i]; i++) linha[i] = (char)tolower((unsigned char)linha[i]);
                if (strcmp(linha, "manual") == 0) mostrar_manual();
            } else {
                break; /* entrada encerrada */
            }
        }
    }

    strncpy(p.usuario, "bot", sizeof(p.usuario) - 1);
    hash_senha(senhaBot, p.hash);
    p.sucesso = 1;
    return p;
}