# 🌐 CrackLab 3.0 — Relatório do Servidor HTTP

> Como o servidor HTTP em C funciona, como usá-lo e como a API JSON está organizada.
>
> **Versão:** 3.0 · **Idioma:** Português (Brasil) · **Outros relatórios:** [Código](Codigo.md) · [Claude Code](Claude-Code.md) · [Vercel](Vercel.md) · [Auditoria](Auditoria.md) · [Inspirações](Inspiracoes.md)

---

## 📑 Índice

1. [Visão geral](#1-visão-geral)
2. [Ciclo de vida de uma conexão](#2-ciclo-de-vida-de-uma-conexão)
3. [Limites](#3-limites)
4. [Roteamento](#4-roteamento)
5. [Arquivos estáticos](#5-arquivos-estáticos)
6. [Cabeçalhos de resposta](#6-cabeçalhos-de-resposta)
7. [Modo local e modo público](#7-modo-local-e-modo-público)
8. [Segurança](#8-segurança)
9. [Executando o servidor](#9-executando-o-servidor)
10. [Referência da API](#10-referência-da-api)
11. [Códigos de status e erros](#11-códigos-de-status-e-erros)
12. [Exemplos com curl](#12-exemplos-com-curl)

---

## 1. Visão geral

O CrackLab tem um servidor **HTTP/1.1 mínimo escrito do zero em C**, em `CrackLab/Http.c` (424 linhas). Ele não usa nenhuma biblioteca de servidor web: só **sockets POSIX** e **pthreads**.

| Característica | Escolha |
|---|---|
| Protocolo | HTTP/1.1, uma requisição por conexão (`Connection: close`) |
| Concorrência | Uma thread separada (*detached*) por conexão |
| Endereço padrão | `127.0.0.1:8080` (só o próprio computador) |
| Conteúdo | Arquivos estáticos de `web/` e API JSON em `/api/...` |
| Formato da API | JSON em UTF-8, gerado e lido por `Json.c` |
| Sistemas | Linux e macOS (POSIX). No Windows, via WSL ou Docker |

Por que escrever o próprio servidor? O projeto é um laboratório de aprendizado em C: o servidor mostra, em poucas centenas de linhas, como funciona o caminho de uma requisição HTTP, do `accept()` até a resposta, com os cuidados de segurança que um servidor real precisa ter.

```mermaid
flowchart LR
    B["Navegador"] -- "GET /, /js/app.js, /i18n/pt-BR.json" --> H["Http.c"]
    B -- "GET/POST /api/..." --> H
    H -- "arquivos" --> W[("pasta web/")]
    H -- "Requisicao → Resposta" --> A["Api.c → simulações"]
```

---

## 2. Ciclo de vida de uma conexão

```mermaid
sequenceDiagram
    participant C as Cliente
    participant L as Laço principal (http_servir)
    participant T as Thread da conexão (atender)
    participant A as API (api_tratar)
    C->>L: conecta (TCP)
    L->>L: accept()
    alt 64 conexões já ativas
        L->>T: thread curta, só para avisar (até 32 ao mesmo tempo)
        T-->>C: 503 {"erro":"ocupado"}
    else há vaga
        L->>T: pthread_create (detached, pilha de 512 KiB)
        Note over C,T: prazo de 10 s para o pedido inteiro chegar
        T->>T: lê o cabeçalho até "\r\n\r\n" (máx. 8 KiB)
        T->>T: lê método, caminho e query string
        T->>T: lê Content-Length e o corpo (máx. 64 KiB)
        alt caminho começa com /api/
            T->>T: confere Host (só no modo local)
            T->>T: POST exige Content-Type: application/json
            T->>A: api_tratar(req, resp)
            A-->>T: status + JSON
        else GET de arquivo
            T->>T: valida o caminho e lê o arquivo de web/
        end
        T-->>C: resposta + cabeçalhos de segurança (até 30 s por parte)
        T->>T: apaga o buffer do pedido, close() e libera a vaga
    end
```

**Prazos.** Cada prazo vale para a etapa inteira e usa o relógio monotônico. Receber ou enviar mais um byte não o renova, então um cliente lento não segura uma vaga para sempre. Os sockets não bloqueiam: `poll()` espera até o fim do prazo, e envios parciais, `EINTR` e `send()` que devolve 0 são tratados em `enviar_tudo`.

**Vagas.** Todo fim de conexão passa por `encerrar()`, que fecha o socket e devolve a vaga, também quando falta memória ou a thread não pode ser criada. Sem descritores livres, o laço principal espera 100 ms e tenta de novo.

Estruturas trocadas entre o servidor e a API (`Http.h`):

```c
typedef struct {
    char metodo[8];
    char caminho[256];   /* sem a query string */
    char consulta[512];  /* depois do '?', sem decodificar */
    const char *corpo;   /* terminado em '\0' (pode ser "") */
    size_t tamCorpo;
} Requisicao;

typedef struct {
    int status;
    const char *tipo;    /* Content-Type */
    char *corpo;         /* alocado com malloc; o servidor libera */
    size_t tam;
} Resposta;
```

---

## 3. Limites

| Limite | Valor | Constante | O que acontece se passar |
|---|---:|---|---|
| Tamanho do cabeçalho | 8 KiB | `MAX_CABECALHO` | `413 {"erro":"cabecalho_grande"}` |
| Tamanho do corpo | 64 KiB | `HTTP_MAX_CORPO` | `413 {"erro":"corpo_grande"}` |
| Tamanho de arquivo estático | 8 MiB | `MAX_ARQUIVO` | `404` |
| Conexões simultâneas | 64 | `MAX_CONEXOES` | `503 {"erro":"ocupado"}` |
| Avisos de 503 ao mesmo tempo | 32 | `MAX_RECUSAS` | O aviso vai sem esperar o cliente terminar de enviar, e pode se perder |
| Fila do `listen()` | 32 | — | O sistema recusa novas conexões |
| Receber o pedido inteiro | 10 s | `PRAZO_PEDIDO` | `408 {"erro":"tempo"}` e a conexão é fechada |
| Enviar cada parte da resposta (cabeçalho, corpo) | 30 s | `PRAZO_ENVIO` | A conexão é fechada |
| Pilha de cada thread | 512 KiB | `pthread_attr_setstacksize` | — |
| Tamanho do caminho | 255 caracteres | `Requisicao.caminho` | `404 {"erro":"caminho"}` |
| Partidas abertas | 4.096 | `MAX_SESSOES` (`Api.c`) | Sai a mais antiga entre as acabadas ou as paradas há mais de 5 minutos. Se todas estiverem em uso: `503 {"erro":"lotado"}` |
| Expiração de sessão | 1 hora sem uso | `SESSAO_EXPIRA_S` (`Api.c`) | `404 {"erro":"sessao"}` |

---

## 4. Roteamento

| Método | Caminho | Destino |
|---|---|---|
| `GET` ou `POST` | `/api/...` | `api_tratar` em `Api.c` |
| Outro método | `/api/...` | `405 {"erro":"metodo"}` |
| `GET` | qualquer outro | Arquivo estático de `web/` (`/` vira `/index.html`) |
| Outro método | qualquer outro | `405` |

---

## 5. Arquivos estáticos

`servir_arquivo` só entrega arquivos da pasta `web/`. Antes, `caminho_seguro` rejeita qualquer caminho suspeito:

| Regra | Exemplo recusado | Motivo |
|---|---|---|
| Precisa começar com `/` | `index.html` | Forma inválida |
| Sem `..` | `/../CMakeLists.txt` | *Path traversal* (sair da pasta `web/`) |
| Sem `//` | `//etc/passwd` | Caminho ambíguo |
| Sem `/.` | `/.git/config` | Arquivos ocultos |
| Só letras, números, `-`, `_`, `.` e `/` | `/js/app.js%00` | Caracteres especiais e codificações |

Tipos de conteúdo (`tipo_mime`):

| Extensão | `Content-Type` |
|---|---|
| `.html` | `text/html; charset=utf-8` |
| `.css` | `text/css; charset=utf-8` |
| `.js` | `text/javascript; charset=utf-8` |
| `.json` | `application/json; charset=utf-8` |
| `.svg` | `image/svg+xml` |
| `.png` | `image/png` |
| `.ico` | `image/x-icon` |
| `.woff2` | `font/woff2` |
| outras | `application/octet-stream` |

---

## 6. Cabeçalhos de resposta

| Cabeçalho | Valor | Para quê |
|---|---|---|
| `Connection` | `close` | Uma requisição por conexão: código mais simples |
| `X-Content-Type-Options` | `nosniff` | O navegador não "adivinha" outro tipo de arquivo |
| `Referrer-Policy` | `no-referrer` | Não envia o endereço da página para outros sites |
| `X-Frame-Options` | `DENY` | A página não pode ser embutida em outro site (*clickjacking*) |
| `Cache-Control` | `no-store` (API) · `no-cache` (arquivos) | Respostas da API nunca ficam em cache; arquivos são revalidados |
| `Content-Security-Policy` | só em arquivos estáticos (abaixo) | Só scripts, estilos e imagens do próprio site |

```text
Content-Security-Policy: default-src 'self'; img-src 'self' data:; style-src 'self';
  script-src 'self'; connect-src 'self'; frame-ancestors 'none'; base-uri 'none'; form-action 'none'
```

A mesma política é aplicada pela Vercel em produção (ver [relatório Vercel](Vercel.md#5-o-arquivo-verceljson)).

---

## 7. Modo local e modo público

O modo depende do endereço passado em `--host`.

| | Modo local | Modo público |
|---|---|---|
| Como ativar | Padrão (`--host 127.0.0.1`) | `--host 0.0.0.0` (usado no Docker / Render) |
| Quem acessa | Só o próprio computador | Qualquer pessoa na internet |
| Conferência do cabeçalho `Host` | ✅ Só `127.0.0.1:porta` ou `localhost:porta` | ❌ Desligada (o domínio vem do proxy da Vercel / Render) |
| Histórico em disco | ✅ `cracklab_historico.txt`, com troca de arquivo a cada 1 MiB | ❌ Nada é gravado em disco |
| Placar mostrado | No navegador | No navegador |
| Porta | `--porta` ou `PORT` (padrão 8080) | `PORT` definida pela hospedagem |

```text
CrackLab 3.0 - medindo a velocidade do Argon2id nesta maquina...
  Argon2id (t=2, m=1 MiB): 1328 hashes/s por nucleo
  SHA-256 (comparacao)   : 3833043 hashes/s por nucleo

Modo publico: aceitando conexoes em 0.0.0.0. O placar fica no navegador de cada jogador.

Interface: pasta /app/web
Abra no navegador:  http://0.0.0.0:10000
(Ctrl+C para encerrar)
```

*Saída real do servidor dentro do container, com `PORT=10000`.*

---

## 8. Segurança

| Ameaça | Proteção | Onde |
|---|---|---|
| **DNS rebinding** (um site malicioso aponta o próprio domínio para `127.0.0.1` e chama a API local) | No modo local, só aceita `Host: 127.0.0.1:porta` ou `localhost:porta` → `403 {"erro":"host"}` | `host_permitido` |
| **CSRF** (outro site faz o navegador enviar POST para a API) | Todo POST precisa de `Content-Type: application/json`. Esse tipo obriga o navegador a fazer uma consulta prévia (*preflight* CORS), que este servidor nunca aprova → `415 {"erro":"content_type"}` | `atender` |
| ***Path traversal*** | `caminho_seguro` (seção 5) | `servir_arquivo` |
| **Esgotar memória ou threads** | Limites de cabeçalho, corpo, conexões e partidas (seção 3) | `atender`, `http_servir` |
| **Clientes lentos** (*slowloris*: mandam ou leem um byte de cada vez para prender as conexões) | Prazo total de 10 s para receber e de 30 s para enviar cada parte (seção 2) | `receber`, `enviar_tudo` |
| **Tomar a vaga de outro jogador** | Uma partida em andamento, usada nos últimos 5 minutos, nunca é apagada | `sessao_nova` |
| **Trapaça na partida** | Segredos ficam no servidor; prazos medidos com relógio monotônico no servidor; jogada atrasada conta como tempo esgotado | `Api.c` |
| **Descobrir o impostor pela aba Rede** | Falas em código neutro e opções identificadas só pela posição na tela | `json_fala` |
| **Adivinhar a sessão de outro jogador** | Id de 128 bits de `getentropy()`. Sem o gerador seguro, a partida é recusada | `sessao_nova` |
| **Senhas na memória** | `hash_apagar` sobrescreve o buffer de cada pedido, as cópias da senha e as sessões descartadas | `Http.c`, `Api.c`, `ForcaBruta.c` |
| **Conexão interrompida** | `MSG_NOSIGNAL` e `SIGPIPE` ignorado: o servidor não cai se o cliente fechar no meio | `enviar_tudo`, `http_servir` |
| **XSS** | A CSP só permite scripts do próprio site; a interface cria elementos com `textContent`, sem `innerHTML` com dados | `Http.c`, `ui.js` |

---

## 9. Executando o servidor

| Opção | Efeito | Padrão |
|---|---|---|
| `--porta N` | Porta de escuta, de 1 a 65535. Só dígitos: `80abc`, `+80` e ` 80` são recusados | `8080` (ou a variável `PORT`) |
| `--web PASTA` | Pasta com `index.html` | Procura em `web`, `CrackLab/web`, `../web`… |
| `--host ENDEREÇO` | Endereço de escuta (`0.0.0.0` liga o modo público) | `127.0.0.1` |
| variável `PORT` | Porta, se `--porta` não for usada. Segue a mesma regra | — |

```bash
./build/cracklab
```

```bash
./build/cracklab --porta 9000
```

```bash
PORT=10000 ./build/cracklab --host 0.0.0.0 --web CrackLab/web
```

---

## 10. Referência da API

Todas as respostas são JSON. Pedidos `POST` precisam de `Content-Type: application/json`. Quando uma partida termina, a resposta traz `"fim": true`, `"venceu"` e o objeto `partida` (ver [relatório do código](Codigo.md#46-fim-de-partida-e-placar)).

### 10.1 Geral

| Método | Rota | Corpo | Resposta |
|---|---|---|---|
| `GET` | `/api/estado` | — | Versão, dificuldades (id, nome, tempo, medidor de força e, para a engenharia social, `contatos` e `sorteiaAlvo`), `social` (limites de contatos e os alvos com a resistência) e parâmetros do Argon2id, incluindo as velocidades medidas |

### 10.2 Força bruta

| Método | Rota | Corpo | O que faz |
|---|---|---|---|
| `POST` | `/api/fb/forca` | `senha`, `dificuldade` | Análise da senha para o medidor de força (ou `"oculto": true` em Hard e Ultra Hard) |
| `POST` | `/api/fb/vitima/iniciar` | `usuario`, `dificuldade` | Cria a partida e começa o prazo |
| `POST` | `/api/fb/vitima/enviar` | `sessao`, `senha` | Calcula o Argon2id e simula o ataque |
| `POST` | `/api/fb/invasor/iniciar` | `usuario`, `dificuldade` | O bot cria a senha; devolve só dicas |
| `POST` | `/api/fb/invasor/atacar` | `sessao`, `classes`, `compMin`, `compMax` | Avalia o plano de ataque e revela a senha no fim |

### 10.3 SQL injection

| Método | Rota | Corpo | O que faz |
|---|---|---|---|
| `POST` | `/api/sqli/vitima/iniciar` | `usuario`, `dificuldade` | Catálogo de técnicas e defesas, orçamento, integridade |
| `POST` | `/api/sqli/vitima/rodada` | `sessao`, `comprar` (lista de ids) | Compra defesas e roda os ataques do bot |
| `POST` | `/api/sqli/invasor/iniciar` | `usuario`, `dificuldade` | Defesas escondidas e número de tentativas |
| `POST` | `/api/sqli/invasor/acao` | `sessao`, `tecnica` (`-1` = reconhecimento), `tempoEsgotado` | Testa uma técnica |

### 10.4 DoS

| Método | Rota | Corpo | O que faz |
|---|---|---|---|
| `POST` | `/api/dos/vitima/iniciar` | `usuario`, `dificuldade` | Orçamento, metas e informação sobre a primeira onda |
| `POST` | `/api/dos/vitima/onda` | `sessao`, `defesas` (lista de ids) | Roda uma onda: 8 medições de carga e disponibilidade |
| `POST` | `/api/dos/invasor/iniciar` | `usuario`, `dificuldade` | Pontos por onda e metas |
| `POST` | `/api/dos/invasor/onda` | `sessao`, `alocacao` (`[volume, protocolo, aplicação]`) | Roda uma onda contra o bot defensor |

### 10.5 Engenharia social

Cada fala vem como código (`se.c.7600bde7`), e o texto está nos arquivos de idioma com esse mesmo código ([relatório do código](Codigo.md#54-engenharia-social)). `slot` é a posição da opção na tela, de 0 a 2; `contato`, a posição de quem mandou a mensagem na lista do celular, a partir de 0.

`contatos` (3 a 10, ou 0 para o automático), `inteligencia` (0 a 3) e `dialogo` (0 a 2) são os [ajustes do jogador](Codigo.md#44-dificuldade). `alvo` é a posição em `social.alvos`, de `/api/estado`. Os quatro são opcionais.

| Método | Rota | Corpo / parâmetros | O que faz |
|---|---|---|---|
| `POST` | `/api/se/vitima/iniciar` | `usuario`, `dificuldade`, `contatos`, `inteligencia`, `dialogo` | Sorteia os contatos e o impostor; devolve os contatos, as verificações e as vidas |
| `POST` | `/api/se/vitima/responder` | `sessao`, `contato`, `slot` | Responde a mensagem de um contato |
| `POST` | `/api/se/vitima/verificar` | `sessao`, `contato` | Verifica o contato por outro canal |
| `POST` | `/api/se/vitima/denunciar` | `sessao`, `contato` | Denuncia o contato como impostor |
| `GET` | `/api/se/vitima/codigo?sessao=…` | — | Código 2FA atual do painel do jogador |
| `POST` | `/api/se/invasor/iniciar` | `usuario`, `dificuldade`, `persona`, `alvo`, `contatos`, `inteligencia`, `dialogo` | Começa a conversa com o disfarce escolhido. Em Hard e Ultra Hard, ignora o `alvo` do pedido e sorteia um; a resposta traz `alvo` e `sorteado` |
| `POST` | `/api/se/invasor/responder` | `sessao`, `slot` | Envia a próxima mensagem |

### 10.6 Administrador (`adm`)

Sem sessão: a partida inteira é decidida numa chamada e a resposta traz o roteiro que o navegador anima.

| Método | Rota | Corpo / parâmetros | O que faz |
|---|---|---|---|
| `GET` | `/api/adm/catalogo` | — | Adequação de cada linguagem a cada site (`adequacao[6][9]`, 0 a 2), traços das linguagens e `maxAtaques` |
| `POST` | `/api/adm/partida` | `usuario`, `site` (0–5), `linguagem` (0–8), `ataques` (1 ou 2 ids diferentes, 0–3), `aposta` (-1, 0 ou 1) | Joga a partida bot × bot: orçamento, defesas compradas, cada ataque passo a passo, vencedor, acerto da aposta e o objeto `partida` |

---

## 11. Códigos de status e erros

Os erros sempre vêm no formato `{"erro":"codigo"}`.

| Status | Código | Quando |
|---:|---|---|
| 400 | `requisicao` | Primeira linha da requisição inválida |
| 400 | `senha`, `tecnica`, `contato`, `config` | Campo obrigatório ausente ou fora da faixa (`config`: configuração inválida no Administrador) |
| 403 | `host` | Cabeçalho `Host` não permitido (modo local) |
| 404 | `rota` | Rota da API não existe |
| 404 | `sessao` | Sessão inexistente, expirada ou já encerrada |
| 404 | `caminho` | Caminho longo demais |
| 405 | `metodo` | Método diferente de GET/POST na API |
| 408 | `tempo` | O pedido não chegou inteiro em 10 s |
| 409 | `ja_enviada`, `ja_jogado` | Ação repetida numa partida que só aceita uma |
| 409 | `invalido`, `sem_verificacao` | Ação não permitida no estado atual da partida, ou `slot` fora de 0 a 2 |
| 413 | `cabecalho_grande`, `corpo_grande` | Limites da seção 3 |
| 415 | `content_type` | POST sem `Content-Type: application/json` |
| 500 | `sem_resposta` | Falha interna: faltou memória ou o gerador de números aleatórios não respondeu |
| 503 | `ocupado` | 64 conexões já ativas |
| 503 | `lotado` | 4.096 partidas abertas, todas usadas há menos de 5 minutos |

---

## 12. Exemplos com curl

Estado do servidor:

```bash
curl -s http://localhost:8080/api/estado
```

```json
{"versao":"3.0","dificuldade":0,"dificuldades":[
{"id":0,"nome":"Easy","tempo":60,"indicadorForca":true,"contatos":5,"sorteiaAlvo":false},
{"id":1,"nome":"Ok","tempo":30,"indicadorForca":true,"contatos":6,"sorteiaAlvo":false},
{"id":2,"nome":"Hard","tempo":10,"indicadorForca":false,"contatos":8,"sorteiaAlvo":true},
{"id":3,"nome":"Ultra Hard","tempo":3,"indicadorForca":false,"contatos":10,"sorteiaAlvo":true}],
"social":{"contatosMin":3,"contatosMax":10,"alvos":[{"nome":"marina","resistencia":50},
{"nome":"caio","resistencia":10}, ...]},"argon2":{"t":2,"m":1024,"p":1,"prodT":2,
"prodM":19456,"taxaLocal":1327.82,"taxaShaLocal":3.83304e+06,"multInvasor":3e+07,"janelaInvasor":259200,
"janelaVitima":2.592e+06,"multVitima":[100000,1e+06,1e+07,1e+08]}}
```

Começar uma partida de SQL injection como Invasor, no Ultra Hard:

```bash
curl -s -H 'Content-Type: application/json' \
  -d '{"usuario":"ana","dificuldade":3}' \
  http://localhost:8080/api/sqli/invasor/iniciar
```

```json
{"sessao":"bc98b64cb715ab009d3735ee1d4b5aa2","tempo":3,"dificuldade":3,"tentativas":4,"mostraBloqueador":false,
"defesas":[{"id":0,"custo":6,"bloqueia":[0,1,2,3,4,5],"parcial":false}, ...]}
```

POST sem o tipo certo (proteção contra CSRF):

```bash
curl -s -d '{}' http://localhost:8080/api/sqli/invasor/iniciar
```

```json
{"erro":"content_type"}
```

Domínio estranho no modo local (proteção contra DNS rebinding):

```bash
curl -s -H 'Host: evil.com' http://127.0.0.1:8080/api/estado
```

```json
{"erro":"host"}
```
