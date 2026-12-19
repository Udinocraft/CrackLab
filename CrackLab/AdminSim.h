#ifndef ADMINSIM_H
#define ADMINSIM_H

#include "SqlSim.h"
#include "DosSim.h"
#include "EngSocial.h"

/*
 * AdminSim.h
 * ---------------------------------------------------------
 * Modo "Administrador": o jogador so assiste a um bot vitima
 * contra um bot invasor. Ele escolhe o tipo de site, a linguagem
 * que a vitima usa e 1 ou 2 ataques; pode apostar em quem vence.
 *
 * A linguagem pesa de dois jeitos:
 *   - adequacao ao site (pouco indicada / boa / ideal) -> mais
 *     orcamento de defesas;
 *   - tracos proprios: desempenho (capacidade contra DoS), acesso
 *     seguro ao banco por padrao (consultas parametrizadas) e
 *     bibliotecas de hash de senha.
 * A engenharia social ignora a linguagem.
 *
 * Tudo e simulado com as regras dos outros modos (SqlSim, DosSim,
 * ForcaBruta, EngSocial); nenhum ataque real acontece. O invasor
 * vence se pelo menos um ataque passar.
 * ---------------------------------------------------------
 */

typedef enum { AD_S_BANCO, AD_S_LOJA, AD_S_SOCIAL, AD_S_HOSPITAL, AD_S_BLOG, AD_S_JOGO, AD_S_TOTAL } AdSite;

typedef enum {
    AD_L_PYTHON, AD_L_C, AD_L_CPP, AD_L_RUST, AD_L_JAVA, AD_L_GO, AD_L_JS, AD_L_PHP, AD_L_TS, AD_L_TOTAL
} AdLinguagem;

/* Mesma numeracao de TipoAtaque (Placar.h). */
typedef enum { AD_A_FORCA, AD_A_SQLI, AD_A_DOS, AD_A_SOCIAL, AD_A_TOTAL } AdAtaque;

/* Defesas proprias do modo para forca bruta e engenharia social. */
typedef enum { AD_F_HASH, AD_F_POLITICA, AD_F_2FA, AD_F_TOTAL } AdDefesaForca;
typedef enum { AD_E_TREINO, AD_E_CANAL, AD_E_TOTAL } AdDefesaSocial;

typedef enum { AD_T_DESEMPENHO, AD_T_BANCO, AD_T_SENHAS, AD_T_TOTAL } AdTraco;

#define AD_MAX_ATAQUES 2
#define AD_MAX_COMPRAS 24
#define AD_SQL_PASSOS 5      /* 1 reconhecimento + 4 tentativas */
#define AD_DOS_ONDAS 3
#define AD_SOCIAL_PASSOS SE_PASSOS_INVASOR

typedef struct {
    int site, ling;
    int ataques[AD_MAX_ATAQUES];
    int qtdAtaques;
    int aposta;              /* -1 sem aposta, 0 vitima, 1 invasor */
} AdConfig;

typedef struct {
    int familia;             /* AdAtaque */
    int id;                  /* defesa dentro da familia */
    int custo;               /* 0 = veio de graca com a linguagem */
} AdCompra;

typedef struct {
    int qtd;
    SqlAcao passos[AD_SQL_PASSOS];   /* tecnica -1 = reconhecimento */
} AdSql;

typedef struct {
    double multCapacidade;
    int foco[AD_DOS_ONDAS];
    DosOnda ondas[AD_DOS_ONDAS];
    double media;
} AdDos;

typedef struct {
    int politica, hashLento, doisFatores;
    int comprimento, classes;
    double log10Combinacoes;
    double segundos, janela;
    int quebrada;            /* a senha caiu na janela de ataque */
} AdForca;

typedef struct {
    int persona, nivel;
    int qtd;
    int slot[AD_SOCIAL_PASSOS];
    int desconfiada[AD_SOCIAL_PASSOS];
    double suspeita[AD_SOCIAL_PASSOS];
    int motivo;              /* SeFim */
    int sinais;
} AdSocial;

typedef struct {
    int tipo;                /* AdAtaque */
    int sucesso;             /* 1 = o ataque passou */
    AdSql sql;
    AdDos dos;
    AdForca forca;
    AdSocial social;
} AdResultado;

typedef struct {
    AdConfig cfg;
    int adequacao;
    int orcamento, gasto;
    int qtdCompras;
    AdCompra compras[AD_MAX_COMPRAS];
    int sqlAtivas[SQ_D_TOTAL];
    int dosAtivas[DS_D_TOTAL];
    int forcaAtivas[AD_F_TOTAL];
    int socialAtivas[AD_E_TOTAL];
    AdResultado res[AD_MAX_ATAQUES];
    int invasorVenceu;
    int acertou;             /* -1 sem aposta */
} AdPartida;

/* 0 pouco indicada, 1 boa, 2 ideal (-1 se fora da faixa). */
int ad_adequacao(int site, int ling);
/* Traco 0..2 da linguagem (-1 se fora da faixa). */
int ad_traco(int ling, int traco);
/* Custo de uma defesa para esta linguagem (0 = de graca). */
int ad_custo(int familia, int id, int ling);
/* 1 se a configuracao e valida. */
int ad_config_valida(const AdConfig *cfg);
/* Joga a partida inteira. Retorna 0 (e nao mexe em 'saida') se a
   configuracao for invalida. */
int ad_jogar(const AdConfig *cfg, AdPartida *saida);

#endif /* ADMINSIM_H */
