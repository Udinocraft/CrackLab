/*
 * Hash.c - Argon2id para as senhas do jogo. Ver Hash.h.
 */
#include "Hash.h"
#include "Aleatorio.h"
#include "argon2.h"

#include <string.h>

void hash_apagar(void *p, size_t n) {
    volatile unsigned char *v = (volatile unsigned char *)p;
    while (n--) *v++ = 0;
}

int hash_criar(const char *senha, HashSenha *saida) {
    memset(saida, 0, sizeof(*saida));
    saida->t_custo = ARGON2_JOGO_T;
    saida->m_custo = ARGON2_JOGO_M;
    saida->paralelismo = ARGON2_JOGO_P;
    aleatorio_bytes(saida->salt, SALT_TAM);

    size_t len = strlen(senha);
    int r = argon2id_hash_raw(saida->t_custo, saida->m_custo, saida->paralelismo,
                              senha, len, saida->salt, SALT_TAM, saida->hash, HASH_TAM);
    if (r != ARGON2_OK) return -1;

    r = argon2id_hash_encoded(saida->t_custo, saida->m_custo, saida->paralelismo,
                              senha, len, saida->salt, SALT_TAM, HASH_TAM,
                              saida->codificado, sizeof(saida->codificado));
    return r == ARGON2_OK ? 0 : -1;
}

int hash_verificar(const char *candidato, size_t tamanho, const HashSenha *alvo) {
    unsigned char digest[HASH_TAM];
    if (argon2id_hash_raw(alvo->t_custo, alvo->m_custo, alvo->paralelismo,
                          candidato, tamanho, alvo->salt, SALT_TAM, digest, HASH_TAM) != ARGON2_OK)
        return 0;
    unsigned char dif = 0; /* comparacao em tempo constante */
    for (int i = 0; i < HASH_TAM; i++) dif |= (unsigned char)(digest[i] ^ alvo->hash[i]);
    return dif == 0;
}
