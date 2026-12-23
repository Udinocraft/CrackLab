#ifndef API_H
#define API_H

#include "Http.h"

/*
 * Api.h
 * ---------------------------------------------------------
 * Rotas JSON do CrackLab ("/api/..."). Cada partida e uma
 * SESSAO no servidor: o estado do jogo (e os segredos, como a
 * senha do bot ou quem e o impostor) fica no back-end em C; o
 * front-end so recebe o que o jogador pode ver.
 *
 * Os textos nao ficam aqui: o C devolve CHAVES (ex.:
 * "se.i.fim.sucesso") e numeros; a interface traduz. As falas
 * das conversas vao por um codigo neutro ("se.c.1a2b3c4d"),
 * porque a chave delas diria quem e o impostor.
 * ---------------------------------------------------------
 */

/* salvarHistorico: 1 no modo local (grava cracklab_historico.txt),
   0 no modo publico (cada jogador guarda o placar no navegador). */
void api_iniciar(int salvarHistorico);
void api_tratar(const Requisicao *req, Resposta *resp);

#endif /* API_H */
