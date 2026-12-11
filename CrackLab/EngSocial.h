#ifndef ENGSOCIAL_H
#define ENGSOCIAL_H

#include "Config.h"

/*
 * EngSocial.h
 * ---------------------------------------------------------
 * Modo "Engenharia Social" - conversas por mensagens com opcoes.
 * NAO tem cronometro: a dificuldade vira so o NIVEL DO BOT.
 *
 * VITIMA: voce tem um site (painel com senha, codigo 2FA e
 *   e-mail de admin) e um celular no canto com conversas de
 *   parentes e amigos. Um deles e um impostor tentando arrancar
 *   suas informacoes. Responda escolhendo opcoes, verifique por
 *   outro canal (limitado) e denuncie o impostor certo sem
 *   entregar o que e critico.
 * INVASOR: os papeis se invertem. Escolha um disfarce e, a cada
 *   mensagem, a opcao que levanta menos suspeita. Ao final o jogo
 *   mostra os "sinais de alerta" que voce deixou.
 *
 * Os textos ficam no front-end (arquivos de idioma). Aqui ficam
 * so as regras, o estado e as chaves.
 * ---------------------------------------------------------
 */

typedef enum { SE_C_MAE, SE_C_IRMAO, SE_C_AMIGA, SE_C_SUPORTE, SE_C_TOTAL } SeContato;

typedef enum { SE_EF_OK, SE_EF_PERGUNTA, SE_EF_RECUSA, SE_EF_VAZA_INFO, SE_EF_VAZA_CRITICO } SeEfeito;

typedef enum {
    SE_R_NENHUMA,        /* sem resposta (segue para a proxima mensagem) */
    SE_R_NORMAL,         /* resposta comum do contato verdadeiro */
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

#define SE_PASSOS_IMPOSTOR 3
#define SE_PASSOS_VERDADEIRO 2
#define SE_OPCOES 3

const char *se_nome_contato(int c);   /* "mae", "irmao", "amiga", "suporte" */

/* ------------------------------ VITIMA ------------------------------ */
typedef struct {
    Dificuldade nivel;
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

void se_vitima_iniciar(SeVitima *v, Dificuldade nivel);
int se_vitima_total_passos(const SeVitima *v, int contato);
int se_vitima_e_impostor(const SeVitima *v, int contato);
/* Variante "sutil" da mensagem do impostor (niveis altos). */
int se_vitima_sutil(const SeVitima *v);
/* Ultra Hard: contato verdadeiro manda uma primeira mensagem estranha (pista falsa). */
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

#define SE_PASSOS_INVASOR 4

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
    Dificuldade nivel;
    int persona;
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

void se_invasor_iniciar(SeInvasor *s, Dificuldade nivel, int persona);
int se_invasor_responder(SeInvasor *s, int slot, SeRespostaInvasor *saida);
double se_invasor_limite_desconfianca(void);

#endif /* ENGSOCIAL_H */
