/* Escreve o SHA-256 de mensagens de 0 a 300 bytes e de uma de 1.000.000; o Python confere com o hashlib. */
#include <stdio.h>
#include "Sha256.h"

static unsigned char g_mensagem[1000000];

int main(void) {
    for (unsigned long n = 0; n <= 301; n++) {
        unsigned long tam = n <= 300 ? n : sizeof(g_mensagem);
        for (unsigned long i = 0; i < tam; i++) g_mensagem[i] = (unsigned char)(i * 7 + n);
        unsigned char h[SHA256_TAM];
        sha256(g_mensagem, tam, h);
        for (int i = 0; i < SHA256_TAM; i++) printf("%02x", h[i]);
        printf("\n");
    }
    return 0;
}
