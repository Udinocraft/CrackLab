# 🔎 CrackLab 3.0 — Relatório da Auditoria

> O que a auditoria encontrou no servidor em C e na interface, como cada problema foi reproduzido, corrigido e testado, e o que continua limitado.
>
> **Versão:** 3.0 · **Idioma:** Português (Brasil) · **Outros relatórios:** [Código](Codigo.md) · [HTTP](HTTP.md) · [Vercel](Vercel.md) · [Claude Code](Claude-Code.md) · [Inspirações](Inspiracoes.md)

---

## 📑 Índice

1. [Resumo](#1-resumo)
2. [Como foi feita](#2-como-foi-feita)
3. [Os 16 problemas](#3-os-16-problemas)
4. [Outros problemas encontrados](#4-outros-problemas-encontrados)
5. [Alterações por arquivo](#5-alterações-por-arquivo)
6. [Testes](#6-testes)
7. [Interface, API e hospedagem](#7-interface-api-e-hospedagem)
8. [O que continua limitado](#8-o-que-continua-limitado)
9. [Recomendações](#9-recomendações)

---

## 1. Resumo

A auditoria partiu de uma lista de 16 problemas que o autor levantou analisando o servidor com o Ghidra. Todos foram confirmados no código original e corrigidos nele. No caminho apareceram mais quatro, também corrigidos. Um deles era grave: no modo DoS, o bot defensor escrevia fora dos limites de um vetor.

| Item | Resultado |
|---|---|
| Problemas da lista | 16 de 16 confirmados, corrigidos e medidos de novo |
| Problemas a mais | 4 encontrados e corrigidos |
| Testes automáticos | De 13 para 54 |
| O que não mudou | Arquitetura, bibliotecas, visual, parâmetros do Argon2id e configuração da Vercel e do Render |
| O que o jogador nota | Senhas em qualquer alfabeto avaliadas direito, aviso de senha comum, avisos de erro no meio da partida |

---

## 2. Como foi feita

| Passo | O que foi feito |
|---|---|
| 1. Reproduzir | Um roteiro para cada problema, rodado contra o servidor original |
| 2. Escrever o teste | Um teste automático que falha no original |
| 3. Corrigir | No código-fonte original, com a menor mudança que resolve a causa |
| 4. Medir de novo | O mesmo roteiro do passo 1, contra o servidor corrigido |
| 5. Procurar estragos | Suíte completa, os cinco modos jogados no navegador, carga, analisadores de memória e de threads, entradas aleatórias |

As medidas abaixo são de um container Linux com 4 núcleos. Os tempos mudam de uma máquina para outra; os comportamentos, não.

---

## 3. Os 16 problemas

### 3.1 Antes e depois

| # | Gravidade | Problema | Original | Corrigido |
|---:|:---:|---|---|---|
| 1 | Alta | A API dizia quem era o impostor | Identificado em 200 de 200 partidas | 0 de 200 |
| 2 | Alta | Partida em uso era apagada | A 1ª partida, usada segundos antes, responde `404` | Continua respondendo; quem chega com tudo cheio recebe `503 lotado` |
| 3 | Alta | Clientes lentos prendiam as 64 vagas | 64 presos depois de 35 s; jogador normal: 0 respostas, 35 recusas | Todos soltos em 10,1 s; jogador normal: 26 respostas, 9 recusas |
| 4 | Alta | Alfabetos fora do ASCII mal avaliados | Frase russa de 24 letras: 9,6 bits, fraca | 153,8 bits, forte |
| 5 | Média | Envio sem prazo | 8 threads presas durante os 75 s medidos | Soltas em 30,2 s |
| 6 | Média | Senhas comuns passavam por fortes | `P@ssw0rd123!`: 65,7 bits, forte | 24,1 bits, fraca, com aviso |
| 7 | Média | Argon2id calculado duas vezes | 2 derivações, 1,90 ms | 1 derivação, 1,24 ms |
| 8 | Média | Hash calculado com a trava fechada | Consulta leve durante 24 clientes criando hashes: 63,8 ms | 13,6 ms |
| 9 | Média | A senha ficava na memória | Encontrada em 5 de 5 situações | Em nenhuma |
| 10 | Média | `rand()` quando o sorteio seguro falhava | O jogo seguia com salts previsíveis | A partida é recusada com `500` |
| 11 | Baixa | `/dev/urandom` aberto a cada sorteio | 949 aberturas em 10 partidas do Administrador | Nenhuma |
| 12 | Baixa | Emoji escapado virava texto inválido | `\uD83D\uDE00` virava 6 bytes inválidos | 😀 |
| 13 | Baixa | Nome cortado no meio de um caractere | Nome japonês de 40 letras voltava com 21 | 40 de 40 |
| 14 | Baixa | Histórico sem limite | Um arquivo só, sempre crescendo | Troca em 1 MiB; 22.468 de 22.468 partidas guardadas |
| 15 | Baixa | Vaga perdida quando faltava memória | Depois de 64 falhas, `503` para sempre | Volta a atender |
| 16 | Baixa | Porta `80abc` lida como 80 | Aceita | Recusada, com mensagem |

### 3.2 Problemas de gravidade alta

**1. Impostor visível na resposta da API** — `Api.c`, `base_conversa`

- **Causa:** cada fala ia para o navegador com a chave interna do texto, e a do impostor começa com `se.v.imp`. Bastava abrir a aba Rede. Além disso, o `slot` de cada opção era o número interno dela, igual em todas as partidas.
- **Correção:** a API manda um código neutro (`se.c.7600bde7`), e os 16 arquivos de idioma usam os mesmos códigos. O `slot` passou a ser só a posição na tela, que o servidor sorteia. A identidade fica no servidor até a partida acabar ou o jogador gastar uma verificação naquele contato.
- **Teste:** `test_engsocial.py`.

**2. Partida em uso apagada** — `Api.c`, `sessao_nova`

- **Causa:** eram 512 vagas. Sem vaga livre, saía a partida usada há mais tempo, mesmo que o jogador estivesse no meio dela.
- **Correção:** 4.096 vagas. Sem vaga livre, sai a mais antiga entre as que já acabaram ou, se não houver, entre as paradas há mais de 5 minutos. Se todas estiverem em uso, ninguém perde a sua: quem chega recebe `503 lotado`, e a tela pede para esperar.
- **Teste:** `teste_api.c`, que enche a tabela e avança o relógio.

**3. Clientes lentos prendendo as conexões** — `Http.c`, `atender`

- **Causa:** o limite de 10 s (`SO_RCVTIMEO`) valia para cada leitura. Um byte a cada poucos segundos o renovava para sempre.
- **Correção:** um prazo total de 10 s para o pedido inteiro, com sockets que não bloqueiam e `poll()`. Quem estoura recebe `408 tempo` e devolve a vaga. O limite de 64 conexões continua.
- **Teste:** `teste_http.c` e `test_falhas.py`.

**4. Caracteres internacionais** — `ForcaBruta.c`, `fb_analisar`

- **Causa:** os caracteres fora do ASCII entravam no comprimento, mas não na conta de caracteres diferentes. Uma frase em russo parecia ter só os espaços, e era tratada como repetição.
- **Correção:** a análise passou a trabalhar com caracteres Unicode. Conta certo os diferentes, junta o que o jogador vê como um só (letra com acento separado, família de emojis, bandeira) e reconhece sequências e linhas de teclado em russo, árabe, japonês e coreano. Senhas só em ASCII continuam com a mesma avaliação, fora as comuns: em 3 milhões de senhas comparadas, nenhuma outra mudou.
- **Teste:** `teste_senha.c`.

| Senha de exemplo | Original | Corrigido |
|---|---|---|
| Frase russa, 24 letras | 9,6 bits, fraca | 153,8 bits, forte |
| Frase japonesa, 14 letras | 3,8 bits, fraca | 154,7 bits, forte |
| Frase árabe, 23 letras | 9,6 bits, fraca | 116,0 bits, forte |
| Frase chinesa, 9 letras | 3,2 bits, fraca | 98,9 bits, forte |
| Frase coreana, 11 letras | 3,5 bits, fraca | 120,9 bits, forte |
| Uma palavra russa, 9 letras | 3,2 bits, fraca | 42,3 bits, média |
| Linha do teclado russo, 10 letras | 3,3 bits, fraca | 4,7 bits, fraca |
| Frase em português, 21 letras | 123,5 bits, forte | 123,5 bits, forte |

### 3.3 Problemas de gravidade média

**5. Envio sem prazo** — `Http.c`, `enviar_tudo`

- **Causa:** `send()` esperava para sempre um cliente que não lia a resposta, com a thread presa.
- **Correção:** 30 s para cada parte da resposta (cabeçalho e corpo). Envio parcial continua de onde parou, `EINTR` tenta de novo e `send()` que devolve 0 encerra, em vez de repetir sem fim.
- **Teste:** `teste_http.c`, que troca `send()`, `recv()` e o relógio por versões controladas.

**6. Senhas comuns** — `ForcaBruta.c`, `fb_analisar`

- **Causa:** só tamanho, variedade e alguns padrões contavam. `P@ssw0rd123!` tem os quatro tipos de caractere e passava por forte.
- **Correção:** lista com as 122 senhas mais usadas, incluindo as dos idiomas do jogo. Ela reconhece maiúsculas, acentos, trocas (`@` por `a`, `0` por `o`), repetição e enfeites em volta. A tela mostra a etiqueta "senha comum".
- **Teste:** `teste_senha.c` e `test_interface.py`.

| Senha | Original | Corrigido |
|---|---|---|
| `Password2024!` | 85,4 bits, forte | 29,9 bits, fraca |
| `Flamengo@2024` | 85,4 bits, forte | 29,9 bits, fraca |
| `Senha@123456` | 46,0 bits, média | 24,1 bits, fraca |
| `Trustno1Trustno1` | 95,3 bits, forte | 13,3 bits, fraca |
| `correct horse battery` | 123,5 bits, forte | 123,5 bits, forte |

**7. Argon2id calculado duas vezes** — `Hash.c`, `hash_criar`

- **Causa:** uma chamada gerava os bytes e outra, com os mesmos dados, gerava o texto `$argon2id$…`.
- **Correção:** uma chamada só (`argon2_hash`) devolve os dois formatos.
- **Teste:** `teste_hash.c` conta as derivações, confere os dois formatos entre si e verifica senha certa e errada.

**8. Hash com a trava fechada** — `Api.c`, `rota_fb_vitima_enviar` e `rota_fb_invasor_iniciar`

- **Causa:** o Argon2id era calculado com a trava global fechada, e todas as outras partidas esperavam.
- **Correção:** a rota reserva a partida com a trava, calcula sem ela e volta a fechá-la só para gravar. O mesmo vale para a partida do Administrador, que é decidida inteira numa chamada.
- **Teste:** `teste_api.c` prova que nenhum hash é calculado com a trava fechada, e o ThreadSanitizer não acusou nenhuma condição de corrida.

**9. Senhas na memória** — `Http.c`, `atender`

- **Causa:** o buffer com o pedido, senha incluída, era devolvido ao sistema sem ser apagado.
- **Correção:** o buffer e todas as cópias da senha são sobrescritos com `hash_apagar`, que o compilador não pode remover, em todos os caminhos: resposta normal, erro, JSON quebrado e pedido abandonado no meio.
- **Teste:** `test_memoria.py` procura a senha na memória do servidor em funcionamento.

**10. Sorteio inseguro em caso de falha** — `Aleatorio.c`, `aleatorio_bytes`

- **Causa:** se `/dev/urandom` falhasse, `rand()` assumia o lugar, com o relógio em segundos como semente. Quem soubesse a hora conseguiria repetir os mesmos salts e ids.
- **Correção:** só `getentropy()`, sem reserva. Se falhar no início, o servidor não sobe; durante o jogo, a partida nova é recusada com `500` e o servidor continua no ar.
- **Teste:** `teste_aleatorio.c` e `test_falhas.py`, que simulam a falha.

### 3.4 Problemas de gravidade baixa

**11. `/dev/urandom` aberto a cada sorteio** — `Aleatorio.c`

- **Causa:** cada número aleatório abria, lia e fechava o arquivo.
- **Correção:** `getentropy()` não abre arquivo nenhum. O gerador seguro do sistema continua sendo a fonte.
- **Teste:** `teste_aleatorio.c`.

**12. Emojis escapados** — `Json.c`, `ler_string`

- **Causa:** o JSON escreve caracteres fora do plano básico em dois pedaços (`\uD83D\uDE00`), e cada um era convertido sozinho.
- **Correção:** os dois pedaços formam um caractere. Um pedaço sozinho, que não é texto válido, vira `U+FFFD`.
- **Teste:** `teste_json.c` e `test_texto.py`.

**13. Corte no meio de um caractere** — `Json.c`, `ler_string`

- **Causa:** o texto longo era cortado por bytes, e o nome guardava só 63.
- **Correção:** o corte acontece entre caracteres, e o nome guarda 40 letras de qualquer alfabeto, o limite da tela.
- **Teste:** `teste_json.c` e `test_texto.py`.

**14. Histórico sem limite** — `Placar.c`, `placar_registrar`

- **Causa:** o arquivo só crescia.
- **Correção:** ao chegar a 1 MiB, vira `cracklab_historico.1.txt` e outro começa. Se a troca falhar, o servidor segue no mesmo arquivo, sem perder partidas.
- **Teste:** `test_placar.py`.

**15. Contador de conexões** — `Http.c`, `http_servir`

- **Causa:** se o `malloc` do descritor falhasse, a conexão fechava sem devolver a vaga.
- **Correção:** esse `malloc` deixou de existir, e todo fim de conexão passa pela mesma função, que fecha e devolve a vaga.
- **Teste:** `teste_http.c` e `test_falhas.py`, com falhas de memória e de criação de threads.

**16. Porta** — `Servidor.c`, `main`

- **Causa:** `atoi()` lê os dígitos do começo e ignora o resto.
- **Correção:** só dígitos, de 1 a 65535. `80abc`, `80 1`, ` 80` e `+80` são recusados com uma mensagem. `--porta` continua valendo mais que `PORT`.
- **Teste:** `test_porta.py`.

---

## 4. Outros problemas encontrados

| Problema | Onde | Original | Corrigido |
|---|---|---|---|
| **Escrita fora do vetor.** O bot defensor do DoS montava uma lista de até 10 defesas num vetor de 6 | `DosSim.c`, `bot_defende` | Até 16 bytes escritos fora do vetor, na pilha. Com o GCC não aparecia. Com o Clang, mudava a dificuldade ou, com a proteção de pilha ligada, derrubava o servidor | Vetor do tamanho certo. O equilíbrio é o mesmo que o GCC dava: o jogador vence cerca de 92%, 35%, 3% e 0% das vezes, do Easy ao Ultra Hard, com jogadas ao acaso |
| O aviso de servidor ocupado quase nunca chegava: a conexão era cortada antes | `Http.c`, `http_servir` | Cerca de 3 de 300 clientes recebiam o `503` | 300 de 300 |
| Sem descritores livres, o servidor repetia o `accept` sem parar | `Http.c`, `http_servir` | Um núcleo inteiro ocupado e 48,5 MB de log por segundo | Praticamente zero dos dois |
| Se uma ação falhasse no meio da partida, a tela travava sem aviso | `web/js/modos/*.js` | 13 de 13 ações testadas | A tela destrava e mostra o motivo nas 13 |

---

## 5. Alterações por arquivo

| Arquivo | O que mudou | Itens |
|---|---|---|
| `Api.c`, `Api.h` | Códigos neutros, `slot` pela posição, 4.096 vagas com regra de reaproveitamento, trabalho pesado fora da trava, recusa sem sorteio seguro, cópias da senha apagadas | 1, 2, 8, 9, 10 |
| `Http.c` | Prazos totais, envio com limite, vagas sempre devolvidas, buffer apagado, `503` entregue, pausa sem descritores | 3, 5, 9, 15 |
| `ForcaBruta.c`, `.h` | Análise em Unicode, senhas comuns, padrões em outros alfabetos | 4, 6 |
| `Hash.c`, `.h` | Uma derivação, erro sem salt seguro | 7, 10 |
| `Aleatorio.c`, `.h` | Só `getentropy()` | 10, 11 |
| `Json.c`, `.h` | Emojis escapados, corte entre caracteres | 12, 13 |
| `Utf8.c`, `.h` (novos) | Leitura e escrita de UTF-8, usadas pelo JSON e pela análise de senha | 4, 12, 13 |
| `Placar.c`, `.h` | Troca de arquivo em 1 MiB, nome com espaço para 40 letras | 13, 14 |
| `Servidor.c` | Porta estrita, conferência do gerador aleatório ao iniciar | 10, 16 |
| `DosSim.c` | Tamanho do vetor do bot defensor | extra |
| `CMakeLists.txt`, `.gitignore` | `Utf8.c` na compilação; arquivos de histórico fora do Git | 4, 14 |
| `web/i18n/*.json` (16) | Falas com códigos no lugar das chaves internas, sem mudar nenhum texto; três textos novos: senha comum, servidor cheio, partida que não existe mais | 1, 2, 6 |
| `web/js/i18n.js` | Entende também as chaves de um servidor anterior | 1 |
| `web/js/app.js` | Avisos de erro no meio da partida | 2, extra |
| `web/js/modos/{forca,sqli,dos,social}.js` | A tela destrava quando uma ação falha; etiqueta de senha comum | 6, extra |
| `tests/` | 41 testes novos, em Python e em C | todos |

Não mudaram: `EngSocial.c`, `SqlSim.c`, `AdminSim.c`, `Sha256.c`, `Config.c`, a biblioteca Argon2, o HTML, o CSS, o `Dockerfile`, o `render.yaml` e o `vercel.json`.

---

## 6. Testes

| Verificação | Resultado |
|---|---|
| Suíte completa (`python3 -m unittest discover -s CrackLab/tests`) | 54 testes, todos passam |
| Os testes novos contra o código original | Cada um dos 16 problemas faz pelo menos um teste falhar |
| Repetição, para achar falhas intermitentes | Testes em C: 15 vezes cada. Testes de API com sorteio: 8 vezes cada. Nenhuma falha |
| Carga: 30 clientes jogando partidas inteiras de todos os modos, 8 s | Original: 4.008 pedidos por segundo, com respostas em texto inválido. Corrigido: 6.808 por segundo, nenhuma resposta inesperada, uma linha no histórico para cada partida |
| AddressSanitizer, UBSan e LeakSanitizer sob carga | 32.585 pedidos, 4.843 partidas: nenhum erro, nenhum vazamento |
| ThreadSanitizer sob carga | 24.760 pedidos, 3.582 partidas: nenhuma condição de corrida |
| Valgrind sob carga | 5.696 pedidos, 825 partidas: nenhum erro, 0 bytes perdidos |
| Entradas aleatórias, com os analisadores ligados | 152.840 textos e senhas, 205.947 chamadas à API e 92.590 pedidos HTTP malformados: nenhum erro de memória |
| Falhas simuladas | `malloc`, `getentropy`, `pthread_create` e falta de descritores: o servidor recusa o pedido e continua no ar |
| Navegador (Chromium) | 84 partidas dos cinco modos, dos dois lados, em português, árabe, japonês e russo: todas terminam, sem erro no console e sem código cru na tela |
| `Sha256.c` | Lido por inteiro e comparado com o do Python: 0 a 300 bytes e 1 milhão de bytes |

---

## 7. Interface, API e hospedagem

A imagem do `Dockerfile` foi montada e rodada com os limites do plano gratuito do Render (0,1 CPU e 512 MB), atrás de um servidor local que aplica o `vercel.json`. Os cinco modos funcionaram.

| Jogadores ao mesmo tempo, com esses limites | Original | Corrigido |
|---|---|---|
| 20, criando senhas | Resposta em 299 ms (mediana) | 101 ms |
| 60, criando senhas | 1.000 ms | 401 ms |

Nenhum pedido legítimo foi cortado pelo prazo de 10 s, e o servidor terminou o teste com 39 MB em uso.

| Verificação | Resultado |
|---|---|
| CORS | O navegador só fala com o domínio da Vercel, então não há CORS. O servidor em C não manda nenhum cabeçalho que libere outros sites; a Vercel libera só os arquivos da interface, que já são públicos |
| Outro site tentando usar a API | Consulta prévia (`OPTIONS`): `405`. Formulário ou texto simples: `415` |
| `Host` | Conferido no modo local (`403`); livre no modo público, onde o domínio vem do proxy |
| HTTPS | Vem da Vercel e do Render. O `vercel.json` chama o Render por `https://`, e a interface só usa endereços relativos |
| Disco | No modo público nada é gravado, e o programa roda sem permissão de escrita |
| Site no ar em 23/12/2026, antes do merge | Página e API respondem por HTTPS, e as proteções contra outros sites funcionam ([detalhes](Vercel.md#10-verificação-em-produção)) |
| Site no ar em 30/12/2026, com as correções | Interface igual à da `main`, falas em código e 7 partidas jogadas até o fim nos cinco modos, sem erros ([detalhes](Vercel.md#10-verificação-em-produção)) |

**Versões misturadas durante a publicação:** a Vercel fica pronta minutos antes do Render. A interface nova com o servidor anterior funciona nos cinco modos. O contrário só acontece numa página aberta antes da publicação: a engenharia social e as conversas do Administrador mostram códigos no lugar das falas até a pessoa recarregar. Para desfazer a publicação, volte as duas partes juntas ([detalhes](Vercel.md#8-fluxo-de-publicação)).

---

## 8. O que continua limitado

| Ponto | Situação |
|---|---|
| Argon2id com 1 MiB | Mantido de propósito. Com os 19 MiB de produção, 64 pedidos ao mesmo tempo usariam cerca de 1,2 GB, mais que o dobro da memória do plano gratuito |
| Sem HTTPS próprio | O servidor depende do proxy da hospedagem |
| Muitas partidas ao mesmo tempo | Quem abrir 4.096 partidas de uma vez ainda impede novas por até 5 minutos. O que não acontece mais é derrubar as dos outros |
| Clientes lentos insistentes | Perdem a vaga em 10 s, mas podem conectar de novo. Falta um limite por endereço |
| Impostor | Os códigos tiram a resposta da rede, mas o código é aberto e dá para recalculá-los. O texto e o jeito de responder continuam dando pistas, e isso faz parte do jogo |
| Senhas comuns | 122 senhas, 11 fora do alfabeto latino |
| Letras acentuadas e alfabetos sem maiúsculas | Contam como "símbolos" nas etiquetas da tela |
| Cabeçalho `Content-Length` | Letras depois do número são ignoradas (`12abc` vale 12). Não causa dano, porque cada conexão atende um pedido só |
| macOS | Ainda não testado |
| Traduções dos três textos novos | Feitas com IA, sem revisão de falantes nativos |

Dois pontos que estavam em aberto agora têm teste: as falhas simuladas de `malloc` e `getentropy`, e o `Sha256.c`, lido por inteiro.

---

## 9. Recomendações

1. **Limite por endereço.** É a proteção que falta contra quem abre muitas conexões ou partidas. O lugar mais simples é a Vercel, que vê o endereço de cada visitante; o servidor em C só vê o do proxy. Como o endereço do Render é público, o servidor também precisaria recusar quem não vem pela Vercel, por exemplo com um segredo num cabeçalho.
2. **Testes automáticos no GitHub.** A suíte leva menos de um minuto e poderia conferir cada pull request antes do merge.
3. **Revisão das traduções** por falantes nativos, começando por "senha comum", "servidor cheio" e "partida que não existe mais".
4. **Compilar com o Clang de vez em quando.** A escrita fora do vetor só aparecia com ele.
5. **Testar no macOS** antes de anunciar suporte: `getentropy()` existe lá, mas ninguém rodou.
6. **Jogar no site depois do merge.** ✅ Feito: as correções entraram na `main` em 23/12/2026 ([Udinocraft/CrackLab#9](https://github.com/Udinocraft/CrackLab/pull/9)) e, em 30/12/2026, a engenharia social foi jogada até o fim no site, nos dois lados. É o modo em que a interface e o servidor precisam estar na mesma versão.
