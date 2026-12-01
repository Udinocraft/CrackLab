/*
 * Cores.c
 * ---------------------------------------------------------
 * Implementacao de cores_iniciar(). So existe logica real no
 * Windows (ligar o modo de terminal virtual do console); em
 * Linux/macOS os terminais ja entendem ANSI nativamente.
 * ---------------------------------------------------------
 */

#include "Cores.h"
#include <stdio.h>

const char *corfmt(char *buf, size_t tam, const char *cor, const char *msg) {
    snprintf(buf, tam, "%s%s%s", cor, msg, COR_RESET);
    return buf;
}

#ifdef _WIN32
#include <windows.h>

void cores_iniciar(void) {
    HANDLE saida = GetStdHandle(STD_OUTPUT_HANDLE);
    if (saida == INVALID_HANDLE_VALUE) return;

    DWORD modo = 0;
    if (!GetConsoleMode(saida, &modo)) return;

    modo |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
    SetConsoleMode(saida, modo);
}

#else

void cores_iniciar(void) {
    /* Nada a fazer: terminais Linux/macOS ja suportam ANSI. */
}

#endif
