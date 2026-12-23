#ifndef FORCABRUTA_H
#define FORCABRUTA_H

#include <stddef.h>
#include "Config.h"

/*
 * ForcaBruta.h
 * ---------------------------------------------------------
 * Modo "Forca Bruta" do CrackLab - agora uma SIMULACAO.
 *
 * O jogo nao executa nenhum ataque de verdade. Ele:
 *   1. mede nesta maquina quantos hashes Argon2id (parametros
 *      do jogo) e SHA-256 por segundo ela calcula;
 *   2. analisa a senha: tamanho, variedade de caracteres, padroes
 *      fracos (repeticao, sequencias, linhas do teclado) e uma
 *      lista de senhas comuns -> quantidade efetiva de combinacoes;
 *   3. estima quanto tempo um atacante simulado, com o poder de
 *      calculo definido pela dificuldade, levaria para percorrer
 *      essas combinacoes. Se couber na "janela de ataque" (30 dias
 *      simulados), a senha e considerada quebrada.
 *
 * A comparacao Argon2id x SHA-256 mostra por que um hash de senha
 * lento e com memoria faz tanta diferenca.
 * ---------------------------------------------------------
 */

#define FB_JANELA_SEGUNDOS (30.0 * 86400.0)   /* 30 dias simulados */

/* Classes de caracteres (bits) */
#define CL_MINUSCULA 1
#define CL_MAIUSCULA 2
#define CL_DIGITO    4
#define CL_SIMBOLO   8

/* Padroes fracos detectados (bits) */
#define PD_REPETICAO 1   /* "aaaaaa" ou muitos caracteres repetidos */
#define PD_SEQUENCIA 2   /* "abcd", "1234", "9876" */
#define PD_TECLADO   4   /* "qwerty", "asdf", "zxcv" */
#define PD_SO_DIGITO 8   /* so numeros */
#define PD_COMUM     16  /* esta na lista de senhas mais usadas, talvez enfeitada: "P@ssw0rd2024!" */

extern const char CHARSET[];

typedef struct {
    int comprimento;          /* em caracteres, de qualquer alfabeto */
    int classes;              /* bits CL_* */
    int tamanhoAlfabeto;      /* 26/52/62/95... conforme as classes, mais os alfabetos grandes */
    int padroes;              /* bits PD_* */
    double log10Combinacoes;  /* combinacoes efetivas (log10) */
    double bitsEntropia;      /* log2 das combinacoes efetivas */
    int pontuacao;            /* 0..6 (barra de forca) */
    int classificacao;        /* 0 fraca, 1 media, 2 forte */
} AnaliseSenha;

typedef struct {
    double taxaArgon;         /* hashes/s do atacante simulado - Argon2id do jogo */
    double taxaArgonProd;     /* idem, com parametros de producao (m=19 MiB) */
    double taxaSha;           /* idem, se fosse SHA-256 */
    double segArgon;          /* tempo medio para achar a senha */
    double segArgonProd;
    double segSha;
    double janela;            /* janela de ataque (s) */
    int quebrada;             /* 1 = coube na janela com Argon2id */
    double fracaoPercorrida;  /* 0..1 do espaco percorrido ate parar (animacao) */
} SimulacaoForca;

/* Mede as taxas da maquina (chamar uma vez; demora ~0.3 s). */
void fb_medir_taxas(void);
double fb_taxa_argon_local(void);   /* Argon2id/s, 1 nucleo, parametros do jogo */
double fb_taxa_sha_local(void);     /* SHA-256/s, 1 nucleo */

AnaliseSenha fb_analisar(const char *senha);

/* Multiplicador do poder de calculo do atacante simulado por
   dificuldade (quantas "maquinas como esta" ele tem). */
double fb_multiplicador_atacante(Dificuldade d);

/* Simula um ataque contra 'log10Combinacoes' combinacoes, com o
   atacante da dificuldade 'd'. */
SimulacaoForca fb_simular(double log10Combinacoes, Dificuldade d);

/* Senha do bot (modo invasor): mais forte quanto maior a dificuldade. */
void fb_gerar_senha_bot(Dificuldade d, char *saida, size_t tam);

/* --- Modo invasor: plano de ataque por mascara (simulado) ---
   O jogador escolhe quais classes de caracteres e qual faixa de
   tamanho o ataque vai cobrir. Se a senha do bot estiver dentro do
   plano, o tempo depende do tamanho do espaco escolhido. */
typedef struct {
    int classes;      /* bits CL_* escolhidos */
    int compMin;
    int compMax;
} PlanoAtaque;

typedef struct {
    int cobre;              /* 1 = a senha do bot esta dentro do plano */
    double log10Espaco;     /* tamanho do espaco do plano (log10) */
    SimulacaoForca sim;     /* tempo para chegar na senha (ou percorrer tudo) */
} ResultadoPlano;

/* Poder e janela do atacante do modo invasor (para estimativas na interface). */
double fb_multiplicador_invasor(void);
double fb_janela_invasor(void);

ResultadoPlano fb_avaliar_plano(const PlanoAtaque *plano, const AnaliseSenha *alvo, Dificuldade d);

#endif /* FORCABRUTA_H */
