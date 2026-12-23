/* Biblioteca para LD_PRELOAD: enquanto existir o arquivo apontado por
   CRACKLAB_SEM_MEMORIA, CRACKLAB_SEM_THREADS ou CRACKLAB_SEM_SORTEIO,
   malloc/calloc/realloc, pthread_create ou getentropy falham no servidor. */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <pthread.h>
#include <stdlib.h>
#include <unistd.h>

static int falhar(const char *variavel) {
    const char *arquivo = getenv(variavel);
    return arquivo && access(arquivo, F_OK) == 0;
}

void *__libc_malloc(size_t n);
void *__libc_calloc(size_t n, size_t t);
void *__libc_realloc(void *p, size_t n);

void *malloc(size_t n) {
    if (falhar("CRACKLAB_SEM_MEMORIA")) { errno = ENOMEM; return NULL; }
    return __libc_malloc(n);
}
void *calloc(size_t n, size_t t) {
    if (falhar("CRACKLAB_SEM_MEMORIA")) { errno = ENOMEM; return NULL; }
    return __libc_calloc(n, t);
}
void *realloc(void *p, size_t n) {
    if (falhar("CRACKLAB_SEM_MEMORIA")) { errno = ENOMEM; return NULL; }
    return __libc_realloc(p, n);
}

int pthread_create(pthread_t *t, const pthread_attr_t *a, void *(*f)(void *), void *arg) {
    if (falhar("CRACKLAB_SEM_THREADS")) return EAGAIN;
    int (*real)(pthread_t *, const pthread_attr_t *, void *(*)(void *), void *);
    *(void **)&real = dlsym(RTLD_NEXT, "pthread_create");
    return real(t, a, f, arg);
}

int getentropy(void *p, size_t n) {
    if (falhar("CRACKLAB_SEM_SORTEIO")) { errno = EIO; return -1; }
    int (*real)(void *, size_t);
    *(void **)&real = dlsym(RTLD_NEXT, "getentropy");
    return real(p, n);
}
