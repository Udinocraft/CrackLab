/*
 * Servidor.c
 * ---------------------------------------------------------
 * main() do CrackLab 3.0: sobe o servidor local que liga o
 * back-end em C (regras, simulacoes, Argon2id, placar) com a
 * interface visual em web/ (HTML + CSS + JavaScript).
 *
 * Uso:
 *   ./cracklab                 -> http://127.0.0.1:8080
 *   ./cracklab --porta 9000
 *   ./cracklab --web /caminho/para/web
 *   ./cracklab --host 0.0.0.0  -> modo publico (hospedagem): aceita
 *                                 conexoes de fora e nao grava o
 *                                 historico em arquivo (o placar
 *                                 fica no navegador de cada jogador)
 *
 * A porta tambem pode vir da variavel de ambiente PORT (padrao das
 * hospedagens, como o Render); --porta vale mais do que ela.
 *
 * Depois e so abrir o endereco mostrado no navegador.
 * ---------------------------------------------------------
 */

#define _POSIX_C_SOURCE 200809L
#include "Http.h"
#include "Api.h"
#include "Aleatorio.h"
#include "ForcaBruta.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifndef CRACKLAB_WEB_DIR
#define CRACKLAB_WEB_DIR "web"
#endif

static int existe_index(const char *pasta) {
    char caminho[1200];
    struct stat st;
    snprintf(caminho, sizeof(caminho), "%s/index.html", pasta);
    return stat(caminho, &st) == 0 && S_ISREG(st.st_mode);
}

/* Procura a pasta web/ em lugares comuns (rodando da raiz, de
   CrackLab/, ou da pasta de build do CLion/CMake). */
static const char *achar_pasta_web(const char *escolhida) {
    if (escolhida) return existe_index(escolhida) ? escolhida : NULL;
    static const char *const CANDIDATAS[] = {
        "web", "CrackLab/web", "../web", "../CrackLab/web", "../../CrackLab/web", CRACKLAB_WEB_DIR
    };
    for (size_t i = 0; i < sizeof(CANDIDATAS) / sizeof(CANDIDATAS[0]); i++)
        if (existe_index(CANDIDATAS[i])) return CANDIDATAS[i];
    return NULL;
}

/* Porta escrita em 'texto', ou 0 se nao for um numero de 1 a 65535. So
   valem digitos: "80abc", "+80" e " 80" sao recusados, e nao lidos como 80. */
static int ler_porta(const char *texto) {
    int porta = 0;
    for (const char *p = texto; *p; p++) {
        if (*p < '0' || *p > '9') return 0;
        porta = porta * 10 + (*p - '0');
        if (porta > 65535) return 0;
    }
    return porta;
}

int main(int argc, char **argv) {
    const char *host = "127.0.0.1";
    const char *textoPorta = getenv("PORT");
    if (!textoPorta || !*textoPorta) textoPorta = "8080";
    const char *web = NULL;

    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--porta") && i + 1 < argc) textoPorta = argv[++i];
        else if (!strcmp(argv[i], "--web") && i + 1 < argc) web = argv[++i];
        else if (!strcmp(argv[i], "--host") && i + 1 < argc) host = argv[++i];
        else {
            printf("Uso: %s [--porta N] [--web PASTA] [--host 127.0.0.1]\n", argv[0]);
            return 0;
        }
    }
    int porta = ler_porta(textoPorta);
    if (!porta) { fprintf(stderr, "Porta invalida: \"%s\". Use um numero de 1 a 65535.\n", textoPorta); return 1; }

    const char *pasta = achar_pasta_web(web);
    if (!pasta) {
        fprintf(stderr, "Nao encontrei a pasta web/ (index.html). Use --web CAMINHO.\n");
        return 1;
    }

    /* os salts e os ids das partidas dependem do gerador seguro do sistema */
    unsigned char sorteio;
    if (aleatorio_bytes(&sorteio, 1) != 0) {
        fprintf(stderr, "O gerador de numeros aleatorios do sistema (getentropy) nao responde. Sem ele o CrackLab nao roda.\n");
        return 1;
    }

    printf("CrackLab 3.0 - medindo a velocidade do Argon2id nesta maquina...\n");
    fb_medir_taxas();
    printf("  Argon2id (t=2, m=1 MiB): %.0f hashes/s por nucleo\n", fb_taxa_argon_local());
    printf("  SHA-256 (comparacao)   : %.0f hashes/s por nucleo\n", fb_taxa_sha_local());

    int local = strcmp(host, "127.0.0.1") == 0;
    api_iniciar(local);
    if (!local) printf("\nModo publico: aceitando conexoes em %s. O placar fica no navegador de cada jogador.\n", host);

    printf("\nInterface: pasta %s\n", pasta);
    printf("Abra no navegador:  http://%s:%d\n", strcmp(host, "127.0.0.1") == 0 ? "localhost" : host, porta);
    printf("(Ctrl+C para encerrar)\n\n");
    fflush(stdout);

    return http_servir(host, porta, pasta, api_tratar);
}
