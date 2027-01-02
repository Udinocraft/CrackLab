# 🌐 CrackLab 3.0 — HTTP Server Report

> How the C HTTP server works, how to use it and how the JSON API is organised.
>
> **Version:** 3.0 · **Language:** English (UK) · **Other reports:** [Code](Code.md) · [Claude Code](Claude-Code.md) · [Vercel](Vercel.md) · [Audit](Audit.md) · [Inspirations](Inspirations.md)

---

## 📑 Contents

1. [Overview](#1-overview)
2. [Life cycle of a connection](#2-life-cycle-of-a-connection)
3. [Limits](#3-limits)
4. [Routing](#4-routing)
5. [Static files](#5-static-files)
6. [Response headers](#6-response-headers)
7. [Local mode and public mode](#7-local-mode-and-public-mode)
8. [Security](#8-security)
9. [Running the server](#9-running-the-server)
10. [API reference](#10-api-reference)
11. [Status codes and errors](#11-status-codes-and-errors)
12. [Examples with curl](#12-examples-with-curl)

---

## 1. Overview

CrackLab has a **minimal HTTP/1.1 server written from scratch in C**, in `CrackLab/Http.c` (424 lines). It uses no web-server library: only **POSIX sockets** and **pthreads**.

| Feature | Choice |
|---|---|
| Protocol | HTTP/1.1, one request per connection (`Connection: close`) |
| Concurrency | One detached thread per connection |
| Default address | `127.0.0.1:8080` (this computer only) |
| Content | Static files from `web/` and a JSON API under `/api/...` |
| API format | UTF-8 JSON, written and read by `Json.c` |
| Systems | Linux and macOS (POSIX). On Windows, through WSL or Docker |

Why write our own server? The project is a C learning lab: in a few hundred lines, the server shows the whole path of an HTTP request, from `accept()` to the response, with the security precautions a real server needs.

```mermaid
flowchart LR
    B["Browser"] -- "GET /, /js/app.js, /i18n/en-GB.json" --> H["Http.c"]
    B -- "GET/POST /api/..." --> H
    H -- "files" --> W[("web/ folder")]
    H -- "Requisicao → Resposta" --> A["Api.c → simulations"]
```

---

## 2. Life cycle of a connection

```mermaid
sequenceDiagram
    participant C as Client
    participant L as Main loop (http_servir)
    participant T as Connection thread (atender)
    participant A as API (api_tratar)
    C->>L: connects (TCP)
    L->>L: accept()
    alt 64 connections already active
        L->>T: short thread, only to say so (up to 32 at once)
        T-->>C: 503 {"erro":"ocupado"}
    else a slot is free
        L->>T: pthread_create (detached, 512 KiB stack)
        Note over C,T: 10 s deadline for the whole request to arrive
        T->>T: reads the header up to "\r\n\r\n" (max 8 KiB)
        T->>T: reads method, path and query string
        T->>T: reads Content-Length and the body (max 64 KiB)
        alt path starts with /api/
            T->>T: checks Host (local mode only)
            T->>T: POST requires Content-Type: application/json
            T->>A: api_tratar(req, resp)
            A-->>T: status + JSON
        else GET for a file
            T->>T: validates the path and reads the file from web/
        end
        T-->>C: response + security headers (up to 30 s per part)
        T->>T: wipes the request buffer, close() and frees the slot
    end
```

**Deadlines.** Each deadline covers the whole step and uses the monotonic clock. Receiving or sending one more byte does not renew it, so a slow client cannot hold a slot forever. Sockets are non-blocking: `poll()` waits until the deadline, and partial sends, `EINTR` and a `send()` that returns 0 are handled in `enviar_tudo`.

**Slots.** Every connection ends in `encerrar()`, which closes the socket and returns the slot, even when memory runs out or the thread cannot be created. With no free descriptors, the main loop waits 100 ms and tries again.

Structures passed between the server and the API (`Http.h`; `Requisicao` = request, `Resposta` = response):

```c
typedef struct {
    char metodo[8];      /* method */
    char caminho[256];   /* path, without the query string */
    char consulta[512];  /* after the '?', not decoded */
    const char *corpo;   /* body, '\0'-terminated (may be "") */
    size_t tamCorpo;
} Requisicao;

typedef struct {
    int status;
    const char *tipo;    /* Content-Type */
    char *corpo;         /* allocated with malloc; the server frees it */
    size_t tam;
} Resposta;
```

---

## 3. Limits

| Limit | Value | Constant | What happens when exceeded |
|---|---:|---|---|
| Header size | 8 KiB | `MAX_CABECALHO` | `413 {"erro":"cabecalho_grande"}` |
| Body size | 64 KiB | `HTTP_MAX_CORPO` | `413 {"erro":"corpo_grande"}` |
| Static file size | 8 MiB | `MAX_ARQUIVO` | `404` |
| Concurrent connections | 64 | `MAX_CONEXOES` | `503 {"erro":"ocupado"}` |
| 503 notices at the same time | 32 | `MAX_RECUSAS` | The notice goes out without waiting for the client to finish sending, and may get lost |
| `listen()` backlog | 32 | — | The system refuses new connections |
| Receiving the whole request | 10 s | `PRAZO_PEDIDO` | `408 {"erro":"tempo"}` and the connection is closed |
| Sending each part of the response (header, body) | 30 s | `PRAZO_ENVIO` | The connection is closed |
| Stack per thread | 512 KiB | `pthread_attr_setstacksize` | — |
| Path length | 255 characters | `Requisicao.caminho` | `404 {"erro":"caminho"}` |
| Open matches | 4,096 | `MAX_SESSOES` (`Api.c`) | The oldest finished match, or the oldest idle for over 5 minutes, goes. If all are in use: `503 {"erro":"lotado"}` |
| Session expiry | 1 hour unused | `SESSAO_EXPIRA_S` (`Api.c`) | `404 {"erro":"sessao"}` |

---

## 4. Routing

| Method | Path | Destination |
|---|---|---|
| `GET` or `POST` | `/api/...` | `api_tratar` in `Api.c` |
| Any other method | `/api/...` | `405 {"erro":"metodo"}` |
| `GET` | anything else | Static file from `web/` (`/` becomes `/index.html`) |
| Any other method | anything else | `405` |

---

## 5. Static files

`servir_arquivo` only serves files from the `web/` folder. Before that, `caminho_seguro` rejects any suspicious path:

| Rule | Rejected example | Reason |
|---|---|---|
| Must start with `/` | `index.html` | Invalid form |
| No `..` | `/../CMakeLists.txt` | Path traversal (escaping `web/`) |
| No `//` | `//etc/passwd` | Ambiguous path |
| No `/.` | `/.git/config` | Hidden files |
| Only letters, digits, `-`, `_`, `.` and `/` | `/js/app.js%00` | Special characters and encodings |

Content types (`tipo_mime`):

| Extension | `Content-Type` |
|---|---|
| `.html` | `text/html; charset=utf-8` |
| `.css` | `text/css; charset=utf-8` |
| `.js` | `text/javascript; charset=utf-8` |
| `.json` | `application/json; charset=utf-8` |
| `.svg` | `image/svg+xml` |
| `.png` | `image/png` |
| `.ico` | `image/x-icon` |
| `.woff2` | `font/woff2` |
| others | `application/octet-stream` |

---

## 6. Response headers

| Header | Value | Purpose |
|---|---|---|
| `Connection` | `close` | One request per connection: simpler code |
| `X-Content-Type-Options` | `nosniff` | The browser does not "guess" a different file type |
| `Referrer-Policy` | `no-referrer` | The page address is not sent to other sites |
| `X-Frame-Options` | `DENY` | The page cannot be embedded in another site (clickjacking) |
| `Cache-Control` | `no-store` (API) · `no-cache` (files) | API responses are never cached; files are revalidated |
| `Content-Security-Policy` | static files only (below) | Only scripts, styles and images from the site itself |

```text
Content-Security-Policy: default-src 'self'; img-src 'self' data:; style-src 'self';
  script-src 'self'; connect-src 'self'; frame-ancestors 'none'; base-uri 'none'; form-action 'none'
```

Vercel applies the same policy in production (see the [Vercel report](Vercel.md#5-the-verceljson-file)).

---

## 7. Local mode and public mode

The mode depends on the address given with `--host`.

| | Local mode | Public mode |
|---|---|---|
| How to enable | Default (`--host 127.0.0.1`) | `--host 0.0.0.0` (used in Docker / Render) |
| Who can connect | This computer only | Anyone on the internet |
| `Host` header check | ✅ Only `127.0.0.1:port` or `localhost:port` | ❌ Off (the domain comes from the Vercel / Render proxy) |
| History on disk | ✅ `cracklab_historico.txt`, switching files every 1 MiB | ❌ Nothing is written to disk |
| Scoreboard shown | In the browser | In the browser |
| Port | `--porta` or `PORT` (default 8080) | `PORT` set by the host |

```text
CrackLab 3.0 - medindo a velocidade do Argon2id nesta maquina...
  Argon2id (t=2, m=1 MiB): 1328 hashes/s por nucleo
  SHA-256 (comparacao)   : 3833043 hashes/s por nucleo

Modo publico: aceitando conexoes em 0.0.0.0. O placar fica no navegador de cada jogador.

Interface: pasta /app/web
Abra no navegador:  http://0.0.0.0:10000
(Ctrl+C para encerrar)
```

*Real server output inside the container, with `PORT=10000`. The console messages are in Portuguese: "measuring Argon2id speed on this machine", "public mode: accepting connections on 0.0.0.0; the scoreboard is kept in each player's browser".*

---

## 8. Security

| Threat | Protection | Where |
|---|---|---|
| **DNS rebinding** (a malicious site points its own domain at `127.0.0.1` and calls the local API) | In local mode, only `Host: 127.0.0.1:port` or `localhost:port` are accepted → `403 {"erro":"host"}` | `host_permitido` |
| **CSRF** (another site makes the browser send a POST to the API) | Every POST needs `Content-Type: application/json`. That type forces the browser to send a CORS preflight, which this server never approves → `415 {"erro":"content_type"}` | `atender` |
| **Path traversal** | `caminho_seguro` (section 5) | `servir_arquivo` |
| **Exhausting memory or threads** | Limits on header, body, connections and matches (section 3) | `atender`, `http_servir` |
| **Slow clients** (slowloris: they send or read one byte at a time to hold the connections) | Total deadline of 10 s to receive and 30 s to send each part (section 2) | `receber`, `enviar_tudo` |
| **Taking another player's slot** | A match in progress, used in the last 5 minutes, is never wiped | `sessao_nova` |
| **Cheating in a match** | Secrets stay on the server; deadlines are measured on the server with a monotonic clock; a late move counts as time up | `Api.c` |
| **Finding the impostor in the Network tab** | Lines sent as neutral codes, options identified only by their position on the screen | `json_fala` |
| **Guessing another player's session** | 128-bit id from `getentropy()`. Without the secure generator, the match is refused | `sessao_nova` |
| **Passwords in memory** | `hash_apagar` overwrites every request buffer, the copies of the password and discarded sessions | `Http.c`, `Api.c`, `ForcaBruta.c` |
| **Dropped connection** | `MSG_NOSIGNAL` and `SIGPIPE` ignored: the server does not crash if the client hangs up mid-response | `enviar_tudo`, `http_servir` |
| **XSS** | The CSP only allows scripts from the site itself; the interface builds elements with `textContent`, never `innerHTML` with data | `Http.c`, `ui.js` |

---

## 9. Running the server

| Option | Effect | Default |
|---|---|---|
| `--porta N` | Listening port (*porta* = port), from 1 to 65535. Digits only: `80abc`, `+80` and ` 80` are refused | `8080` (or the `PORT` variable) |
| `--web FOLDER` | Folder containing `index.html` | Looks in `web`, `CrackLab/web`, `../web`… |
| `--host ADDRESS` | Listening address (`0.0.0.0` turns on public mode) | `127.0.0.1` |
| `PORT` variable | Port, if `--porta` is not given. Same rule | — |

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

## 10. API reference

All responses are JSON. `POST` requests need `Content-Type: application/json`. When a match ends, the response carries `"fim": true`, `"venceu"` and the `partida` object (see the [code report](Code.md#46-end-of-match-and-scoreboard)). Field names are in Portuguese: `usuario` = player name, `dificuldade` = difficulty, `sessao` = session id, `senha` = password.

### 10.1 General

| Method | Route | Body | Response |
|---|---|---|---|
| `GET` | `/api/estado` | — | Version, difficulty levels (id, name, time, strength meter and, for social engineering, `contatos` and `sorteiaAlvo`), `social` (contact limits and the targets with their resistance) and Argon2id parameters, including the measured speeds |

### 10.2 Brute force (`fb`)

| Method | Route | Body | What it does |
|---|---|---|---|
| `POST` | `/api/fb/forca` | `senha`, `dificuldade` | Password analysis for the strength meter (or `"oculto": true` on Hard and Ultra Hard) |
| `POST` | `/api/fb/vitima/iniciar` | `usuario`, `dificuldade` | Creates the match and starts the deadline |
| `POST` | `/api/fb/vitima/enviar` | `sessao`, `senha` | Computes the Argon2id hash and simulates the attack |
| `POST` | `/api/fb/invasor/iniciar` | `usuario`, `dificuldade` | The bot creates its password; only hints are returned |
| `POST` | `/api/fb/invasor/atacar` | `sessao`, `classes`, `compMin`, `compMax` | Evaluates the attack plan and reveals the password at the end |

### 10.3 SQL injection (`sqli`)

| Method | Route | Body | What it does |
|---|---|---|---|
| `POST` | `/api/sqli/vitima/iniciar` | `usuario`, `dificuldade` | Catalogue of techniques and defences, budget, integrity |
| `POST` | `/api/sqli/vitima/rodada` | `sessao`, `comprar` (list of ids to buy) | Buys defences and runs the bot's attacks |
| `POST` | `/api/sqli/invasor/iniciar` | `usuario`, `dificuldade` | Hidden defences and number of attempts |
| `POST` | `/api/sqli/invasor/acao` | `sessao`, `tecnica` (`-1` = reconnaissance), `tempoEsgotado` | Tries a technique |

### 10.4 DoS (`dos`)

| Method | Route | Body | What it does |
|---|---|---|---|
| `POST` | `/api/dos/vitima/iniciar` | `usuario`, `dificuldade` | Budget, goals and information about the first wave |
| `POST` | `/api/dos/vitima/onda` | `sessao`, `defesas` (list of ids) | Runs a wave: 8 measurements of load and availability |
| `POST` | `/api/dos/invasor/iniciar` | `usuario`, `dificuldade` | Points per wave and goals |
| `POST` | `/api/dos/invasor/onda` | `sessao`, `alocacao` (`[volume, protocol, application]`) | Runs a wave against the defending bot |

### 10.5 Social engineering (`se`)

Each line comes as a code (`se.c.7600bde7`), and its text is in the language files under that same code ([code report](Code.md#54-social-engineering)). `slot` is the option's position on the screen, from 0 to 2; `contato` is the sender's position in the phone's list, starting from 0.

`contatos` (3 to 10, or 0 for automatic), `inteligencia` (0 to 3) and `dialogo` (0 to 2) are the [player's settings](Code.md#44-difficulty). `alvo` (target) is the position in `social.alvos`, from `/api/estado`. All four are optional.

| Method | Route | Body / parameters | What it does |
|---|---|---|---|
| `POST` | `/api/se/vitima/iniciar` | `usuario`, `dificuldade`, `contatos`, `inteligencia`, `dialogo` | Draws the contacts and the impostor; returns the contacts, checks and lives |
| `POST` | `/api/se/vitima/responder` | `sessao`, `contato`, `slot` | Replies to a contact's message |
| `POST` | `/api/se/vitima/verificar` | `sessao`, `contato` | Checks the contact through another channel |
| `POST` | `/api/se/vitima/denunciar` | `sessao`, `contato` | Reports the contact as the impostor |
| `GET` | `/api/se/vitima/codigo?sessao=…` | — | Current 2FA code of the player's admin panel |
| `POST` | `/api/se/invasor/iniciar` | `usuario`, `dificuldade`, `persona`, `alvo`, `contatos`, `inteligencia`, `dialogo` | Starts the chat with the chosen disguise. On Hard and Ultra Hard it ignores the request's `alvo` and draws one; the response carries `alvo` and `sorteado` |
| `POST` | `/api/se/invasor/responder` | `sessao`, `slot` | Sends the next message |

### 10.6 Administrator (`adm`)

No session: the whole match is decided in one call and the response carries the script the browser animates.

| Method | Route | Body / parameters | What it does |
|---|---|---|---|
| `GET` | `/api/adm/catalogo` | — | How well each language fits each site (`adequacao[6][9]`, 0 to 2), the languages' traits and `maxAtaques` |
| `POST` | `/api/adm/partida` | `usuario`, `site` (0–5), `linguagem` (0–8), `ataques` (1 or 2 different ids, 0–3), `aposta` (-1, 0 or 1) | Plays the bot-versus-bot match: budget, defences bought, each attack step by step, winner, whether the bet was right and the `partida` object |

---

## 11. Status codes and errors

Errors always come as `{"erro":"code"}`.

| Status | Code | When |
|---:|---|---|
| 400 | `requisicao` | Invalid request line |
| 400 | `senha`, `tecnica`, `contato`, `config` | Required field missing or out of range (`config`: invalid Administrator set-up) |
| 403 | `host` | `Host` header not allowed (local mode) |
| 404 | `rota` | API route does not exist |
| 404 | `sessao` | Session missing, expired or already finished |
| 404 | `caminho` | Path too long |
| 405 | `metodo` | Method other than GET/POST on the API |
| 408 | `tempo` | The whole request did not arrive within 10 s |
| 409 | `ja_enviada`, `ja_jogado` | Repeated action in a match that only allows one |
| 409 | `invalido`, `sem_verificacao` | Action not allowed in the match's current state, or `slot` outside 0 to 2 |
| 413 | `cabecalho_grande`, `corpo_grande` | Limits from section 3 |
| 415 | `content_type` | POST without `Content-Type: application/json` |
| 500 | `sem_resposta` | Internal failure: out of memory, or the random number generator did not answer |
| 503 | `ocupado` | 64 connections already active |
| 503 | `lotado` | 4,096 matches open, all used within the last 5 minutes |

---

## 12. Examples with curl

Server state:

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

Starting an SQL injection match as the Invader, on Ultra Hard:

```bash
curl -s -H 'Content-Type: application/json' \
  -d '{"usuario":"ana","dificuldade":3}' \
  http://localhost:8080/api/sqli/invasor/iniciar
```

```json
{"sessao":"bc98b64cb715ab009d3735ee1d4b5aa2","tempo":3,"dificuldade":3,"tentativas":4,"mostraBloqueador":false,
"defesas":[{"id":0,"custo":6,"bloqueia":[0,1,2,3,4,5],"parcial":false}, ...]}
```

A POST with the wrong type (CSRF protection):

```bash
curl -s -d '{}' http://localhost:8080/api/sqli/invasor/iniciar
```

```json
{"erro":"content_type"}
```

An unexpected domain in local mode (DNS-rebinding protection):

```bash
curl -s -H 'Host: evil.com' http://127.0.0.1:8080/api/estado
```

```json
{"erro":"host"}
```
