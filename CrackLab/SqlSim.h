#ifndef SQLSIM_H
#define SQLSIM_H

#include "Config.h"

/*
 * SqlSim.h
 * ---------------------------------------------------------
 * Modo "SQL Injection" - jogo de estrategia SIMULADO.
 * Nenhuma consulta SQL real e montada ou executada: tecnicas e
 * defesas sao conceitos (ids) e a regra de quem bloqueia o que
 * segue as boas praticas da OWASP.
 *
 * VITIMA: voce e quem cuida do site. A cada rodada (com o tempo
 *   da dificuldade) escolhe defesas com o orcamento disponivel;
 *   depois o bot atacante tenta tecnicas. Cada tecnica que passa
 *   tira "integridade" dos dados. Sobreviva as rodadas.
 * INVASOR: o bot protegeu o site com defesas escondidas. Com um
 *   numero limitado de tentativas (cada uma com o tempo da
 *   dificuldade) descubra uma tecnica que passa. "Reconhecimento"
 *   revela uma defesa, mas gasta uma tentativa.
 * ---------------------------------------------------------
 */

typedef enum {
    SQ_T_LOGIN,       /* contorno de autenticacao */
    SQ_T_UNIAO,       /* extracao de dados por uniao de consultas */
    SQ_T_ERRO,        /* explorar mensagens de erro detalhadas */
    SQ_T_CEGA,        /* cega por respostas verdadeiro/falso */
    SQ_T_TEMPO,       /* cega por tempo de resposta */
    SQ_T_EMPILHADA,   /* consultas empilhadas (alterar/apagar dados) */
    SQ_T_SEGUNDA,     /* segunda ordem (dado salvo usado depois) */
    SQ_T_TOTAL
} SqlTecnica;

typedef enum {
    SQ_D_PARAM,          /* consultas parametrizadas na entrada */
    SQ_D_PARAM_INTERNO,  /* parametrizar tambem consultas com dados ja salvos */
    SQ_D_ERROS,          /* mensagens de erro genericas */
    SQ_D_PRIVILEGIO,     /* usuario do banco com privilegio minimo */
    SQ_D_VALIDACAO,      /* validacao por lista de permissoes */
    SQ_D_WAF,            /* firewall de aplicacao (bloqueio parcial) */
    SQ_D_LIMITE,         /* limite de tentativas + monitoramento */
    SQ_D_TIMEOUT,        /* tempo maximo de consulta */
    SQ_D_TOTAL
} SqlDefesa;

#define SQ_MAX_ATAQUES_RODADA 3

int sq_custo(SqlDefesa d);
int sq_dano(SqlTecnica t);
/* 1 se a defesa d (sozinha) bloqueia sempre a tecnica t. */
int sq_bloqueia(SqlDefesa d, SqlTecnica t);
/* 1 se o WAF atua sobre a tecnica t (bloqueio com chance). */
int sq_waf_atua(SqlTecnica t);

/* ------------------------------ VITIMA ------------------------------ */
typedef struct {
    Dificuldade dif;
    int rodada, totalRodadas;
    int orcamento;
    int integridade, integridadeMax;
    int ativas[SQ_D_TOTAL];
    int ultimoBloqueio[SQ_T_TOTAL];
    int fim, venceu;
} SqlVitima;

typedef struct {
    int tecnica;
    int bloqueado;
    int bloqueadoPor;   /* SqlDefesa ou -1 */
    int dano;
} SqlAtaque;

typedef struct {
    int qtd;
    SqlAtaque ataques[SQ_MAX_ATAQUES_RODADA];
    int compradas[SQ_D_TOTAL];   /* 1 = comprada nesta rodada */
} SqlRodada;

void sq_vitima_iniciar(SqlVitima *v, Dificuldade d);
int sq_orcamento_rodada(Dificuldade d);
/* 'compras' = ids desejados (ignora repetidos/ja ativos/sem saldo).
   'atrasado' = tempo da rodada estourou -> compras ignoradas. */
SqlRodada sq_vitima_rodada(SqlVitima *v, const int *compras, int qtdCompras, int atrasado);

/* ------------------------------ INVASOR ------------------------------ */
typedef struct {
    Dificuldade dif;
    int defesas[SQ_D_TOTAL];
    int reveladas[SQ_D_TOTAL];
    int testadas[SQ_T_TOTAL];
    int tentativas;
    int fim, venceu;
} SqlInvasor;

typedef enum { SQ_R_SUCESSO, SQ_R_BLOQUEADO, SQ_R_RECON, SQ_R_TEMPO, SQ_R_INVALIDO } SqlResultado;

typedef struct {
    SqlResultado resultado;
    int defesa;        /* defesa que bloqueou / revelada (-1 = nao informado) */
    int tecnica;
} SqlAcao;

void sq_invasor_iniciar(SqlInvasor *s, Dificuldade d);
/* tecnica >= 0: atacar; tecnica == -1: reconhecimento; atrasado: perde a vez. */
SqlAcao sq_invasor_agir(SqlInvasor *s, int tecnica, int atrasado);
/* Na dificuldade d o jogador ve qual defesa bloqueou? */
int sq_mostra_bloqueador(Dificuldade d);

#endif /* SQLSIM_H */
