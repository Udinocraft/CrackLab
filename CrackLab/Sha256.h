#ifndef SHA256_H
#define SHA256_H

/*
 * Sha256.h
 * ---------------------------------------------------------
 * SHA-256 (FIPS 180-4) implementado do zero. NAO e mais usado
 * para guardar senhas (agora e Argon2id, ver Hash.h): fica aqui
 * so como referencia de comparacao. O jogo mede quantos SHA-256
 * por segundo esta maquina calcula e mostra ao jogador quanto
 * mais rapido o mesmo ataque seria se a senha estivesse com um
 * hash "rapido" em vez de um hash de senha lento e com memoria.
 * ---------------------------------------------------------
 */

#define SHA256_TAM 32

void sha256(const void *dados, unsigned long tamanho, unsigned char saida[SHA256_TAM]);

/* Mede SHA-256 por segundo (1 thread). Demora ~0.1 s. */
double sha256_medir_taxa(void);

#endif /* SHA256_H */
