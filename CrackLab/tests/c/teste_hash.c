/* Hash da senha: uma derivacao so, formatos coerentes e recusa sem salt (Hash.c). */
#include "argon2.h"

#include <stdio.h>
#include <string.h>

/* conta quantas vezes o Hash.c pede uma derivacao ao Argon2 */
static int g_derivacoes, g_semSorteio;
static int conta_hash(uint32_t t, uint32_t m, uint32_t p, const void *s, size_t ns, const void *sal, size_t nsal, void *h,
                      size_t nh, char *c, size_t nc, argon2_type tipo, uint32_t versao) {
    g_derivacoes++;
    return argon2_hash(t, m, p, s, ns, sal, nsal, h, nh, c, nc, tipo, versao);
}
static int conta_raw(uint32_t t, uint32_t m, uint32_t p, const void *s, size_t ns, const void *sal, size_t nsal, void *h, size_t nh) {
    g_derivacoes++;
    return argon2id_hash_raw(t, m, p, s, ns, sal, nsal, h, nh);
}
static int conta_encoded(uint32_t t, uint32_t m, uint32_t p, const void *s, size_t ns, const void *sal, size_t nsal, size_t nh,
                         char *c, size_t nc) {
    g_derivacoes++;
    return argon2id_hash_encoded(t, m, p, s, ns, sal, nsal, nh, c, nc);
}
#define argon2_hash conta_hash
#define argon2id_hash_raw conta_raw
#define argon2id_hash_encoded conta_encoded
#define aleatorio_bytes sorteio_teste
#include "Aleatorio.h"
#include "Hash.c"
#undef argon2_hash
#undef argon2id_hash_raw
#undef argon2id_hash_encoded
#undef aleatorio_bytes
#include "teste.h"

int aleatorio_bytes(void *buf, size_t n);
int sorteio_teste(void *buf, size_t n) { return g_semSorteio ? -1 : aleatorio_bytes(buf, n); }

static void testar_senha(const char *senha) {
    HashSenha h, outro;
    size_t n = strlen(senha);
    g_derivacoes = 0;
    CONFERE(hash_criar(senha, &h) == 0);
    CONFERE(g_derivacoes == 1);

    /* o texto $argon2id$... e o hash cru sao do mesmo calculo, iguais aos da biblioteca com o mesmo salt */
    char texto[HASH_CODIFICADO_TAM];
    unsigned char cru[HASH_TAM];
    CONFERE(argon2id_hash_encoded(2, 1024, 1, senha, n, h.salt, SALT_TAM, HASH_TAM, texto, sizeof(texto)) == ARGON2_OK);
    CONFERE(argon2id_hash_raw(2, 1024, 1, senha, n, h.salt, SALT_TAM, cru, HASH_TAM) == ARGON2_OK);
    CONFERE(strcmp(h.codificado, texto) == 0);
    CONFERE(memcmp(h.hash, cru, HASH_TAM) == 0);
    CONFERE(strncmp(h.codificado, "$argon2id$v=19$m=1024,t=2,p=1$", 30) == 0);

    /* as verificacoes que ja existiam continuam valendo */
    CONFERE(argon2id_verify(h.codificado, senha, n) == ARGON2_OK);
    CONFERE(argon2id_verify(h.codificado, "errada", 6) == ARGON2_VERIFY_MISMATCH);
    CONFERE(hash_verificar(senha, n, &h) == 1);
    CONFERE(hash_verificar("errada", 6, &h) == 0);

    CONFERE(hash_criar(senha, &outro) == 0 && memcmp(h.salt, outro.salt, SALT_TAM) != 0);
}

int main(void) {
    static char comprida[512];
    memset(comprida, 'z', sizeof(comprida) - 1);
    testar_senha("correct horse battery");
    testar_senha("");
    testar_senha("Дождь 雨 🌧");
    testar_senha(comprida);

    /* sem salt seguro nao ha hash: devolve erro e nada que pareca valido */
    HashSenha h;
    g_semSorteio = 1;
    g_derivacoes = 0;
    CONFERE(hash_criar("senha", &h) != 0);
    CONFERE(g_derivacoes == 0 && h.codificado[0] == '\0');
    return g_falhas != 0;
}
