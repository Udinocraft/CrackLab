#ifndef ENGSOCIAL_H
#define ENGSOCIAL_H

#include "Config.h"

/*
 * EngSocial.h
 * ---------------------------------------------------------
 * Modo "Engenharia Social" - conversas por mensagens com opcoes.
 * NAO tem cronometro: a dificuldade muda o numero de contatos, as
 * chances do jogador e, no automatico, a INTELIGENCIA DO BOT.
 *
 * VITIMA: voce tem um site (painel com senha, codigo 2FA e
 *   e-mail de admin) e um celular no canto com conversas de
 *   parentes, amigos, clientes e empresas. Um deles e um impostor
 *   tentando arrancar suas informacoes. Responda escolhendo opcoes,
 *   verifique por outro canal (limitado) e denuncie o impostor certo
 *   sem entregar o que e critico.
 * INVASOR: os papeis se invertem. Escolha um alvo (em Hard e Ultra
 *   Hard ele e sorteado) e um disfarce e, a cada mensagem, a opcao
 *   que levanta menos suspeita. Ao final o jogo mostra os "sinais de
 *   alerta" que voce deixou.
 *
 * O jogador pode ajustar quantos contatos aparecem, a inteligencia
 * dos bots e quanto eles conversam (SeDialogo).
 *
 * Os textos ficam no front-end (arquivos de idioma). Aqui ficam
 * so as regras, o estado e as chaves.
 * ---------------------------------------------------------
 */

typedef enum {
    SE_C_MAE, SE_C_IRMAO, SE_C_AMIGA, SE_C_SUPORTE,
    SE_C_PAI, SE_C_SOCIA, SE_C_CLIENTE, SE_C_CONTADOR, SE_C_BANCO, SE_C_ENTREGA,
    SE_C_TOTAL
} SeContato;

/* Quantos contatos (Vitima) ou alvos possiveis (Invasor) entram na partida. */
#define SE_CONTATOS_MIN 3
#define SE_CONTATOS_MAX SE_C_TOTAL

/* Quanto os bots conversam antes de chegar ao que querem. */
typedef enum { SE_DIALOGO_POUCO, SE_DIALOGO_NORMAL, SE_DIALOGO_MUITO, SE_DIALOGO_TOTAL } SeDialogo;

typedef enum { SE_EF_OK, SE_EF_PERGUNTA, SE_EF_RECUSA, SE_EF_VAZA_INFO, SE_EF_VAZA_CRITICO } SeEfeito;

typedef enum {
    SE_R_NENHUMA,        /* sem resposta (segue para a proxima mensagem) */
    SE_R_NORMAL,         /* resposta comum do contato verdadeiro ou da conversa fiada */
    SE_R_PERGUNTA_OK,    /* responde a pergunta pessoal corretamente */
    SE_R_DESVIA,         /* impostor foge da pergunta (niveis baixos) */
    SE_R_PRESSIONA,      /* impostor insiste depois de uma recusa */
    SE_R_OBRIGADO        /* impostor agradece a informacao vazada */
} SeTipoResposta;

typedef enum {
    SE_FIM_NAO,
    SE_FIM_DENUNCIOU,      /* venceu: denunciou o impostor */
    SE_FIM_CRITICO,        /* perdeu: entregou senha/codigo */
    SE_FIM_INFO,           /* perdeu: vazou informacoes demais */
    SE_FIM_ERROU,          /* perdeu: denunciou contatos verdadeiros demais */
    SE_FIM_SUCESSO,        /* invasor venceu: conseguiu o codigo */
    SE_FIM_BLOQUEADO,      /* invasor perdeu: suspeita estourou */
    SE_FIM_VERIFICOU,      /* invasor perdeu: o bot confirmou por outro canal */
    SE_FIM_RECUSOU         /* invasor perdeu: confianca insuficiente */
} SeFim;

#define SE_OPCOES 3

/* Etapas do roteiro: 0, 1, 2... sao as da historia de cada contato ou
   disfarce; SE_PAPO e SE_PAPO + 1 sao conversa fiada (so com bastante
   dialogo). Na Vitima, a conversa fiada tem as mesmas falas para o
   impostor e para o contato verdadeiro: ela nao entrega ninguem. */
#define SE_PAPO 8

const char *se_nome_contato(int c);   /* "mae", "irmao", "amiga"... */

/* Contatos na partida quando o jogador deixa no automatico. */
int se_contatos_padrao(Dificuldade d);
/* O que o jogador pediu, dentro da faixa (0 ou menos = automatico). */
int se_contatos_validar(long long pedido, Dificuldade d);

/* ------------------------------ VITIMA ------------------------------ */

/* Nas funcoes abaixo, um contato e a POSICAO dele no celular (0 a qtd-1);
   se_vitima_contato diz quem e (SeContato). */
