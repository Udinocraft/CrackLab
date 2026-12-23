#ifndef HASH_H
#define HASH_H

#include <stddef.h>
#include <stdint.h>

/*
 * Hash.h
 * ---------------------------------------------------------
 * Hash de senhas do CrackLab: Argon2id (RFC 9106), vencedor da
 * Password Hashing Competition. Substitui o SHA-256.
 *
 * Por que Argon2id e melhor que SHA-256 para senhas:
 *  - e LENTO de proposito (parametro t = numero de passadas);
 *  - usa MEMORIA (parametro m), o que torna GPUs/ASICs caros;
 *  - usa SALT aleatorio por senha: duas pessoas com a mesma
 *    senha tem hashes diferentes e tabelas pre-calculadas
 *    (rainbow tables) deixam de funcionar.
 *
 * Os parametros do jogo (t=2, m=1 MiB, p=1) sao "leves" para a
 * partida durar segundos. Em producao a OWASP recomenda no
 * minimo m=19 MiB, t=2, p=1 - o jogo mostra a estimativa com
 * esses valores tambem.
 *
 * Implementacao: biblioteca de referencia do Argon2
 * (third_party/argon2, CC0 / Apache-2.0).
 * ---------------------------------------------------------
 */

#define HASH_TAM 32
#define SALT_TAM 16
#define HASH_CODIFICADO_TAM 128

#define ARGON2_JOGO_T 2u
#define ARGON2_JOGO_M 1024u      /* KiB */
#define ARGON2_JOGO_P 1u

#define ARGON2_PROD_T 2u
#define ARGON2_PROD_M 19456u     /* KiB (19 MiB, minimo OWASP) */

typedef struct {
    unsigned char salt[SALT_TAM];
    unsigned char hash[HASH_TAM];
    uint32_t t_custo;
    uint32_t m_custo;
    uint32_t paralelismo;
    char codificado[HASH_CODIFICADO_TAM]; /* $argon2id$v=19$m=...,t=...,p=...$salt$hash */
} HashSenha;

/* Cria o hash Argon2id de 'senha' com salt aleatorio novo. Retorna 0 se
   deu certo e -1 se faltou salt seguro ou memoria (ai nao ha hash). */
int hash_criar(const char *senha, HashSenha *saida);

/* Calcula o Argon2id de 'candidato' com o MESMO salt/parametros de
   'alvo' e compara (tempo constante). Retorna 1 se bater. */
int hash_verificar(const char *candidato, size_t tamanho, const HashSenha *alvo);

/* Apaga uma senha da memoria de forma que o compilador nao remova. */
void hash_apagar(void *p, size_t n);

#endif /* HASH_H */
