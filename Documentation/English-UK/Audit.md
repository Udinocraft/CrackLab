# 🔎 CrackLab 3.0 — Audit Report

> What the audit found in the C server and in the interface, how each problem was reproduced, fixed and tested, and what remains limited.
>
> **Version:** 3.0 · **Language:** English (UK) · **Other reports:** [Code](Code.md) · [HTTP](HTTP.md) · [Vercel](Vercel.md) · [Claude Code](Claude-Code.md) · [Inspirations](Inspirations.md)

---

## 📑 Table of contents

1. [Summary](#1-summary)
2. [How it was done](#2-how-it-was-done)
3. [The 16 problems](#3-the-16-problems)
4. [Other problems found](#4-other-problems-found)
5. [Changes by file](#5-changes-by-file)
6. [Tests](#6-tests)
7. [Interface, API and hosting](#7-interface-api-and-hosting)
8. [What remains limited](#8-what-remains-limited)
9. [Recommendations](#9-recommendations)

---

## 1. Summary

The audit started from a list of 16 problems that the author put together by analysing the server with Ghidra. All of them were confirmed in the original code and fixed there. Four more turned up along the way and were fixed too. One of them was serious: in DoS mode, the defender bot wrote past the end of an array.

| Item | Result |
|---|---|
| Problems on the list | 16 of 16 confirmed, fixed and measured again |
| Extra problems | 4 found and fixed |
| Automated tests | From 13 to 54 |
| What did not change | Architecture, libraries, look, Argon2id parameters, and the Vercel and Render set-up |
| What players notice | Passwords in any alphabet rated properly, a common password warning, error notices in the middle of a match |

---

## 2. How it was done

| Step | What was done |
|---|---|
| 1. Reproduce | A script for each problem, run against the original server |
| 2. Write the test | An automated test that fails on the original |
| 3. Fix | In the original source code, with the smallest change that removes the cause |
| 4. Measure again | The same script from step 1, against the fixed server |
| 5. Look for breakage | The full suite, the five modes played in the browser, load, memory and thread checkers, random inputs |

The measurements below come from a Linux container with 4 cores. Times vary from one machine to another; behaviour does not.

---

## 3. The 16 problems

### 3.1 Before and after

| # | Severity | Problem | Original | Fixed |
|---:|:---:|---|---|---|
| 1 | High | The API gave away the impostor | Identified in 200 of 200 matches | 0 of 200 |
| 2 | High | A match in use was wiped | The 1st match, used seconds earlier, answers `404` | It keeps answering; whoever arrives when everything is full gets `503 lotado` |
| 3 | High | Slow clients held all 64 slots | 64 still held after 35 s; normal player: 0 answers, 35 refusals | All released in 10.1 s; normal player: 26 answers, 9 refusals |
| 4 | High | Alphabets outside ASCII rated wrongly | A 24-letter Russian phrase: 9.6 bits, weak | 153.8 bits, strong |
| 5 | Medium | No deadline when sending | 8 threads stuck for the whole 75 s measured | Released in 30.2 s |
| 6 | Medium | Common passwords rated strong | `P@ssw0rd123!`: 65.7 bits, strong | 24.1 bits, weak, with a warning |
| 7 | Medium | Argon2id computed twice | 2 derivations, 1.90 ms | 1 derivation, 1.24 ms |
| 8 | Medium | Hash computed with the lock closed | Light request while 24 clients create hashes: 63.8 ms | 13.6 ms |
| 9 | Medium | The password stayed in memory | Found in 5 of 5 situations | In none |
| 10 | Medium | `rand()` when the secure draw failed | The game went on with predictable salts | The match is refused with `500` |
| 11 | Low | `/dev/urandom` opened for every draw | 949 opens in 10 Administrator matches | None |
| 12 | Low | An escaped emoji became invalid text | `\uD83D\uDE00` became 6 invalid bytes | 😀 |
| 13 | Low | Names cut in the middle of a character | A 40-letter Japanese name came back with 21 | 40 of 40 |
| 14 | Low | Unlimited history | A single file, always growing | Switches files at 1 MiB; 22,468 of 22,468 matches kept |
| 15 | Low | A slot lost when memory ran out | After 64 failures, `503` forever | It serves again |
| 16 | Low | Port `80abc` read as 80 | Accepted | Refused, with a message |

### 3.2 High severity

**1. Impostor visible in the API response** — `Api.c`, `base_conversa`

- **Cause:** each line went to the browser with the text's internal key, and the impostor's starts with `se.v.imp`. Opening the Network tab was enough. Besides that, each option's `slot` was its internal number, the same in every match.
- **Fix:** the API sends a neutral code (`se.c.7600bde7`), and the 16 language files use the same codes. `slot` is now only the position on the screen, shuffled by the server. The identity stays on the server until the match ends or the player spends a verification on that contact.
- **Test:** `test_engsocial.py`.

**2. Match in use wiped** — `Api.c`, `sessao_nova`

- **Cause:** there were 512 slots. With none free, the least recently used match went, even if its player was in the middle of it.
- **Fix:** 4,096 slots. With none free, the oldest finished match goes or, if there is none, the oldest one idle for over 5 minutes. If all are in use, nobody loses theirs: the newcomer gets `503 lotado`, and the screen asks them to wait.
- **Test:** `teste_api.c`, which fills the table and moves the clock forward.

**3. Slow clients holding the connections** — `Http.c`, `atender`

- **Cause:** the 10 s limit (`SO_RCVTIMEO`) applied to each read. One byte every few seconds renewed it forever.
- **Fix:** a total deadline of 10 s for the whole request, with non-blocking sockets and `poll()`. Whoever exceeds it gets `408 tempo` and gives the slot back. The limit of 64 connections stays.
- **Test:** `teste_http.c` and `test_falhas.py`.

**4. International characters** — `ForcaBruta.c`, `fb_analisar`

- **Cause:** characters outside ASCII counted towards the length, but not towards the number of different characters. A Russian phrase seemed to have only its spaces, and was treated as repetition.
- **Fix:** the analysis now works with Unicode characters. It counts the different ones correctly, joins what the player sees as one (a letter with a separate accent, a family emoji, a flag) and recognises sequences and keyboard rows in Russian, Arabic, Japanese and Korean. ASCII-only passwords keep the same rating, except the common ones: in 3 million passwords compared, no other rating changed.
- **Test:** `teste_senha.c`.

| Sample password | Original | Fixed |
|---|---|---|
| Russian phrase, 24 letters | 9.6 bits, weak | 153.8 bits, strong |
| Japanese phrase, 14 letters | 3.8 bits, weak | 154.7 bits, strong |
| Arabic phrase, 23 letters | 9.6 bits, weak | 116.0 bits, strong |
| Chinese phrase, 9 letters | 3.2 bits, weak | 98.9 bits, strong |
| Korean phrase, 11 letters | 3.5 bits, weak | 120.9 bits, strong |
| A single Russian word, 9 letters | 3.2 bits, weak | 42.3 bits, medium |
| Russian keyboard row, 10 letters | 3.3 bits, weak | 4.7 bits, weak |
| Portuguese phrase, 21 letters | 123.5 bits, strong | 123.5 bits, strong |

### 3.3 Medium severity

**5. No deadline when sending** — `Http.c`, `enviar_tudo`

- **Cause:** `send()` waited forever for a client that did not read the response, with the thread stuck.
- **Fix:** 30 s for each part of the response (header and body). A partial send carries on from where it stopped, `EINTR` tries again, and a `send()` that returns 0 ends the response instead of repeating forever.
- **Test:** `teste_http.c`, which replaces `send()`, `recv()` and the clock with controlled versions.

**6. Common passwords** — `ForcaBruta.c`, `fb_analisar`

- **Cause:** only length, variety and a few patterns counted. `P@ssw0rd123!` has all four character types and was rated strong.
- **Fix:** a list with the 122 most used passwords, including those of the game's languages. It recognises capitals, accents, swaps (`@` for `a`, `0` for `o`), repetition and decorations around the word. The screen shows a "common password" tag.
- **Test:** `teste_senha.c` and `test_interface.py`.

| Password | Original | Fixed |
|---|---|---|
| `Password2024!` | 85.4 bits, strong | 29.9 bits, weak |
| `Flamengo@2024` | 85.4 bits, strong | 29.9 bits, weak |
| `Senha@123456` | 46.0 bits, medium | 24.1 bits, weak |
| `Trustno1Trustno1` | 95.3 bits, strong | 13.3 bits, weak |
| `correct horse battery` | 123.5 bits, strong | 123.5 bits, strong |

**7. Argon2id computed twice** — `Hash.c`, `hash_criar`

- **Cause:** one call produced the bytes and another, with the same data, produced the `$argon2id$…` text.
- **Fix:** a single call (`argon2_hash`) returns both formats.
- **Test:** `teste_hash.c` counts the derivations, compares the two formats with each other and verifies a right and a wrong password.

**8. Hashing with the lock closed** — `Api.c`, `rota_fb_vitima_enviar` and `rota_fb_invasor_iniciar`

- **Cause:** Argon2id was computed with the global lock closed, and every other match waited.
- **Fix:** the route reserves the match under the lock, computes without it and closes it again only to store the result. The same goes for the Administrator match, which is decided in a single call.
- **Test:** `teste_api.c` proves that no hash is computed with the lock closed, and ThreadSanitizer reported no race condition.

**9. Passwords in memory** — `Http.c`, `atender`

- **Cause:** the buffer holding the request, password included, was given back to the system without being wiped.
- **Fix:** the buffer and every copy of the password are overwritten with `hash_apagar`, which the compiler cannot remove, on every path: normal response, error, broken JSON and a request abandoned halfway.
- **Test:** `test_memoria.py` searches the running server's memory for the password.

**10. Insecure draw on failure** — `Aleatorio.c`, `aleatorio_bytes`

- **Cause:** if `/dev/urandom` failed, `rand()` took over, seeded with the clock in seconds. Anyone who knew the time could repeat the same salts and ids.
- **Fix:** `getentropy()` only, with no fallback. If it fails at start-up, the server does not start; during the game, the new match is refused with `500` and the server stays up.
- **Test:** `teste_aleatorio.c` and `test_falhas.py`, which simulate the failure.

### 3.4 Low severity

**11. `/dev/urandom` opened for every draw** — `Aleatorio.c`

- **Cause:** each random number opened, read and closed the file.
- **Fix:** `getentropy()` opens no file. The system's secure generator is still the source.
- **Test:** `teste_aleatorio.c`.

**12. Escaped emojis** — `Json.c`, `ler_string`

- **Cause:** JSON writes characters outside the basic plane in two pieces (`\uD83D\uDE00`), and each was converted on its own.
- **Fix:** the two pieces form one character. A lone piece, which is not valid text, becomes `U+FFFD`.
- **Test:** `teste_json.c` and `test_texto.py`.

**13. Cutting in the middle of a character** — `Json.c`, `ler_string`

- **Cause:** long text was cut by bytes, and the name only held 63.
- **Fix:** the cut happens between characters, and the name holds 40 letters of any alphabet, the limit on the screen.
- **Test:** `teste_json.c` and `test_texto.py`.

**14. Unlimited history** — `Placar.c`, `placar_registrar`

- **Cause:** the file only grew.
- **Fix:** at 1 MiB it becomes `cracklab_historico.1.txt` and another one starts. If the switch fails, the server carries on in the same file, without losing matches.
- **Test:** `test_placar.py`.

**15. Connection counter** — `Http.c`, `http_servir`

- **Cause:** if the descriptor's `malloc` failed, the connection closed without giving the slot back.
- **Fix:** that `malloc` no longer exists, and every connection ends in the same function, which closes it and returns the slot.
- **Test:** `teste_http.c` and `test_falhas.py`, with memory and thread creation failures.

**16. Port** — `Servidor.c`, `main`

- **Cause:** `atoi()` reads the leading digits and ignores the rest.
- **Fix:** digits only, from 1 to 65535. `80abc`, `80 1`, ` 80` and `+80` are refused with a message. `--porta` still takes precedence over `PORT`.
- **Test:** `test_porta.py`.

---

## 4. Other problems found

| Problem | Where | Original | Fixed |
|---|---|---|---|
| **Write past the end of an array.** The DoS defender bot built a list of up to 10 defences in an array of 6 | `DosSim.c`, `bot_defende` | Up to 16 bytes written past the array, on the stack. It did not show with GCC. With Clang, it changed the difficulty or, with stack protection on, crashed the server | Array of the right size. The balance is the one GCC gave: with random moves, the player wins about 92%, 35%, 3% and 0% of the time, from Easy to Ultra Hard |
| The "server busy" notice almost never arrived: the connection was cut first | `Http.c`, `http_servir` | About 3 of 300 clients received the `503` | 300 of 300 |
| With no free descriptors, the server repeated `accept` non-stop | `Http.c`, `http_servir` | A whole core busy and 48.5 MB of log per second | Practically zero of both |
| If an action failed in the middle of a match, the screen locked without a word | `web/js/modos/*.js` | 13 of 13 actions tested | The screen unlocks and shows the reason in all 13 |

---

## 5. Changes by file

| File | What changed | Items |
|---|---|---|
| `Api.c`, `Api.h` | Neutral codes, `slot` by position, 4,096 slots with a reuse rule, heavy work outside the lock, refusal without a secure draw, copies of the password wiped | 1, 2, 8, 9, 10 |
| `Http.c` | Total deadlines, limited sending, slots always returned, buffer wiped, `503` delivered, a pause when out of descriptors | 3, 5, 9, 15 |
| `ForcaBruta.c`, `.h` | Unicode analysis, common passwords, patterns in other alphabets | 4, 6 |
| `Hash.c`, `.h` | A single derivation, an error without a secure salt | 7, 10 |
| `Aleatorio.c`, `.h` | `getentropy()` only | 10, 11 |
| `Json.c`, `.h` | Escaped emojis, cuts between characters | 12, 13 |
| `Utf8.c`, `.h` (new) | Reading and writing UTF-8, used by the JSON code and the password analysis | 4, 12, 13 |
| `Placar.c`, `.h` | File switch at 1 MiB, names with room for 40 letters | 13, 14 |
| `Servidor.c` | Strict port, random generator checked at start-up | 10, 16 |
| `DosSim.c` | Size of the defender bot's array | extra |
| `CMakeLists.txt`, `.gitignore` | `Utf8.c` in the build; history files kept out of Git | 4, 14 |
| `web/i18n/*.json` (16) | Lines under codes instead of internal keys, with no text changed; three new texts: common password, server full, match no longer there | 1, 2, 6 |
| `web/js/i18n.js` | Also understands the keys of an earlier server | 1 |
| `web/js/app.js` | Error notices in the middle of a match | 2, extra |
| `web/js/modos/{forca,sqli,dos,social}.js` | The screen unlocks when an action fails; common password tag | 6, extra |
| `tests/` | 41 new tests, in Python and in C | all |

Unchanged: `EngSocial.c`, `SqlSim.c`, `AdminSim.c`, `Sha256.c`, `Config.c`, the Argon2 library, the HTML, the CSS, the `Dockerfile`, `render.yaml` and `vercel.json`.

---

## 6. Tests

| Check | Result |
|---|---|
| Full suite (`python3 -m unittest discover -s CrackLab/tests`) | 54 tests, all pass |
| The new tests against the original code | Each of the 16 problems makes at least one test fail |
| Repetition, to find intermittent failures | C tests: 15 times each. API tests with random draws: 8 times each. No failures |
| Load: 30 clients playing whole matches in every mode, 8 s | Original: 4,008 requests per second, with answers in invalid text. Fixed: 6,808 per second, no unexpected answer, one history line for each match |
| AddressSanitizer, UBSan and LeakSanitizer under load | 32,585 requests, 4,843 matches: no errors, no leaks |
| ThreadSanitizer under load | 24,760 requests, 3,582 matches: no race conditions |
| Valgrind under load | 5,696 requests, 825 matches: no errors, 0 bytes lost |
| Random inputs, with the checkers on | 152,840 texts and passwords, 205,947 API calls and 92,590 malformed HTTP requests: no memory errors |
| Simulated failures | `malloc`, `getentropy`, `pthread_create` and running out of descriptors: the server refuses the request and stays up |
| Browser (Chromium) | 84 matches of the five modes, on both sides, in Portuguese, Arabic, Japanese and Russian: all of them finish, with no console errors and no raw codes on the screen |
| `Sha256.c` | Read in full and compared with Python's: 0 to 300 bytes and 1 million bytes |

---

## 7. Interface, API and hosting

The `Dockerfile` image was built and run with the limits of Render's free plan (0.1 CPU and 512 MB), behind a local server that applies `vercel.json`. The five modes worked.

| Players at the same time, under those limits | Original | Fixed |
|---|---|---|
| 20, creating passwords | Answer in 299 ms (median) | 101 ms |
| 60, creating passwords | 1,000 ms | 401 ms |

No legitimate request was cut by the 10 s deadline, and the server ended the test with 39 MB in use.

| Check | Result |
|---|---|
| CORS | The browser only talks to the Vercel domain, so there is no CORS. The C server sends no header that opens it to other sites; Vercel only opens the interface files, which are public anyway |
| Another site trying to use the API | Preflight request (`OPTIONS`): `405`. Form or plain text: `415` |
| `Host` | Checked in local mode (`403`); free in public mode, where the domain comes from the proxy |
| HTTPS | Comes from Vercel and Render. `vercel.json` calls Render over `https://`, and the interface only uses relative addresses |
| Disk | In public mode nothing is written, and the program runs without write permission |
| Live site on 23/12/2026, before the merge | Page and API answer over HTTPS, and the protections against other sites work ([details](Vercel.md#10-checks-in-production)) |
| Live site on 30/12/2026, with the fixes | Interface identical to `main`, lines sent as codes and 7 matches played to the end in the five modes, with no errors ([details](Vercel.md#10-checks-in-production)) |

**Mixed versions during deployment:** Vercel is ready minutes before Render. The new interface with the previous server works in all five modes. The opposite only happens on a page opened before the deployment: social engineering and the Administrator's chats show codes instead of the lines until the person reloads. To undo the deployment, roll back both parts together ([details](Vercel.md#8-deployment-flow)).

---

## 8. What remains limited

| Point | Status |
|---|---|
| Argon2id with 1 MiB | Kept on purpose. With the 19 MiB used in production, 64 requests at once would take about 1.2 GB, more than twice the free plan's memory |
| No HTTPS of its own | The server depends on the hosting proxy |
| Many matches at the same time | Someone who opens 4,096 matches at once still blocks new ones for up to 5 minutes. What no longer happens is losing other people's matches |
| Persistent slow clients | They lose the slot after 10 s, but can connect again. A limit per address is missing |
| Impostor | The codes take the answer off the network, but the source is open and they can be recomputed. The text and the way each contact replies still give hints, and that is part of the game |
| Common passwords | 122 passwords, 11 outside the Latin alphabet |
| Accented letters and alphabets without capitals | Counted as "symbols" in the tags on the screen |
| `Content-Length` header | Letters after the number are ignored (`12abc` counts as 12). It does no harm, because each connection serves a single request |
| macOS | Not tested yet |
| Translations of the three new texts | Made with AI, not reviewed by native speakers |

Two points that were open now have tests: simulated `malloc` and `getentropy` failures, and `Sha256.c`, read in full.

---

## 9. Recommendations

1. **A limit per address.** It is the protection still missing against someone who opens many connections or matches. The simplest place is Vercel, which sees each visitor's address; the C server only sees the proxy's. As the Render address is public, the server would also have to refuse whoever does not come through Vercel, for example with a secret in a header.
2. **Automated tests on GitHub.** The suite takes less than a minute and could check every pull request before merging.
3. **Translation review** by native speakers, starting with "common password", "server full" and "match no longer there".
4. **Compile with Clang now and then.** The write past the array only showed with it.
5. **Test on macOS** before announcing support: `getentropy()` exists there, but nobody has run it.
6. **Play on the site after the merge.** ✅ Done: the fixes entered `main` on 23/12/2026 ([Udinocraft/CrackLab#9](https://github.com/Udinocraft/CrackLab/pull/9)) and, on 30/12/2026, social engineering was played to the end on the site, on both sides. It is the mode in which the interface and the server need to be on the same version.
