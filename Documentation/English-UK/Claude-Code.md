# 🤖 CrackLab 3.0 — Claude Code Contribution Report

> What the AI agent Claude Code did in CrackLab, how it worked, which decisions stayed with the author and how the work was checked.
>
> **Version:** 3.0 · **Language:** English (UK) · **Other reports:** [Code](Code.md) · [HTTP](HTTP.md) · [Vercel](Vercel.md) · [Audit](Audit.md)

---

## 📑 Contents

1. [What Claude Code is](#1-what-claude-code-is)
2. [Division of responsibilities](#2-division-of-responsibilities)
3. [How the agent worked](#3-how-the-agent-worked)
4. [Timeline of contributions](#4-timeline-of-contributions)
5. [Technical decisions](#5-technical-decisions)
6. [Tools used by the agent](#6-tools-used-by-the-agent)
7. [Verification and testing](#7-verification-and-testing)
8. [Problems found and fixed](#8-problems-found-and-fixed)
9. [Security and ethics](#9-security-and-ethics)
10. [The agent's limits](#10-the-agents-limits)
11. [History of AI use in the project](#11-history-of-ai-use-in-the-project)
12. [Transparency](#12-transparency)

---

## 1. What Claude Code is

**Claude Code** is Anthropic's coding agent. Unlike an ordinary chat, it works **inside the project**: it reads and changes files, runs commands in the terminal, compiles, runs tests, opens a headless browser to check the screens and makes Git commits.

In CrackLab, the agent ran in a **cloud session**, in an isolated container holding a copy of the `Udinocraft/CrackLab` repository. The author talked to it in Portuguese, gave the instructions, answered the decision questions and reviewed the result.

| Item | Detail |
|---|---|
| Environment | Linux container in the cloud, with access to the GitHub repository |
| Working branch | `claude/brave-lamport-r5czuk` |
| Delivery | Commits on that branch → pull requests → **merged by the author** |
| Integrations | GitHub (commits and pull requests) and Vercel (creating and inspecting the project) |
| Conversation language | Portuguese |

---

## 2. Division of responsibilities

| Activity | Author | Claude Code |
|---|:---:|:---:|
| Game idea, educational goal and scope of version 3.0 | ✅ | |
| Choice of sides, modes, difficulty levels and languages | ✅ | |
| Architecture decisions with more than one path (e.g. where to host the C code, global or per-player scoreboard) | ✅ decides | Proposes options |
| Version 3.0 C code (HTTP server, API, simulations, Argon2id) | Review | ✅ |
| Web interface (HTML, CSS, JavaScript) | Review | ✅ |
| Translations into 15 languages | | ✅ |
| Version 3.0 README and screenshots | Review | ✅ |
| Deployment configuration (`Dockerfile`, `render.yaml`, `vercel.json`) | | ✅ |
| Creating the Vercel project | | ✅ (through the integration) |
| Creating the Render service and the Google Search Console account | ✅ | Step-by-step guide |
| SEO (metadata, sitemap, robots, sharing image) | | ✅ |
| Automated tests (browser, languages, Docker) | | ✅ |
| Play-testing and final approval | ✅ | |
| Reverse engineering of the server in Ghidra and the list of the audit's 16 problems | ✅ | |
| Reproducing, fixing and testing the 16 problems | Review | ✅ |
| Merging the pull requests into `main` | ✅ | |
| These reports | Request and review | ✅ |

---

## 3. How the agent worked

```mermaid
flowchart LR
    P["Author's request<br/>(in Portuguese)"] --> L["Reading the code<br/>and the context"]
    L --> Q{"Decision with more<br/>than one path?"}
    Q -- "yes" --> A["Question to the author<br/>with options"]
    A --> I
    Q -- "no" --> I["Implementation"]
    I --> T["Build and tests<br/>(browser, Docker, scripts)"]
    T -- "failed" --> I
    T -- "passed" --> C["Commit on the branch<br/>claude/brave-lamport-r5czuk"]
    C --> PR["Pull request"]
    PR --> M["Review and merge<br/>by the author"]
```

Rules followed during the work:

| Rule | Why |
|---|---|
| Never push straight to `main` | The author reviews everything before it enters the project |
| Pull requests only when the author asks | The author controls what becomes a proposed change |
| Ask before architecture decisions | Large changes must be the project owner's choice |
| Test before saying it works | Every delivery was compiled and tested in the browser |
| Keep everything simulated | The game teaches defence; nothing may work as a real attack tool |
| Do not expose personal data | No e-mail address or other data of the author was sent to outside services |

---

## 4. Timeline of contributions

### 4.1 Version 3.0 — from the terminal to the web

| Commit | Date | Contribution |
|---|---|---|
| `48dcdaa` | 11/12/2026 | Hash module with **Argon2id**, SHA-256 kept for comparison, and random numbers from `/dev/urandom` |
| `1f0548a` | 11/12/2026 | The C code became the **game server**, with a JSON API and the four modes on both sides |
| `ba38baf` | 11/12/2026 | **Web interface**: screens, modes and Portuguese texts |
| `7360a0e` | 11/12/2026 | Interface fixes: Invader-side background, bot level, layout adjustments |
| `1124470` | 11/12/2026 | Translations: en-US, en-GB, es-419, es, pt-PT, ar and fr |
| `a151b46` | 11/12/2026 | Translations: de and it |
| `874ab7b` | 11/12/2026 | Translations: nl and sv |
| `33fb91d` | 11/12/2026 | Translations: ru, zh, ja and ko |
| `35e8587` | 11/12/2026 | Version 3.0 README, screenshots and a fix for the duplicated "≈" in times |

Delivered in pull request [Udinocraft/CrackLab#3](https://github.com/Udinocraft/CrackLab/pull/3). Dates are in day/month/year format.

<p align="center"><img src="../../assets/docs/en-GB/modos_invasor.png" alt="Invader-side attack selection screen" width="800"></p>
<p align="center"><em>Figure 1 — Invader-side attack selection, one of the screens created in version 3.0.</em></p>

### 4.2 Going online

| Commit | Date | Contribution |
|---|---|---|
| `d2b89e9` | 11/12/2026 | Interface on Vercel and server on Render: public mode, per-match difficulty, scoreboard in the browser, waiting for the server, `Dockerfile`, `render.yaml`, `vercel.json` |
| `f4d62b1` | 12/12/2026 | Simplified `render.yaml` |
| `efb51f5` | 12/12/2026 | `Dockerfile` moved to the repository root (Render's default path) |

Delivered in pull request [Udinocraft/CrackLab#4](https://github.com/Udinocraft/CrackLab/pull/4). The `cracklab` project on Vercel was created by the agent, already linked to the repository.

### 4.3 Google

| Commit | Date | Contribution |
|---|---|---|
| `e24ab4a` | 12/12/2026 | Description, Open Graph, structured data, `robots.txt`, `sitemap.xml` and introduction text |
| `a351606` | 12/12/2026 | Google Search Console verification file |

Delivered in pull request [Udinocraft/CrackLab#5](https://github.com/Udinocraft/CrackLab/pull/5).

### 4.4 Documentation

These reports (in Portuguese and English), the screenshots in `assets/docs/` and the fix for the "null" on the Invader's DoS screen (section 8).

### 4.5 In numbers

| Measure | Value |
|---|---|
| Agent commits on `main` up to deployment | 14 |
| Pull requests | 3 (#3, #4 and #5), all merged by the author |
| Project C code in version 3.0 | 3,576 lines |
| JavaScript / CSS | 1,816 / 415 lines |
| Languages | 16 (559 text keys each) |
| Screenshots for the README and the reports | 30 (Portuguese and English) |

### 4.6 Server audit

The author analysed the server with Ghidra and listed 16 problems. The agent reproduced each one on the original code, fixed it, measured again and wrote the tests. The [audit report](Audit.md) holds the causes, the measurements and the limits that remain.

| Commit | Date | Contribution |
|---|---|---|
| `6f4d89f` | 23/12/2026 | JSON and names always in valid UTF-8, history file rotation, strict port |
| `3b8b68d` | 23/12/2026 | Passwords in any alphabet, common password list, a single Argon2id derivation, `getentropy` |
| `8c69386` | 23/12/2026 | HTTP server with total deadlines, slots always returned and the password wiped from memory |
| `445c00e` | 23/12/2026 | 4,096 slots, a match in use is never wiped, hashing outside the lock |
| `1c63d1f` | 23/12/2026 | Impostor kept secret, screens that unlock and warn when an action fails |
| `b021ed9` | 23/12/2026 | Out-of-bounds write in the DoS defender bot |

---

## 5. Technical decisions

| Decision | Alternatives considered | Choice and reason | Who decided |
|---|---|---|---|
| Password hashing | Keep SHA-256; bcrypt; scrypt; Argon2id | **Argon2id**: current OWASP recommendation, memory-hard (makes GPUs costlier) and salted | Proposed by the agent, approved by the author |
| Interface | Stay in the terminal; web framework; plain HTML/JS | **HTML/CSS/JS with no framework**: the C server serves the files with no build step | The author's request; technology chosen by the agent |
| Where the rules live | In the JavaScript; in the C code | **In the C code**: the browser neither decides who wins nor sees secrets | Agent |
| HTTP server | Ready-made library; written from scratch | **From scratch**, with POSIX and pthreads: in keeping with learning C | Agent |
| Hosting | Everything on Vercel; rewrite in JS; session database; front end on Vercel + C elsewhere | **Front end on Vercel + C elsewhere** | **Author** (question with options) |
| Scoreboard | Global on the server; per player | **Per player**, in the browser | **Author** (question with options) |
| Service for the C code | Render, Fly.io, Railway | **Render**: free plan, Docker, configuration in the repository | Agent, with the author informed |
| Texts | In the C code; in the browser | **In the browser**: the C code returns keys, the interface translates them | Agent |

---

## 6. Tools used by the agent

| Tool | Used for |
|---|---|
| Terminal (bash) | Reading the code, running commands, scripts |
| Git and GitHub | Commits, the working branch, pull requests |
| CMake and GCC | Compiling with `-Wall -Wextra` |
| Chromium + Playwright | Opening the game in a headless browser, playing whole matches, taking screenshots |
| Docker | Building and running the same image Render uses |
| Python | Validating the 16 language files; processing images (Pillow); editing files safely |
| Vercel integration (MCP) | Creating the `cracklab` project, listing deployments, checking the live site |
| pdftotext | Reading the old reports (version 2.1) before replacing them |

---

## 7. Verification and testing

| Test | What it checked | Result |
|---|---|---|
| Build | No errors and no warnings with `-Wall -Wextra` | ✅ |
| Browser "monkey" test | A Playwright script plays whole matches by clicking random options, in all 8 modes (4 attacks × 2 sides), in several languages and difficulty levels, and records console errors | ✅ Matches finish, no errors |
| Scoreboard | Each match appears in `localStorage` with the correct side, attack, difficulty and name | ✅ |
| Languages | A script compares every file with `pt-BR`: missing keys, extra keys, mismatched `{n}` placeholders | ✅ 16 valid files |
| Arabic text | Right-to-left layout | ✅ |
| Server asleep | With the API switched off, the page shows "Waking up the server…" and enters the game once the API is back | ✅ |
| Docker | `docker build` and `docker run` with `PORT=10000` | ✅ |
| Local mode | Request with `Host: evil.com` | ✅ `403` |
| Production | `/api/estado` through the Vercel domain reaches Render | ✅ |
| SEO | Title, CSP without errors alongside the JSON-LD, `robots.txt`, `sitemap.xml` and image all answering 200 | ✅ |

---

## 8. Problems found and fixed

The audit's problems are in [their own report](Audit.md). These are the ones from the development of version 3.0:

| Problem | Cause | Fix |
|---|---|---|
| Time shown as "about ≈ 10⁹ years" | Two functions each added the "approximately" | `fmtTempo` no longer adds the symbol for large powers |
| Invader-side card with the wrong background | The `lado-invasor` class is also put on `<body>` during matches, and the card selector matched both | A more specific selector: `.lado.lado-invasor` |
| "Bot level: ?" in social engineering | The level was read from a variable that changed during the match | The level is saved at the start of the match (`nivelBot`) |
| "capacity" text overlapping the DoS chart | A label drawn in the SVG on top of the legend | Label removed; the legend already explains the line |
| Extra key in `es.json` | A key that does not exist in `pt-BR` | Removed; the validator now reports extra keys |
| Player name "-" on the scoreboard | The browser scoreboard used the saved name, not the match's name | The server returns `usuario` in the `partida` object |
| Render could not find `render.yaml` | The file only existed on the branch, not on `main` | Pull request merged before setting up the Blueprint |
| Render only listed files at the root | `Dockerfile` was in `CrackLab/` | `Dockerfile` moved to the root |
| "null" next to "Free points" in DoS | DOM `append()` writes `null` as text (the `el()` helper skips it, `append` does not) | `null` replaced with `''` on both DoS screens; a scan confirmed there were no other cases |

<p align="center"><img src="../../assets/docs/en-GB/dos_invasor.png" alt="Invader DoS screen after the fix" width="800"></p>
<p align="center"><em>Figure 2 — The Invader's DoS screen after the fix: "Wave 1 of 5 · Free points: 0".</em></p>

---

## 9. Security and ethics

CrackLab teaches attacks in order to teach **defence**. From the start, the author and the agent agreed that **everything would be simulated**, and the author approved that line explicitly.

| The agent did **not** build | What it built instead |
|---|---|
| A real password-cracking engine | A mathematical estimate based on the measured Argon2id speed |
| SQL injection payloads | Techniques and defences as conceptual ids, with the OWASP block table |
| Code that generates DoS traffic | A numerical load × capacity model |
| Ready-to-use phishing templates | Fictional chats with fictional contacts, and "red flags" explained at the end |

On top of that, the server itself received real protections (see the [HTTP report](HTTP.md#8-security)): `Host` checking, JSON required on POST, path traversal blocking, size and connection limits, random session ids and security headers.

---

## 10. The agent's limits

| Limit | Consequence for the project |
|---|---|
| No access to the author's personal accounts | Creating the Render service, verifying the site with Google and merging the pull requests stayed with the author |
| The session's network only reaches some addresses | Tests of the live site were run through the Vercel integration |
| AI-made translations | The 15 languages other than Portuguese should be reviewed by native speakers |
| It does not play like a person | Automated tests make sure nothing breaks; how fun and balanced the game is was judged by the author |
| It can make mistakes | That is why all work went through testing and the author's review before merging |

---

## 11. History of AI use in the project

| Version | Tool | Role |
|---|---|---|
| 2.0 and 2.1 | Grok (xAI) | Second opinion on design decisions (e.g. replacing djb2 with SHA-256) |
| 2.0 and 2.1 | Claude (Anthropic), in chat | Writing the reports and implementing the 2.1 code changes |
| 2.0 and 2.1 | ChatGPT (OpenAI) | Organising the GitHub repository |
| **3.0** | **Claude Code (Anthropic)**, agent | Rewrite for the web, C server, translations, deployment, SEO and these reports |

In version 3.0, AI stopped being only a support chat and started working as an **agent inside the repository**, with the author always setting the direction and approving each delivery.

---

## 12. Transparency

- Every agent commit ends with a `Co-Authored-By: Claude` line, and GitHub shows Claude as a co-author.
- The pull request descriptions state that they were generated with Claude Code.
- The README has an "Artificial Intelligence" section that explains how AI was used in the project.
- This report records what the agent did and what stayed with the author.
