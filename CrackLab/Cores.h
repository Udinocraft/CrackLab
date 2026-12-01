#ifndef CORES_H
#define CORES_H

#include <stddef.h>

/*
 * Cores.h
 * ---------------------------------------------------------
 * Codigos ANSI de cor usados em todo o CrackLab.
 * Tema: VITIMA = verde (defesa), CRACKER = vermelho (ataque),
 * menu/neutro = ciano, avisos = amarelo, destaque = magenta/branco.
 *
 * cores_iniciar() deve ser chamado uma vez no inicio do main():
 * no Windows ela liga o suporte a sequencias ANSI no console
 * (sem isso o CMD/PowerShell antigos imprimem os codigos como
 * texto em vez de colorir). No Linux/macOS ela nao faz nada.
 * ---------------------------------------------------------
 */

void cores_iniciar(void);

/* Monta, em 'buf', a string "cor + msg + reset" para ser usada como
 * formato de printf (msg normalmente vem de T(...), que pode conter
 * %d/%s). Nao da pra "colar" uma macro de cor direto num T(...) como
 * se fossem literais (T() e uma chamada de funcao, nao um literal),
 * entao todo lugar que quer colorir uma mensagem traduzida passa por
 * aqui primeiro. Retorna o proprio buf, para poder usar inline:
 *   char fmt[256];
 *   printf(corfmt(fmt, sizeof(fmt), COR_VITIMA, T(M_CLOCK)), restante, rotulo);
 */
const char *corfmt(char *buf, size_t tam, const char *cor, const char *msg);

#define COR_RESET     "\x1b[0m"
#define COR_NEGRITO   "\x1b[1m"

/* Tema VITIMA (defesa) -> tons de verde */
#define COR_VITIMA        "\x1b[1;32m"
#define COR_VITIMA_CLARO  "\x1b[0;32m"
#define COR_VITIMA_FUNDO  "\x1b[1;42;30m"

/* Tema CRACKER (ataque) -> tons de vermelho */
#define COR_CRACKER       "\x1b[1;31m"
#define COR_CRACKER_CLARO "\x1b[0;31m"
#define COR_CRACKER_FUNDO "\x1b[1;41;37m"

/* Neutro / menu principal -> ciano, combina com os dois times */
#define COR_MENU      "\x1b[1;36m"
#define COR_TITULO    "\x1b[1;97m"
#define COR_OPCAO     "\x1b[0;36m"

/* Avisos, destaques e forca de senha */
#define COR_AVISO     "\x1b[1;33m"
#define COR_OURO      "\x1b[1;33m"
#define COR_CINZA     "\x1b[0;90m"
#define COR_FRACA     "\x1b[1;31m"
#define COR_MEDIA     "\x1b[1;33m"
#define COR_FORTE     "\x1b[1;32m"

#endif /* CORES_H */