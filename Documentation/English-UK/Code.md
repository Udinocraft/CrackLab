# 🧩 CrackLab 3.0 — Code Report

> Technical documentation of the CrackLab source code: the C back end, the web interface (HTML, CSS and JavaScript), the protocol between them, building and testing.
>
> **Version:** 3.0 · **Language:** English (UK) · **Other reports:** [Claude Code](Claude-Code.md) · [HTTP](HTTP.md) · [Vercel](Vercel.md) · [Audit](Audit.md) · [Inspirations](Inspirations.md)

---

## 📑 Contents

1. [Overview](#1-overview)
2. [Architecture](#2-architecture)
3. [Folder structure](#3-folder-structure)
4. [C back end](#4-c-back-end)
5. [The four game modes](#5-the-four-game-modes)
6. [Front end](#6-front-end)
7. [Languages (i18n)](#7-languages-i18n)
8. [Building and running](#8-building-and-running)
9. [Testing and verification](#9-testing-and-verification)
10. [Known limitations](#10-known-limitations)

---

## 1. Overview

CrackLab is an educational cybersecurity game. The player picks a **side** (Victim or Invader) and an **attack** (Brute force, SQL injection, DoS or Social engineering). There is also a third side, **Administrator**, where the player only sets up the match-up and watches bot versus bot. Everything is **simulated**: no real attack is carried out, no SQL query is built and no network traffic is sent to anyone.

Version 3.0 replaced the terminal interface of versions 1.x and 2.x with a **web interface**. The C code is still the heart of the project: it became an **HTTP server** that holds the rules, the secrets and the state of every match.

| Metric | Value |
|---|---|
| Back-end language | C11 (POSIX: sockets and pthreads) |
| Front-end language | HTML5, CSS3 and JavaScript (ES modules, no framework and no build step) |
| Own C code | 4,862 lines in 29 files (`.c` and `.h`) |
| JavaScript | 2,940 lines in 12 modules |
| CSS | 527 lines |
| Third-party library | Argon2 reference implementation (CC0 / Apache 2.0), in `third_party/argon2/` |
| Languages | 16, with 1,369 text keys per full language |
| Run-time dependencies | None besides libc and pthreads |

<p align="center"><img src="../../assets/docs/en-GB/inicio.png" alt="CrackLab home screen with the choice between Victim, Invader and Administrator" width="800"></p>
<p align="center"><em>Figure 1 — Home screen: the player picks a side. The tug of war at the top shows the score.</em></p>

---

## 2. Architecture

The browser only draws the screens. **All the logic** (password analysis, hashing, random draws, who won) lives in the C back end. Each match's secrets, such as the bot's password, the social-engineering impostor and the hidden SQL-injection defences, **never leave the server** before the match ends.

```mermaid
flowchart LR
    subgraph Browser
        UI["index.html + css/app.css"]
        APP["js/app.js<br/>menus, scoreboard, settings"]
        MODES["js/modos/*.js<br/>screens for each attack"]
        LS[("localStorage<br/>scoreboard, language, name,<br/>difficulty, settings")]
        UI --> APP --> MODES
        APP <--> LS
    end

    subgraph Server["C server (cracklab)"]
        HTTP["Http.c<br/>sockets, threads,<br/>static files"]
        API["Api.c<br/>/api/... routes and sessions"]
        SIM["ForcaBruta.c · SqlSim.c<br/>DosSim.c · EngSocial.c<br/>AdminSim.c"]
        HASH["Hash.c (Argon2id)<br/>Sha256.c (comparison)"]
        AUX["Json.c · Utf8.c · Config.c<br/>Aleatorio.c · Placar.c"]
        HTTP --> API --> SIM --> HASH
        API --> AUX
    end

    MODES -- "fetch() with JSON" --> HTTP
```

### 2.1 Design principles

| Principle | How it shows in the code |
|---|---|
| **The server is the source of truth** | The front end sends choices (defence ids, techniques, options) and receives results. It never decides who won. |
| **Secrets stay on the server** | `FbInvasor.senha`, `SqlInvasor.defesas` and `SeVitima.impostor` only go into the JSON once `fim` (end) is true. |
| **Text lives in the browser** | The C code returns **keys** (e.g. `sq.t.3`) and numbers; the interface translates them into the chosen language. Social engineering lines travel as neutral codes ([section 5.4](#54-social-engineering)). |
| **Everything is a simulation** | Brute force is a mathematical estimate; SQL injection is a table of techniques × defences; DoS is a load × capacity model; social engineering is a conversation script. |
| **No heavy dependencies** | The HTTP server, the JSON code and SHA-256 were written from scratch. Only Argon2 comes from a reference library. |

> The source code keeps its Portuguese identifiers (`ForcaBruta` = brute force, `Placar` = scoreboard, `Aleatorio` = random, `vitima` = victim, `invasor` = invader). They are quoted as they appear in the files.

---

## 3. Folder structure

```text
CrackLab/                       (repository root)
├── Dockerfile                  Server image for hosting (Render)
├── render.yaml                 Render Blueprint
├── README.md
├── assets/                     Logos, book cover and screenshots (README and reports)
├── Documentation/
│   ├── Portuguese-BR/          These reports in Brazilian Portuguese
│   └── English-UK/             These reports in British English
└── CrackLab/
    ├── CMakeLists.txt
    ├── Servidor.c              main(): command-line options and server start-up
    ├── Http.c / .h             HTTP/1.1 server
    ├── Api.c / .h              /api/... routes and match sessions
    ├── Json.c / .h             Writing and reading JSON
    ├── Utf8.c / .h             Reading and writing Unicode characters in UTF-8
    ├── Config.c / .h           Difficulty levels and timings
    ├── Placar.c / .h           Local history (cracklab_historico.txt)
    ├── Hash.c / .h             Argon2id
    ├── Sha256.c / .h           SHA-256 (comparison only)
    ├── Aleatorio.c / .h        Random numbers from the system (getentropy)
    ├── ForcaBruta.c / .h       Password analysis and attack simulation
    ├── SqlSim.c / .h           SQL injection: techniques × defences
    ├── DosSim.c / .h           DoS: load × capacity model
    ├── EngSocial.c / .h        Social engineering: chats, contacts, impostor, targets and suspicion
    ├── AdminSim.c / .h         Administrator side: budget, purchases and bot-versus-bot attacks
    ├── tests/                  Tests in Python (unittest) and in C, no dependencies
    ├── third_party/argon2/     Argon2 (reference) + BLAKE2b
    └── web/
        ├── index.html          Single page (includes SEO metadata)
        ├── vercel.json         /api/* rewrite to Render and headers
        ├── robots.txt / sitemap.xml
        ├── css/app.css
        ├── js/                 app.js, api.js, ui.js, i18n.js, placar.js, social-config.js
        │   └── modos/          forca.js, sqli.js, dos.js, social.js, admin.js, admin-codigo.js
        ├── i18n/               One JSON file per language (16)
        ├── fonts/              Chakra Petch (OFL licence)
        └── img/                Icon and social-sharing image
```

---

## 4. C back end

### 4.1 Modules

| File | Lines (.c) | Responsibility | Main functions |
|---|---:|---|---|
| `Servidor.c` | 116 | Entry point. Reads `--porta`, `--web`, `--host` and the `PORT` variable, checks the random number generator, measures Argon2id speed and starts the server. | `main`, `ler_porta`, `achar_pasta_web` |
| `Http.c` | 424 | HTTP/1.1 server: accepts connections, reads the request within a deadline, serves files from `web/` and hands `/api/...` to the API. Details in the [HTTP report](HTTP.md). | `http_servir`, `atender`, `receber`, `enviar_tudo`, `servir_arquivo`, `caminho_seguro`, `host_permitido` |
| `Api.c` | 1295 | API router, session table, deadlines and response serialisation. | `api_tratar`, `sessao_nova`, `sessao_achar`, `escrever_fim`, `rota_*` |
| `Json.c` | 254 | Writes JSON into a self-growing buffer and reads fields from the root object. Long texts are cut between characters. | `json_abre_obj`, `json_str`, `json_ler_str`, `json_ler_arr_int` |
| `Utf8.c` | 33 | Reads and writes one Unicode character in UTF-8; anything invalid becomes `U+FFFD`. | `utf8_ler`, `utf8_escrever` |
| `Config.c` | 33 | Difficulty table. | `config_tempo_de`, `config_validar`, `config_mostrar_indicador_forca` |
| `Hash.c` | 37 | Argon2id with a random salt and constant-time comparison. | `hash_criar`, `hash_verificar`, `hash_apagar` |
| `Sha256.c` | 136 | SHA-256 (FIPS 180-4) written from scratch, used only to measure the speed of a "fast" hash. | `sha256` |
| `Aleatorio.c` | 31 | Random bytes and integers from the system's secure generator (`getentropy`). If it fails, nothing insecure takes its place. | `aleatorio_bytes`, `aleatorio_int`, `aleatorio_real` |
| `ForcaBruta.c` | 493 | Password analysis in any alphabet, common password list, speed measurement and attack simulation. | `fb_analisar`, `fb_simular`, `fb_avaliar_plano`, `fb_gerar_senha_bot` |
| `SqlSim.c` | 179 | SQL injection strategy game. | `sq_vitima_rodada`, `sq_invasor_agir`, `sq_bloqueia` |
| `DosSim.c` | 216 | Simulation of load waves. | `ds_vitima_onda`, `ds_invasor_onda`, `ds_rodar_onda`, `ds_distribuir_ataque`, `ds_vetor_mais_aberto` |
| `EngSocial.c` | 299 | Chat rules: contacts, impostor, checks, targets, suspicion and dialogue length. | `se_vitima_iniciar`, `se_vitima_responder`, `se_vitima_denunciar`, `se_invasor_iniciar`, `se_invasor_responder` |
| `AdminSim.c` | 306 | Administrator side: how well each language fits each site, budget, defence purchases and the bot's attacks, reusing the other modules' rules. | `ad_jogar`, `ad_config_valida`, `ad_adequacao`, `ad_traco`, `ad_custo` |
| `Placar.c` | 45 | Appends one line per match to `cracklab_historico.txt` and switches files every 1 MiB (local mode only). | `placar_registrar` |

### 4.2 Start-up

```mermaid
sequenceDiagram
    participant OS as Operating system
    participant M as main() — Servidor.c
    participant FB as ForcaBruta.c
    participant A as Api.c
    participant H as Http.c
    OS->>M: ./cracklab [--host] [--porta] [--web]
    M->>M: reads PORT (environment variable) and arguments
    M->>M: looks for the web/ folder (index.html)
    M->>M: checks the random number generator (without it, does not start)
    M->>FB: fb_medir_taxas()
    FB-->>M: Argon2id/s and SHA-256/s on this machine
    M->>A: api_iniciar(saveHistory = host is 127.0.0.1)
    M->>H: http_servir(host, port, folder, api_tratar)
    H->>H: socket → bind → listen → accept() loop
```

Speed is measured once, at start-up. The times shown to the player ("the attacker would need X years") are calculated from the speed **measured on the machine running the server**.

### 4.3 Match sessions

Each match is a **session** held in the server's memory. The interface receives an id and sends it back with every move.

```c
typedef struct {
    int usada;
    char id[33];             /* 128 random bits in hexadecimal */
    TipoSessao tipo;         /* S_FB_VIT, S_FB_INV, S_SQ_VIT, ... (8 types) */
    Dificuldade dif;         /* chosen by the player for this match */
    double ultimoUso;
    double prazo;            /* end of the current decision (monotonic clock) */
    char usuario[TAM_USUARIO];  /* 128 bytes: 40 letters of any alphabet */
    int registrada;
    unsigned int semente2fa;
    union { FbVitima fbv; FbInvasor fbi; SqlVitima sqv; SqlInvasor sqi;
            DosJogo ds; SeVitima sev; SeInvasor sei; } u;
} Sessao;
```

| Parameter | Value | Where |
|---|---|---|
| Maximum concurrent sessions | 4,096 | `MAX_SESSOES` in `Api.c` |
| Expiry after inactivity | 3,600 s (1 hour) | `SESSAO_EXPIRA_S` |
| Table full | The oldest finished match goes or, if there is none, the oldest one idle for over 5 minutes | `sessao_nova`, `SESSAO_EM_USO_S` |
| All in use | Nobody loses a match: the newcomer gets `503 {"erro":"lotado"}` | `sessao_nova` |
| Session id | 16 bytes from `getentropy()` → 32 hexadecimal characters | `sessao_nova` |
| Concurrency | A single `pthread_mutex_t` guards the whole table. Argon2id and the Administrator match are computed with it open | `g_trava` |
| Deadline for each decision | `now() + difficulty time + 1.5 s grace` | `definir_prazo`, `FOLGA_PRAZO` |
| Clean-up | When a slot is reused, the whole structure is wiped with `hash_apagar` | `sessao_nova` |

The deadline uses `CLOCK_MONOTONIC`, which does not change if the system clock is adjusted. A move that arrives after the deadline is treated as **time up**, even if the interface timer was tampered with.

### 4.4 Difficulty

Difficulty is chosen **in the browser** and sent in the `dificuldade` field of the request that starts each match (`dif_do_pedido` in `Api.c`). So every player has their own, even on a shared server.

| Id | Name | Time per decision | Password strength meter | Social engineering bots | Contacts | Invader's target |
|---:|---|---:|:---:|---|---:|---|
| 0 | Easy | 60 s | ✅ | Beginner | 5 | Chosen |
| 1 | Ok | 30 s | ✅ | Intermediate | 6 | Chosen |
| 2 | Hard | 10 s | ❌ | Clever | 8 | Drawn |
| 3 | Ultra Hard | 3 s | ❌ | Expert | 10 | Drawn |

Social engineering **has no timer**. There, difficulty sets how many contacts take part, the Victim's checks and lives, the bots' intelligence and whether the Invader chooses the target or gets one drawn at random.

**Social engineering settings.** The *Set up social engineering* button in Settings changes the contacts and the bots without touching the difficulty. The settings travel in the request that starts each match, and the server applies them (`ajustes_social` in `Api.c`):

| Field | Values | Automatic |
|---|---|---|
| `contatos` (contacts) | 3 to 10 (above or below that, the limit applies) | 0: the difficulty's number |
| `inteligencia` (intelligence) | 0 (beginner) to 3 (expert) | Any other value: the difficulty's |
| `dialogo` (dialogue) | 0 (short), 1 (normal) or 2 (long) | Any other value: normal |

A request without `contatos` comes from a page opened before the field existed. It plays with the texts it has: four contacts (mum, brother, friend and support) and Marina as the target.

<table>
<tr>
<td><img src="../../assets/docs/en-GB/configuracoes.png" alt="Settings screen with difficulty, social engineering, language and player name"></td>
<td><img src="../../assets/docs/en-GB/config_social.png" alt="Set up social engineering screen with contacts, bot intelligence and bot dialogue"></td>
</tr>
<tr>
<td colspan="2" align="center"><em>Figure 2 — Settings, stored in the browser, and the screen behind the Set up social engineering button.</em></td>
</tr>
</table>

### 4.5 Password hashing: Argon2id

The SHA-256 of versions 2.x was replaced by **Argon2id** (RFC 9106), winner of the Password Hashing Competition. SHA-256 stays in the project **for comparison only**.

| Parameter | In the game | In production (OWASP minimum) | Why |
|---|---|---|---|
| `t` (passes) | 2 | 2 | Each pass makes the calculation slower |
| `m` (memory) | 1 MiB (1,024 KiB) | 19 MiB (19,456 KiB) | Memory makes GPU and ASIC attacks expensive |
| `p` (parallelism) | 1 | 1 | — |
| Salt | 16 random bytes | 16 random bytes | The same password gives different hashes; pre-computed tables stop working |
| Hash length | 32 bytes | 32 bytes | — |

The game uses lighter parameters so that a match lasts seconds, but the result screen also shows the estimate with production parameters.

| Property | SHA-256 | Argon2id |
|---|---|---|
| Speed | Very fast (millions per second per core) | Deliberately slow (hundreds per second per core, with `m` = 1 MiB) |
| Memory use | Almost none | Configurable (`m`) |
| Salt | Not built in | Built into the `$argon2id$v=19$m=…,t=…,p=…$salt$hash` format |
| Suitable for storing passwords | ❌ | ✅ |

Other safeguards in `Hash.c`:

- `hash_criar` runs **one** derivation and takes both formats from it: the bytes and the `$argon2id$…` text. Without a secure salt it returns an error, and the match does not start.
- `hash_verificar` compares the result in **constant time**, so it does not reveal how many bytes matched.
- `hash_apagar` overwrites passwords in memory in a way the compiler cannot optimise away. The server wipes the buffer of every request it receives and every copy of the typed password.

### 4.6 End of match and scoreboard

When a match ends, the API response includes the `partida` (match) object. The browser adds it to the player's scoreboard.

```json
{
  "fim": true,
  "venceu": true,
  "partida": {
    "quando": 1797031809,
    "modo": 1,
    "ataque": 1,
    "dificuldade": 3,
    "venceu": true,
    "ataqueVenceu": true,
    "usuario": "ana"
  }
}
```

| Field | Meaning |
|---|---|
| `quando` | When (Unix time) |
| `modo` | Side: 0 = Victim, 1 = Invader, 2 = Administrator |
| `ataque` | Attack: 0 = Brute force, 1 = SQL injection, 2 = DoS, 3 = Social engineering |
| `dificuldade` | Difficulty: 0 = Easy, 1 = Ok, 2 = Hard, 3 = Ultra Hard |
| `venceu` | The **player** won. On the Administrator side: the bet was right; `null` with no bet |
| `ataqueVenceu` | Winning side: `true` scores for the Invader, `false` for the Victim |
| `ataques`, `aposta` | Administrator side only: the chosen attacks (1 or 2) and the bet (-1 none, 0 victim, 1 invader). Here `dificuldade` is -1 |
| `usuario` | Player name used in the match |

In local mode, the server also writes one line to `cracklab_historico.txt`:

```text
v3|1797031937|1|1|3|0|0|0.0000|-
│  │          │ │ │ │ │ │      └─ player
│  │          │ │ │ │ │ └─ points (mode-specific metric)
│  │          │ │ │ │ └─ attack won
│  │          │ │ │ └─ player won
│  │          │ │ └─ difficulty
│  │          │ └─ attack
│  │          └─ side
│  └─ date/time (Unix)
└─ format version
```

When the file reaches 1 MiB (about 20 thousand matches), it becomes `cracklab_historico.1.txt`, replacing the previous one, and a new one starts empty. The two together stay at around 2 MiB at most.

On the Administrator side the line uses side 2, the first chosen attack, difficulty -1, "player won" = the bet was right (-1 with no bet) and, as points, the budget the victim spent.

---

## 5. The four game modes

### 5.1 Brute force

**Victim:** the player creates a password while the timer runs. When it is saved, the server computes the Argon2id hash and estimates how long an attacker would need to crack it.

**Invader:** the bot creates a password and stores its Argon2id hash. The player builds an **attack plan**: which character classes and which length range to cover. Too narrow a plan may miss the password; too wide a plan takes too long.

<table>
<tr>
<td><img src="../../assets/docs/en-GB/fb_vitima_medidor.png" alt="Creating a password with the strength meter"></td>
<td><img src="../../assets/docs/en-GB/fb_vitima_resultado.png" alt="Simulated attack result with hash comparison"></td>
</tr>
<tr>
<td align="center"><em>Figure 3 — Victim: strength meter (Easy and Ok).</em></td>
<td align="center"><em>Figure 4 — Result: stored hash and Argon2id × SHA-256 comparison.</em></td>
</tr>
</table>

**Password analysis (`fb_analisar`).** It counts Unicode characters, not bytes: a Russian letter takes 2 bytes, a Japanese one 3 and an emoji 4, and each counts as one character.

| Step | What it does |
|---|---|
| Classes | Detects lowercase (26), uppercase (26), digits (10) and symbols (33), in the Latin and Cyrillic alphabets. Accented letters and letters from alphabets without capitals, such as Arabic, count as symbols. The alphabet is the sum of the classes present. |
| Large alphabets | Added to the alphabet: hiragana and katakana (83 each), ideograms (2,000), Korean syllables (2,000) and emojis (1,000). These are the characters in common use, which an attack would try first. |
| Weak patterns | Repetition (`aaaa`), sequences (`abcd`, `1234`, `9876`, `абвг`, `あいうえ`), keyboard rows (`qwerty`, `asdf`, `йцукен`), digits only. Each pattern reduces the effective combinations. |
| Common password | Compares with a list of the 122 most used passwords. It recognises capitals, accents, swaps (`P@ssw0rd`), repetition (`senhasenha`) and digits or symbols around the word (`Password2024!`). The whole list is worth about 10 thousand attempts; each decoration multiplies that by 10 at most. |
| Combinations | `alphabet ^ length`, adjusted for patterns, stored as `log10` so that a `double` does not overflow. |
| Entropy | `log2` of the effective combinations, in bits. |
| Score | 0 to 6 (strength bar) and a weak / medium / strong rating. |

**Simulation (`fb_simular`):**

```text
average time = (combinations / 2) / (measured speed × attacker multiplier)
cracked      = average time ≤ attack window
```

| Difficulty | Attacker multiplier (Victim side) |
|---|---:|
| Easy | 10⁵ |
| Ok | 10⁶ |
| Hard | 10⁷ |
| Ultra Hard | 10⁸ |

| Parameter | Victim side | Invader side |
|---|---|---|
| Attack window | 30 simulated days | 3 simulated days |
| Attacker power | Multiplier from the table above | 3 × 10⁷ |

The "combinations tested" animation uses `fracaoPercorrida` to show how far the attack got before it stopped.

### 5.2 SQL injection

A strategy game with conceptual **techniques** and **defences**, following OWASP good practice. No SQL query is ever built or run.

| Id | Technique | Damage |
|---:|---|---:|
| 0 | Login bypass | 1 |
| 1 | Union-based extraction | 2 |
| 2 | Error-based | 1 |
| 3 | Blind (true/false) | 1 |
| 4 | Time-based blind | 1 |
| 5 | Stacked queries | 2 |
| 6 | Second order | 2 |

| Id | Defence | Cost | Always blocks |
|---:|---|---:|---|
| 0 | Parameterised queries | 6 | 0, 1, 2, 3, 4, 5 |
| 1 | Parameterise internal queries | 3 | 6 |
| 2 | Generic errors | 1 | 2 |
| 3 | Least privilege | 2 | 1, 5 |
| 4 | Allow-list validation | 2 | 0, 3 |
| 5 | Web application firewall (WAF) | 2 | None: blocks 0, 1, 2 and 5 **by chance** |
| 6 | Rate limiting + monitoring | 2 | 3, 4 |
| 7 | Query timeout | 1 | 4 |

The table carries the main lesson: **parameterised queries** solve almost everything; what is left (second order) also needs internal queries to be parameterised.

| Rule | Easy | Ok | Hard | Ultra Hard |
|---|---:|---:|---:|---:|
| Victim: budget per round | 6 | 5 | 5 | 4 |
| Victim: data integrity | 4 | 4 | 5 | 5 |
| Victim: the bot aims at the gaps | 0 % | 50 % | 75 % | 100 % |
| Invader: hidden defences | 2 | 3 | 4 | 5 |
| Invader: attempts | 7 | 6 | 5 | 4 |

The Victim plays 3 rounds, with 2 bot attacks in each. Defences bought stay active until the end and unspent budget carries over. On the Invader side, the "reconnaissance" action (technique `-1`) reveals one defence but uses up an attempt.

<table>
<tr>
<td><img src="../../assets/docs/en-GB/sqli_vitima_rodada.png" alt="SQL injection, Victim side, after the first round"></td>
<td><img src="../../assets/docs/en-GB/sqli_invasor.png" alt="SQL injection, Invader side, choosing a technique"></td>
</tr>
<tr>
<td align="center"><em>Figure 5 — Victim: defences, integrity and round log.</em></td>
<td align="center"><em>Figure 6 — Invader: techniques and defences found.</em></td>
</tr>
</table>

### 5.3 DoS (denial of service)

An abstract **load × capacity** model of a fictional server. "Traffic" here is just numbers.

| Vector | Weight in the load |
|---|---:|
| Volume flood | 1.0 |
| Protocol abuse | 1.2 |
| Application overload | 1.5 |

| Defence | Cost | Mitigates volume | Mitigates protocol | Mitigates application |
|---|---:|---:|---:|---:|
| CDN with traffic scrubbing | 3 | 85 % | 40 % | 10 % |
| Firewall rules | 2 | 10 % | 80 % | 0 % |
| Rate limiting | 2 | 0 % | 10 % | 60 % |
| Page cache | 1 | 0 % | 0 % | 40 % |
| Autoscaling | 3 | — | — | — (multiplies capacity by 1.8) |
| Anti-bot challenge | 2 | 0 % | 0 % | 80 % (slightly hinders real users) |

| Rule | Value |
|---|---|
| Waves per match | 5 |
| Measurements ("ticks") per wave | 8 |
| Victim budget per wave | 7 / 6 / 6 / 6 (Easy → Ultra Hard) |
| Defending bot budget | 3 / 4 / 5 / 6 |
| Invader points per wave | 10, spread across the 3 vectors |
| Victim wins | Average availability ≥ 75 % |
| Invader wins | Average availability ≤ 60 % |
| Information about the next wave (Victim) | Easy: strength of each vector · Ok: main vector only · Hard and Ultra Hard: none |

On the Invader side, the defending bot **reacts** to what the player did in the previous wave (0 % on Easy, 50 % on Ok, 80 % on Hard, 100 % on Ultra Hard).

<p align="center"><img src="../../assets/docs/en-GB/dos_invasor.png" alt="DoS, Invader side, spreading points across vectors" width="800"></p>
<p align="center"><em>Figure 7 — DoS, Invader side: spreading the 10 points across the vectors.</em></p>

### 5.4 Social engineering

Text conversations with reply options. **There is no timer.** The number of contacts and the bots' intelligence and dialogue can be adjusted ([section 4.4](#44-difficulty)).

**Victim:** the player has a website (admin panel with a password, a 2FA code and an admin e-mail) and a phone with messages from 3 to 10 contacts, drawn from ten: mum, brother, friend, support, dad, business partner, customer, accountant, bank and delivery company. One of them is an **impostor**. The player replies, can check a contact through another channel (a limited number of times) and has to report the right impostor without giving away critical information.

| Rule | Easy | Ok | Hard | Ultra Hard |
|---|---:|---:|---:|---:|
| Contacts, on automatic | 5 | 6 | 8 | 10 |
| Checks through another channel | 3 | 2 | 1 | 1 |
| Lives (each wrong report costs one; the last one ends the match) | 2 | 2 | 1 | 1 |
| Mistakes allowed, as shown on screen | 1 | 1 | 0 | 0 |
| Chance of finding the impostor by luck alone, without reading | 100 % | 67 % | 25 % | 20 % |

| Intelligence | Impostor's messages |
|---|---|
| Beginner | Obvious |
| Intermediate | Starts out convincing and slips up when asking for something |
| Clever | Convincing to the end |
| Expert | Convincing to the end, and the real contacts open with an odd message (a red herring) |

| Dialogue | Impostor's messages | From each real contact | From the Invader to the target |
|---|---:|---:|---:|
| Short | 2 | 1 | 3 |
| Normal | 3 | 2 | 4 |
| Long | 5 | 4 | 6 |

The extra messages in "long" are small talk. On the Victim's phone they use the same texts for the impostor and for the real contact, so they don't say who is who. They only matter once the player has given away the dashboard's e-mail: from then on, telling the impostor about a habit ends the match for leaking too much information.

| Ending | Result |
|---|---|
| Reported the impostor | ✅ Victim wins |
| Gave away the password or code | ❌ Lost |
| Leaked too much information | ❌ Lost |
| Reported too many genuine contacts | ❌ Lost |

<p align="center"><img src="../../assets/docs/en-GB/se_vitima.png" alt="Social engineering, Victim side: the site dashboard and, on the phone, the supposed mum dodges the question and asks for the site email" width="800"></p>
<p align="center"><em>Figure 8 — Social engineering, Victim side: the site dashboard and the chat with the impostor posing as the mum.</em></p>

**Lines as codes.** A line's internal key says whose it is: `se.v.imp.irmao.1.o` is the second stage of the story told by the impostor posing as the brother. So the API sends, and the language files use, only a code: `se.c.7600bde7`, the 32-bit FNV-1a of the key. Each reply option is identified by its position on the screen (`slot`, from 0 to 2), which the server shuffles. The impostor's identity only comes out when the match ends or when the player spends a verification on them.

To translate or review the lines, this listing shows the code, the internal key and the text side by side:

```bash
python3 CrackLab/tests/conversas.py en-US
```

**Invader:** the roles are swapped. The player picks a disguise (Cousin Leo, Rafael from HostCloud support, or Julia from the agency) and tries to get a **target**'s verification code, choosing for each message the option that raises the least suspicion. On Easy and Ok they also choose the target. On **Hard and Ultra Hard the server draws the target**, with the same chance for everyone and even if the request names one; below the draw, the screen shows who is hardest to fool. At the end, the game shows the **red flags** the player left behind.

With *n* contacts, the possible targets are the first *n* in this list, which alternates easy and hard ones:

| Order | Target | Name in the API | Resistance | Weight on suspicion |
|---:|---|---|---:|---:|
| 1 | Marina | `marina` | 50 | ×1.00 |
| 2 | Kyle | `caio` | 10 | ×0.68 |
| 3 | Cheryl | `cida` | 90 | ×1.32 |
| 4 | Bobby | `beto` | 30 | ×0.84 |
| 5 | Olivia | `livia` | 70 | ×1.16 |
| 6 | Renata | `renata` | 100 | ×1.40 |
| 7 | Daisy | `duda` | 20 | ×0.76 |
| 8 | Oscar | `otavio` | 80 | ×1.24 |
| 9 | Sonia | `sonia` | 40 | ×0.92 |
| 10 | Hugo | `hugo` | 60 | ×1.08 |

Each message adds to the suspicion the option's value × the target's weight × the intelligence multiplier. From 45 the target is suspicious; at 100 they block the player.

| Target's intelligence | Beginner | Intermediate | Clever | Expert |
|---|---:|---:|---:|---:|
| Suspicion multiplier | 0.6 | 1.0 | 1.4 | 1.8 |
| Chance that a suspicious target checks through another channel, at the end | 0 % | 15 % | 30 % | 60 % |
| Minimum trust to get the code, short dialogue | 3 | 3 | 4 | 4 |
| Normal dialogue | 4 | 5 | 6 | 6 |
| Long dialogue | 6 | 7 | 8 | 8 |

An all-natural chat always earns the minimum trust; an all-careless one never does. But not even a natural one is a guarantee: at expert level, with normal dialogue, it ends above 45 with Olivia, Oscar, Cheryl and Renata, who may still check through another channel.

Red flags recorded (bits): new number, rush, authority, request for a code or password, emotional appeal, secrecy and out-of-character message.

<p align="center"><img src="../../assets/docs/en-GB/se_invasor.png" alt="Social engineering, Invader side: the drawn target and the list of who is hardest to fool" width="800"></p>
<p align="center"><em>Figure 9 — Social engineering, Invader side on Hard: the drawn target and, below, who is hardest to fool.</em></p>

### 5.5 Administrator side (bot versus bot)

The player doesn't play: they pick the victim's site (6 types), the language (9), up to 2 different attacks and, optionally, a bet on who wins. The difficulty in Settings doesn't apply here: both bots play at the Ok level. The server decides the whole match in one call (`POST /api/adm/partida`, in `AdminSim.c`) and returns the script; the browser (`modos/admin.js`) only animates it.

**Fit.** Each site × language pair scores 0 (poor fit), 1 (good) or 2 (ideal). The defence budget is `8 + 3 × fit + a draw from 0 to 2`.

**Language traits.** Each language has three traits from 0 to 2 that change the attack rules:

| Trait | Effect |
|---|---|
| Performance | Server capacity under DoS: ×0.75, ×1.0 or ×1.3 |
| Safe database access | Cost of parameterised queries: 6, 3 or free |
| Passwords | Cost of slow hashing (Argon2id): 2, 1 or free |

<p align="center"><img src="../../assets/docs/en-GB/adm_configuracao.png" alt="Administrator side: languages tagged as ideal, good or poor fit for a bank, and the choice of attacks" width="800"></p>
<p align="center"><em>Figure 10 — Administrator side: how well each language fits the site, and the choice of up to 2 attacks.</em></p>

**The victim's purchases.** Free defences go in first; then a priority list for the site type (each item can be skipped with a 15 % chance, so matches vary); finally whatever still fits the budget.

**The bot's attacks.**

| Attack | How it is decided |
|---|---|
| SQL injection | One reconnaissance and up to 4 attempts with the rules in `SqlSim.c`; each technique avoids defences already revealed |
| DoS | 3 waves with the rules in `DosSim.c` and capacity multiplied by performance; from the second wave on the bot may aim at the most open vector. It gets through if average availability stays below 75 % |
| Brute force | A stronger administrator password with the strong password policy; time estimated with Argon2id or SHA-256, depending on the purchase; 2FA blocks the login even when the password falls |
| Social engineering | The victim's care level = 1 + training + confirming through another channel; the chat uses the Invader mode's texts, with Marina as the target, and shows both phones |

<p align="center"><img src="../../assets/docs/en-GB/adm_partida.png" alt="Administrator side: on the left the victim's Java code, on the right the invader's terminal with the attack blocked by 2FA" width="800"></p>
<p align="center"><em>Figure 11 — The animated match: the victim codes, the invader attacks. Here the password fell, and 2FA blocked the login.</em></p>

The invader wins if at least one attack gets through. `GET /api/adm/catalogo` returns the fit table and the traits, which the set-up screen shows as *ideal*, *good* and *poor fit* tags. Invalid set-ups (site or language out of range, 0 or 3+ attacks, a repeated attack, a bet outside -1 to 1) get `400 config`.

---

## 6. Front end

### 6.1 Technologies

| Item | Choice | Reason |
|---|---|---|
| Structure | One page (`index.html`) | The C server only has to serve static files |
| JavaScript | Native ES modules (`<script type="module">`) | No framework and no build step: the same files run on the local C server and on Vercel |
| CSS | One file with variables (`--tinta`, `--defesa`, `--ataque`…) | A single theme, easy to maintain |
| Font | Chakra Petch (OFL licence), served locally | No third-party requests; compatible with the `'self'` CSP |
| Charts | SVG generated in JavaScript | No charting libraries |

### 6.2 JavaScript modules

| File | Lines | Responsibility |
|---|---:|---|
| `js/app.js` | 381 | Home menu, mode choice, settings, scoreboard screen, start-up, waiting for the server and error notices |
| `js/api.js` | 32 | API client: `api.get` and `api.post` (JSON), `ErroApi` class |
| `js/ui.js` | 101 | DOM helpers: `el`, `svg`, `limpar`, `icone`, `grupoRadio`, `Relogio` timer, `reduzMovimento` |
| `js/i18n.js` | 117 | Loads languages, translates keys (`t`), formats numbers, powers and durations |
| `js/placar.js` | 94 | The player's scoreboard in `localStorage` |
| `js/social-config.js` | 125 | Social engineering settings: the screen in Settings, what is stored and what goes in each match's request |
| `js/modos/forca.js` | 377 | Brute force (Victim and Invader) |
| `js/modos/sqli.js` | 231 | SQL injection |
| `js/modos/dos.js` | 273 | DoS, including the SVG load chart |
| `js/modos/social.js` | 456 | Social engineering: the phone with chats, and choosing or drawing the target |
| `js/modos/admin.js` | 539 | Administrator side: the set-up screen and the match animation (editor, terminal, DoS chart and phones) |
| `js/modos/admin-codigo.js` | 214 | Login-route code snippets in each of the 9 languages, shown in the victim's editor |

### 6.3 Interface start-up

```mermaid
sequenceDiagram
    participant B as Browser
    participant A as app.js
    participant S as Server (/api/estado)
    B->>A: loads index.html (introduction text already visible)
    A->>A: loads the saved language (i18n/xx.json)
    loop every 4 s, for up to 120 s
        A->>S: GET /api/estado
        alt server asleep
            S--xA: failure
            A->>B: shows "Waking up the server…"
        else server up
            S-->>A: difficulty levels + Argon2id parameters
        end
    end
    A->>A: applies the difficulty saved in the browser
    A->>B: home screen (Victim, Invader and Administrator)
```

<p align="center"><img src="../../assets/docs/en-GB/acordando.png" alt="Page showing the introduction text and the Waking up the server notice" width="800"></p>
<p align="center"><em>Figure 12 — While the server wakes up, the page shows the game introduction and a waiting notice. The introduction is static HTML in Portuguese; the notice follows the chosen language.</em></p>

### 6.4 Contract between the menu and the modes

Each mode exports `iniciar(ctx)`. The `ctx` object is built by `jogar()` in `app.js`:

| `ctx` field | Use |
|---|---|
| `main` | The `<main>` element the mode draws into |
| `lado` | Side: `'vitima'` or `'invasor'` (the Administrator side gets its own `ctx` from `telaAdmin()`, with `main`, `estado`, `usuario`, `registrarPartida`, `definirLimpeza` and navigation) |
| `estado` | Response from `/api/estado` (includes the chosen `dificuldade`) |
| `usuario` | Player name |
| `registrarPartida(partida)` | Adds the result to the scoreboard and updates the tug of war |
| `definirLimpeza(fn)` | Registers a function that stops timers when leaving |
| `voltar()`, `jogarDeNovo()`, `trocarLado()` | Navigation: back, play again, switch sides |
| `nomeDificuldade(d)`, `tempoDificuldade(d)` | Difficulty labels |
| `botoesFim()` | Standard end-of-match buttons |

### 6.5 Data stored in the browser

| `localStorage` key | Content |
|---|---|
| `cracklab.partidas` | The last **200** matches (`quando`, `modo`, `ataque`, `dificuldade`, `venceu`, `ataqueVenceu`, `usuario`; on the Administrator side also `ataques` and `aposta`) |
| `cracklab.dificuldade` | Difficulty id (0 to 3) |
| `cracklab.idioma` | Language code (e.g. `en-GB`) |
| `cracklab.usuario` | Player name |
| `cracklab.social` | Social engineering settings: `contatos` (0 = automatic), `inteligencia` (-1 = automatic) and `dialogo` |

`placar.resumo()` works out the Victim's and Invader's points, wins, losses, current streak and best streak. Administrator matches stay out of the tug of war; with a bet they count as a win or a loss, with no bet (`venceu: null`) they don't count. Old matches, saved before the Administrator side existed, go through `normalizar()` and still load. `placar.ultimas(30)` feeds the table on the scoreboard screen.

<p align="center"><img src="../../assets/docs/en-GB/placar.png" alt="Scoreboard screen with wins, win rate, streaks and recent games" width="800"></p>
<p align="center"><em>Figure 13 — Scoreboard and history, worked out in the browser.</em></p>

### 6.6 Accessibility

| Feature | Implementation |
|---|---|
| Skip to content | `.pular` link at the top of the page |
| Focus | Each screen's heading receives focus when the screen changes (`focarTitulo`) |
| Screen readers | `aria-live` on the scoreboard and counters; `role="status"` on the waiting notice; `aria-pressed` on choice buttons |
| Reduced motion | `prefers-reduced-motion` turns animations off (`reduzMovimento`) |
| Text direction | Arabic switches to `dir="rtl"` automatically |
| Page language | `<html lang>` follows the chosen language |

### 6.7 When an action fails

Each mode unlocks its own screen, with the typed password back in its field, and the top of the page shows a notice:

| Server response | Notice |
|---|---|
| None | Could not reach the server |
| `503 lotado` or `503 ocupado` | The server is full right now |
| `404 sessao` | This game is no longer on the server |
| Any other error | That action failed |

---

## 7. Languages (i18n)

Each language is a flat JSON file (`key → text`) in `web/i18n/`. Text keys come from the C code (e.g. `sq.t.3`) or from the front end itself. Social engineering lines use codes (`se.c.…`), explained in [section 5.4](#54-social-engineering).

| Code | Language | Type |
|---|---|---|
| `pt-BR` | Portuguese (Brazil) | Full (reference) |
| `pt-PT` | Portuguese (Portugal) | Variant of `pt-BR` |
| `en-US` | English (US) | Full |
| `en-GB` | English (UK) | Variant of `en-US` |
| `es-419` | Spanish (Latin America) | Full |
| `es` | Spanish (Spain) | Variant of `es-419` |
| `fr`, `de`, `it`, `nl`, `sv` | French, German, Italian, Dutch, Swedish | Full |
| `ru`, `zh`, `ja`, `ko` | Russian, Chinese, Japanese, Korean | Full |
| `ar` | Arabic | Full, right to left |

| Rule | Detail |
|---|---|
| Variants | The file declares `"_base": "en-US"` (for example) and only holds the keys that differ |
| Missing key | Falls back to English (`en-US`) |
| Lines from an earlier server | `t()` also understands the internal keys it sends: it works out the code and finds the text |
| Placeholders | `{n}`, `{s}` and so on are filled in by `t(key, params)`; they must match `pt-BR` |
| Agreement | `{g:atenta\|atento}` becomes the word that agrees with the Invader's target (feminine, then masculine). Only the texts on that side have it |
| Numbers | `fmtNum` uses the language's `Intl.NumberFormat`; large powers appear as `6.6 × 10¹⁸` |

---

## 8. Building and running

| Method | Command |
|---|---|
| CMake | `cmake -S CrackLab -B build && cmake --build build` |
| GCC only | `gcc -std=c11 -O2 -pthread -ICrackLab/third_party/argon2/include -ICrackLab/third_party/argon2/src CrackLab/*.c CrackLab/third_party/argon2/src/{argon2,core,encoding,ref,thread}.c CrackLab/third_party/argon2/src/blake2/blake2b.c -lm -o cracklab` |
| Docker | `docker build -t cracklab . && docker run -p 8080:8080 cracklab` |
| Run (local) | `./build/cracklab` and open `http://localhost:8080` |

`CMakeLists.txt` builds with `-Wall -Wextra` and produces no warnings. The command-line options are in the [HTTP report](HTTP.md#9-running-the-server).

---

## 9. Testing and verification

| Check | How it was done | Result |
|---|---|---|
| Build | CMake with `-Wall -Wextra` | No warnings |
| Every mode, on both sides | A Playwright script plays whole matches by clicking random options, in several languages and difficulty levels | Matches finish with no console errors; scoreboard updated |
| Per-match difficulty | Request with `"dificuldade": 3` | Server replies `"tempo": 3` |
| Language files | `test_interface.py` checks for missing keys, extra keys and placeholders that differ from `pt-BR` | 16 valid files |
| Container | `docker build` + `docker run -e PORT=10000` | Server starts and responds |
| End to end on the internet | `GET https://cracklab-two.vercel.app/api/estado` | Response comes from Render (`x-render-origin-server: Render`) |
| Matches on the live site, on 30/12/2026 | Playwright on `https://cracklab-two.vercel.app`: one match of each mode to the end, plus two of social engineering (as the Invader and in English) | 7 matches finished, with no console errors and no codes in place of the lines |
| Social engineering with the settings, on 01/01/2027 | Playwright: 3 and 10 contacts, invalid stored values, restoring the defaults, choosing and drawing the target, leaving mid-draw, whole matches in the three dialogue lengths and the 16 languages at 390, 820 and 1240 px | No console errors, no cut-off text and no sideways scrolling |
| Page and server from different versions, on 01/01/2027 | Playwright: the new interface with the previous server and the previous interface with the new server | Matches played to the end in both cases, with the earlier four contacts and target |
| Local-mode protection | Request with `Host: evil.com` | `403` |
| Administrator side in the browser | Playwright: animated match in pt-BR with a bet, Arabic with reduced motion, a 390 px screen, leaving mid-animation and an old scoreboard in `localStorage` | No console errors; nothing keeps running after leaving |

### 9.1 Automated tests

With the server built in `build/` (section 8):

```bash
python3 -m unittest discover -s CrackLab/tests
```

There are 72 tests. They start the server on a free port, in a temporary folder, and need no package besides Python 3. The C programs are compiled on the spot, with AddressSanitizer and UBSan when the compiler has both. Whatever the machine lacks (a C compiler, Node 22, Linux) is skipped, with the reason.

| File | What it checks |
|---|---|
| `test_unidades.py` | Runs the programs in `tests/c/`: UTF-8, JSON, random draws, hashing, SHA-256, password analysis, matches (slots, lock, whole games at the 4 levels) and HTTP (deadlines, partial sends, slots) |
| `test_engsocial.py` | Replies for each option, impostor kept secret, line codes in every language, number of contacts, intelligence, dialogue, choosing and drawing the target |
| `test_admin.py` | Administrator side: invalid set-up, winner, bet, chats, language, 2FA, catalogue |
| `test_falhas.py` | Memory, threads, secure draws or descriptors that fail; slow clients |
| `test_memoria.py` | Searches the server's memory for the password that was just typed |
| `test_texto.py` | Escaped emojis, long names in several alphabets, invalid bytes |
| `test_placar.py` | History file rotation without losing matches |
| `test_porta.py` | Accepted and refused ports, `--porta` and `PORT` |
| `test_interface.py` | Texts used by the screens, agreement with the target, settings stored in the browser, mistakes allowed on screen and in the game, password tags, compatibility with an earlier server |

The results of the latest audit, with load, memory and thread checkers and random inputs, are in the [audit report](Audit.md#6-tests).

---

## 10. Known limitations

| Limitation | Impact |
|---|---|
| Sessions live only in memory | Restarting the server ends matches in progress |
| A single process | Several copies of the server cannot run behind a load balancer without sharing sessions |
| Scoreboard in the browser | Clearing browser data wipes the scoreboard; there are no user accounts or global rankings |
| No per-IP limit | There are limits on concurrent connections (64) and open matches (4,096), but not per person. Someone who opens 4,096 matches at once can still block new ones for up to 5 minutes |
| Open source | Anyone reading the source can recompute the social engineering line codes, and the chat text itself gives hints. The codes take the answer off the network; they are not encryption |
| Scripted chats | Each contact and each disguise always has the same lines. There are 754 per language, but frequent players will end up recognising the text |
| Common passwords | The list has 122 passwords, nearly all in the Latin alphabet |
| No HTTPS of its own | On the internet, HTTPS comes from the hosting proxy |
| macOS | Not tested yet; the tests only ran on Linux |
| Simplified simulations | The numbers teach orders of magnitude; they do not reproduce real attacks |
| AI-made translations | The 15 languages other than Portuguese were translated by the AI agent and should be reviewed by native speakers |