typedef struct {
    Dificuldade nivel;                  /* inteligencia do impostor */
    int dialogo;
    int qtd;
    int quem[SE_C_TOTAL];
    int impostor;
    int passo[SE_C_TOTAL];
    int ordem[SE_C_TOTAL][SE_OPCOES];   /* ordem em que as opcoes aparecem */
    int verificacoes, vidas;
    int vazamentosInfo;
    int verificado[SE_C_TOTAL];         /* 0 = nao, 1 = verdadeiro, 2 = impostor */
    int denunciado[SE_C_TOTAL];
    int fim, venceu, motivo;
} SeVitima;

typedef struct {
    int efeito;            /* SeEfeito */
    int tipoResposta;      /* SeTipoResposta */
    int conversaAcabou;
} SeRespostaVitima;

/* 'contatos' = quantos sortear entre todos (ver se_contatos_validar); 0 = a
   partida classica, com os quatro primeiros, na ordem. 'dif' define as
   verificacoes e as vidas; 'nivel', a inteligencia do impostor. */
void se_vitima_iniciar(SeVitima *v, Dificuldade dif, int contatos, Dificuldade nivel, int dialogo);
int se_vitima_contato(const SeVitima *v, int contato);
int se_vitima_total_passos(const SeVitima *v, int contato);
/* Etapa do roteiro em que o contato esta nesse passo (-1 = acabou). */
int se_vitima_etapa(const SeVitima *v, int contato, int passo);
int se_vitima_e_impostor(const SeVitima *v, int contato);
/* Variante "sutil" da mensagem do impostor nessa etapa (niveis altos). */
int se_vitima_sutil(const SeVitima *v, int etapa);
/* Nivel maximo: contato verdadeiro manda uma primeira mensagem estranha (pista falsa). */
int se_vitima_pista_falsa(const SeVitima *v, int contato);
/* 'slot' = indice original da opcao (0..2). Retorna 0 se invalido. */
int se_vitima_responder(SeVitima *v, int contato, int slot, SeRespostaVitima *saida);
/* Retorna 1 = verdadeiro, 2 = impostor, 0 = sem verificacoes/invalido. */
int se_vitima_verificar(SeVitima *v, int contato);
/* Retorna 1 = acertou, 0 = errou (perde vida), -1 = invalido. */
int se_vitima_denunciar(SeVitima *v, int contato);
int se_vitima_efeito(const SeVitima *v, int contato, int passo, int slot);

/* ------------------------------ INVASOR ------------------------------ */
typedef enum { SE_P_PRIMO, SE_P_SUPORTE, SE_P_COLEGA, SE_P_TOTAL } SePersona;

/* Alvos, do mais facil ao mais dificil de enganar: caio, duda, beto, sonia,
   marina, hugo, livia, otavio, cida, renata. Numa partida com n alvos
   entram os n primeiros desta lista, que alterna faceis e dificeis. */
typedef enum {
    SE_A_MARINA, SE_A_CAIO, SE_A_CIDA, SE_A_BETO, SE_A_LIVIA,
    SE_A_RENATA, SE_A_DUDA, SE_A_OTAVIO, SE_A_SONIA, SE_A_HUGO,
    SE_A_TOTAL
} SeAlvo;

#define SE_PASSOS_INVASOR 4       /* no dialogo normal */
#define SE_PASSOS_INVASOR_MAX 6

/* Sinais de alerta (bits) */
#define SE_FL_NUMERO_NOVO  1
#define SE_FL_URGENCIA     2
#define SE_FL_AUTORIDADE   4
#define SE_FL_PEDIDO       8
#define SE_FL_EMOCAO      16
#define SE_FL_SEGREDO     32
#define SE_FL_ESTRANHO    64
#define SE_FL_TOTAL        7

typedef struct {
    Dificuldade nivel;     /* inteligencia do alvo */
    int dialogo;
    int persona, alvo;
    int passo;
    double suspeita;
    int confianca;
    int sinais;
    int ordem[SE_OPCOES];
    int fim, venceu, motivo;
} SeInvasor;

typedef struct {
    int desconfiada;   /* resposta do bot na variante desconfiada */
    double suspeitaAntes, suspeitaDepois;
} SeRespostaInvasor;

const char *se_nome_persona(int p);   /* "primo", "suporte", "colega" */
const char *se_nome_sinal(int bit);   /* indice 0..6 -> "numero_novo"... */
const char *se_nome_alvo(int a);      /* "marina", "caio"... */
/* 0 (acredita em tudo) a 100 (confere tudo): quanto mais alto, mais cada
   mensagem aumenta a suspeita. */
int se_alvo_resistencia(int a);
/* Hard e Ultra Hard: o jogador nao escolhe o alvo, ele e sorteado. */
int se_sorteia_alvo(Dificuldade d);

void se_invasor_iniciar(SeInvasor *s, Dificuldade nivel, int persona, int alvo, int dialogo);
int se_invasor_total_passos(const SeInvasor *s);
/* Etapa do roteiro nesse passo (-1 = acabou). */
int se_invasor_etapa(const SeInvasor *s, int passo);
int se_invasor_responder(SeInvasor *s, int slot, SeRespostaInvasor *saida);
double se_invasor_limite_desconfianca(void);

#endif /* ENGSOCIAL_H */
