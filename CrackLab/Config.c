/*
 * Config.c - dificuldade (Easy / Ok / Hard / Ultra Hard). Ver Config.h.
 */
#include "Config.h"

static volatile Dificuldade g_dificuldade = DIF_EASY;

static const int TEMPOS[DIF_TOTAL] = { 60, 30, 10, 3 };
static const char *const NOMES[DIF_TOTAL] = { "Easy", "Ok", "Hard", "Ultra Hard" };

Dificuldade config_validar(int valor) {
    return (valor >= 0 && valor < DIF_TOTAL) ? (Dificuldade)valor : DIF_EASY;
}

void config_definir_dificuldade(Dificuldade d) {
    if (d >= 0 && d < DIF_TOTAL) g_dificuldade = d;
}

Dificuldade config_dificuldade(void) { return g_dificuldade; }

int config_tempo_de(Dificuldade d) {
    return (d >= 0 && d < DIF_TOTAL) ? TEMPOS[d] : TEMPOS[DIF_EASY];
}

int config_tempo_segundos(void) { return config_tempo_de(g_dificuldade); }

const char *config_nome(Dificuldade d) {
    return (d >= 0 && d < DIF_TOTAL) ? NOMES[d] : "?";
}

int config_mostrar_indicador_forca(Dificuldade d) {
    return d == DIF_EASY || d == DIF_OK;
}
