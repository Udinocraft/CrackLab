# 💡 CrackLab 3.0 — Inspirations Report

> Where CrackLab came from: the THC-Hydra tool, which gave it the method of the attack, and the book *Técnicas para Hackers* ("Techniques for Hackers"), by Wilson Oliveira, which gave it the vocabulary and its name.
>
> **Version:** 3.0 · **Language:** English (UK) · **Other reports:** [Code](Code.md) · [HTTP](HTTP.md) · [Vercel](Vercel.md) · [Claude Code](Claude-Code.md) · [Audit](Audit.md)

---

## 📑 Contents

1. [Summary](#1-summary)
2. [The tool: THC-Hydra](#2-the-tool-thc-hydra)
3. [What CrackLab inherited from Hydra](#3-what-cracklab-inherited-from-hydra)
4. [Defending against this attack](#4-defending-against-this-attack)
5. [The book: Técnicas para Hackers](#5-the-book-técnicas-para-hackers)
6. [From the book to the game](#6-from-the-book-to-the-game)
7. [The game of hide-and-seek](#7-the-game-of-hide-and-seek)
8. [From the inspirations to version 3.0](#8-from-the-inspirations-to-version-30)
9. [Responsible use](#9-responsible-use)
10. [Glossary](#10-glossary)
11. [Sources](#11-sources)
12. [Image credits](#12-image-credits)

---

## 1. Summary

CrackLab grew out of two references that complete each other. **THC-Hydra**, a password-testing tool, showed **how** a brute-force attack walks through the combinations until it finds the password. The book **Técnicas para Hackers – Soluções para Segurança** ("Techniques for Hackers – Security Solutions"), by Wilson Oliveira, explained **who** attacks, **why** they attack and **how** to protect yourself. It is the source of the difference between hacker and cracker, which gave the project its name.

<p align="center"><img src="../../assets/docs/en-GB/inspiracoes.webp" alt="Where CrackLab came from: on the left the THC-Hydra hydra, in the centre the game's home screen and on the right the red cover of the book Técnicas para Hackers" width="800"></p>
<p align="center"><em>Figure 1 — The two inspirations and the game: the method came from Hydra, the vocabulary came from the book.</em></p>

| | THC-Hydra | Técnicas para Hackers |
|---|---|---|
| What it is | A command-line program that tests logins on network services | A book on computer security, in Portuguese |
| Who made it | The Hacker's Choice (THC) | Wilson Oliveira, published by Centro Atlântico |
| When | 2000, still in development | January 2003 (version 2) |
| What it left in CrackLab | The idea of walking through the combinations in order until the password turns up | The concepts: hacker and cracker, types of attack and defences |
| Where it shows today | Brute force mode | In the game's name and in the themes of its modes |

A third reference, hide-and-seek, gave the matches their shape ([section 7](#7-the-game-of-hide-and-seek)).

The words of CrackLab's author quoted here come from the version 2.0 and 2.1 reports, which are still in the Git history. The facts about the tool and the book were checked on 30/12/2026 against the sources in [section 11](#11-sources).

---

## 2. The tool: THC-Hydra

<p align="center"><img src="../../assets/hydra_logo.png" alt="THC-Hydra logo: a green three-headed hydra" width="220"></p>
<p align="center"><em>Figure 2 — The THC-Hydra logo.</em></p>

### 2.1 What it is

**THC-Hydra**, or simply Hydra, tests **logins on network services**. It takes an address, usernames and candidate passwords, tries to log in and reports which combinations the service accepted. Security teams use Hydra, with permission from the system's owner, to find accounts with weak passwords before an intruder does.

The program's manual says what it is for: it gives researchers and security consultants "the possibility to show how easy it would be to gain unauthorized access from remote to a system".

| Item | Detail |
|---|---|
| Created | 2000, by The Hacker's Choice |
| Authors | van Hauser (THC) and David Maciejak |
| Language | C, the same as CrackLab's server |
| Licence | AGPL 3.0, according to the program's own notice |
| Latest stable version | 9.9, from 27/11/2026, according to Wikipedia |
| Services it tests | SSH, FTP, Telnet, HTTP and HTTPS, SMB, RDP, MySQL, PostgreSQL, SMTP, IMAP, LDAP, VNC and others |
| The authors' request | "Please do not use in military or secret service organizations, or for illegal purposes" |
| Official address | [github.com/vanhauser-thc/thc-hydra](https://github.com/vanhauser-thc/thc-hydra) |

### 2.2 Who made it

**The Hacker's Choice** (THC) is an international group founded in 1995 that publishes security research and tools. In the history told on the group's website, Hydra appears in 2000 as the "world's first parallelized network logon cracker". The name recalls exactly that: in Greek mythology, the hydra is the serpent with many heads.

### 2.3 How it works, in concept

```mermaid
flowchart LR
    C["Candidates<br/>(list or rule)"] --> H["Brain<br/>splits the work"]
    H --> T1["Head 1"]
    H --> T2["Head 2"]
    H --> TN["Head 16"]
    T1 --> S["Network service<br/>being tested"]
    T2 --> S
    TN --> S
    S -- "refused" --> H
    S -- "accepted" --> R["Warning: account<br/>with a weak password"]
```

| Part | Role |
|---|---|
| Candidates | Come from a list of likely passwords (dictionary attack) or are generated by a rule (brute force) |
| Heads | Parallel tasks, each with its own connection. There are 16 per target unless someone changes it |
| Brain | Coordinates the heads and gathers the results |
| Modules | One for each type of service. The project was designed to take new ones |

This report explains the idea and contains no Hydra commands: CrackLab's goal is to teach defence.

---

## 3. What CrackLab inherited from Hydra

### 3.1 The central idea

> From Hydra, CrackLab still inherits the central idea of the attack: systematically walking through the space of possibilities of a character set, in increasing lengths, comparing each candidate against the target.
>
> — CrackLab 2.1 report, section 4.1

In the first version of the game, from 11/11/2026, this was literal. The program tried every 1-character combination, then every 2-character one, then every 3-character one, until it found the password or worked out that it would take too long:

<table>
<tr>
<td><img src="../../assets/term_ataque_quebrado.png" alt="Terminal of the first version: lengths 1, 2 and 3 tried in order and the password abc found on attempt 729"></td>
<td><img src="../../assets/term_vitoria.png" alt="Terminal of the first version: the attack is aborted because length 5 would take too long"></td>
</tr>
<tr>
<td align="center"><em>Figure 3 — First version, in Portuguese: the password <code>abc</code> falls on attempt 729.</em></td>
<td align="center"><em>Figure 4 — A longer password makes the program give up, and the Victim wins.</em></td>
</tr>
</table>

In version 3.0 the idea became the Invader's **attack plan**. The player chooses which characters and which lengths to cover, and the server works out how many combinations that makes and how long it would take. No password is actually tried.

<p align="center"><img src="../../assets/docs/en-GB/fb_invasor_plano.png" alt="Attack plan on the Invader side: lowercase and digits, 9 characters, about 10 to the power of 14 combinations" width="800"></p>
<p align="center"><em>Figure 5 — Version 3.0: lowercase letters and digits at 9 characters are 36⁹ combinations, about 10¹⁴.</em></p>

### 3.2 Hydra and CrackLab, side by side

| Aspect | THC-Hydra | CrackLab 3.0 |
|---|---|---|
| Purpose | Professional security testing | Educational game |
| Target | Real services, reachable over the network | The password created in the match, by the player or by the bot |
| Type of attack | Online: every attempt goes to the service | Offline and simulated: it assumes the password hash has already been copied |
| How it tests | Sends each candidate to the service | Works out the number of combinations and estimates the time |
| Strategies | Dictionary, user lists and brute force | A plan by type of character and length; a list of 122 common passwords weighs on the password's rating |
| Speed | Depends on the network and on the service | Argon2id speed measured on the server, multiplied by the simulated attacker's power |
| Interface | Command line | Browser, in 16 languages |
| Risk | May only be used with permission | None: the game does not access anyone's systems |

CrackLab does not use Hydra's code and does not run the program. What came from it was the idea.

### 3.3 Online and offline attacks

This is the biggest difference between the two, and it even changes which defence works:

| | Online, as in Hydra | Offline, as in CrackLab |
|---|---|---|
| Where the password is tried | On the service, one login at a time | On the attacker's computer, against a copy of the hash |
| What limits the speed | The network and the service's rules | Only the attacker's computing power |
| The defence that helps most | Attempt limits and 2FA | A long password and a slow, salted hash (Argon2id) |
| Trying every 8-letter lowercase password | At 100 per second, about 66 years | At 10 billion per second, about 21 seconds |

The speeds in the last row are round figures, chosen only for the sum. The 10 billion per second assumes a fast hash, one not made for passwords.

### 3.4 The search space

Brute force is a sum: with **N** possible characters and passwords of length **L**, there are **N^L** combinations. CrackLab uses this formula in `fb_analisar` and `fb_avaliar_plano` ([code report](Code.md#51-brute-force)).

| Characters used | N | 4 characters | 8 characters | 12 characters |
|---|---:|---:|---:|---:|
| Digits only | 10 | 10⁴ | 10⁸ | 10¹² |
| Lowercase only | 26 | 4.6 × 10⁵ | 2.1 × 10¹¹ | 9.5 × 10¹⁶ |
| Letters and digits | 62 | 1.5 × 10⁷ | 2.2 × 10¹⁴ | 3.2 × 10²¹ |
| Letters, digits and symbols | 95 | 8.1 × 10⁷ | 6.6 × 10¹⁵ | 5.4 × 10²³ |

Twelve randomly drawn lowercase letters give 14 times more combinations than eight characters of every type. **Length beats complexity.** The sum only holds for unpredictable passwords: known words and sequences are tried first, which is why the game marks down patterns and common passwords.

---

## 4. Defending against this attack

Hydra exists to show where a defence fails. CrackLab uses the same idea to teach what works:

| Defence | What it does against brute force | Where it appears in CrackLab |
|---|---|---|
| Long, unique password | Enlarges the search space and stops one leak from opening other accounts | Brute force, Victim side: strength meter |
| Refusing common passwords | Removes what a dictionary tries first | Brute force: "common password" label |
| Attempt limits | With 5 attempts every 15 minutes, trying every 8-letter lowercase password would take more than 1 million years | SQL injection: the "Rate limiting" defence. On the Administrator side, the line enters the victim's code when they buy the defence |
| Two-factor authentication (2FA) | The password alone does not open the account | Administrator: blocks the login even after the password is found (figure 6) |
| Slow, salted hash (Argon2id) | Makes every offline attempt expensive | Brute force: the result compares Argon2id and SHA-256 |
| Strong password policy | Makes the whole team use better passwords | Administrator: a defence bought with the budget |
| Training | Keeps someone from handing over the password or the code, with no brute force at all | Social engineering. On the Administrator side, "Scam awareness training" |

<p align="center"><img src="../../assets/docs/en-GB/adm_partida.png" alt="Administrator side: the invader's terminal shows the password found and the login blocked by the 2FA code" width="800"></p>
<p align="center"><em>Figure 6 — Administrator side: the password fell in about 1.2 simulated hours, but the login asked for the 2FA code and the attack failed.</em></p>

---

## 5. The book: Técnicas para Hackers

### 5.1 The work

<p align="center"><img src="../../assets/livro_tecnicas_para_hackers.png" alt="Red cover of the book Técnicas para Hackers, Soluções para Segurança, version 2, by Wilson Oliveira, published by Centro Atlântico" width="260"></p>
<p align="center"><em>Figure 7 — Cover of version 2, by Paulo Buchinho. © Centro Atlântico, Lda., 2003.</em></p>

| Item | Detail |
|---|---|
| Title | Técnicas para Hackers – Soluções para Segurança – versão 2 ("Techniques for Hackers – Security Solutions – version 2") |
| Author | Wilson Oliveira |
| Publisher | Centro Atlântico, Vila Nova de Famalicão (Portugal), Colecção Tecnologias |
| Published | January 2003. The earlier edition, without the "version 2" mark, is from April 2000 |
| ISBN | 972-8426-63-1 |
| Size | 602 pages, with 30 chapters and 13 appendices |
| Strip on the cover | "O livro de segurança informática mais vendido em Portugal" ("The best-selling computer security book in Portugal") |

CrackLab's old reports called the book "Técnicas de Hackers". The correct title, checked against the cover and the publisher's title page, is "Técnicas **para** Hackers".

### 5.2 What CrackLab's author took from the book

> The information-security concepts behind the project were studied mainly from the Portuguese-language book "Técnicas de Hackers" by Wilson Oliveira. The book was very important in gathering the technical knowledge needed and in understanding the field's vocabulary, in particular the difference between hacker and cracker (which gave the project its name), the role of the intruder, attackers' motivations and attack methods, including password cracking by brute force.
>
> — CrackLab 2.0 report, section 5.1

### 5.3 Hacker, cracker and the game's name

Chapter 2 of the book explains that there is no intrusion without an intruder, who is usually called a hacker or a cracker. Both study the limits of a system. What changes is what they do with their discoveries:

| Word | In the book (p. 37) | In CrackLab |
|---|---|---|
| Hacker | Tests the limits of a system for study, curiosity or pleasure | The role the game proposes: understand the attack in order to defend |
| Cracker | Uses those discoveries "to harm someone financially, for their own benefit" | The first half of the name. In version 2.0, the menu opened with "VICTIM vs CRACKER" |
| Invader | Whoever gets in without permission, hacker or cracker | The attacking side, in version 1.0 and again in 3.0 |

The name joins two words: **Crack**, from *cracker*, and **Lab**, from laboratory. In the author's words, "as the project simulates precisely the attack of breaking passwords, the chosen term is the one from the criminal side of the story", and the laboratory is "a controlled experimentation environment" that touches no real system.

The book's passages quoted in this report were translated from Portuguese for this version.

---

## 6. From the book to the game

The parallel below was drawn for this report from the table of contents and the excerpt released by the publisher. It shows where the game's themes appear in the book.

| In the book | In CrackLab | Code |
|---|---|---|
| Password cracking (ch. 2, p. 40), the Crack tool (ch. 3, p. 50), Rules for Users and Passwords (ch. 4, p. 58) | Brute force | `ForcaBruta.c` |
| Cryptography (ch. 2, p. 33, and ch. 26, p. 479) | Password hash with Argon2id, and the comparison with SHA-256 | `Hash.c`, `Sha256.c` |
| DoS attacks (ch. 2, p. 38, and ch. 10, p. 223) | DoS | `DosSim.c` |
| Firewalls (ch. 13, p. 273) and IDS (ch. 14, p. 329) | Defences: firewall rules, WAF and rate limiting that alerts the team | `DosSim.c`, `SqlSim.c` |
| Spoofing (ch. 2, p. 37) and ICQ: requests from strangers and fake messages (ch. 21, pp. 398 and 401) | Social engineering | `EngSocial.c` |
| Security breaches (ch. 25, p. 477) | SQL injection | `SqlSim.c` |
| Preventing intrusions (ch. 24, p. 453): access control, security policy and training | Administrator side: the victim splits the budget between defences | `AdminSim.c` |
| Legislation (ch. 2, p. 43) | Everything simulated, and [section 9](#9-responsible-use) of this report | — |

<table>
<tr>
<td><img src="../../assets/docs/en-GB/se_vitima.png" alt="The Victim's phone with a conversation in which the supposed mother dodges the question and asks for the administrator email"></td>
<td><img src="../../assets/docs/en-GB/dos_invasor.png" alt="DoS mode, Invader side, with the points spread across the vectors"></td>
</tr>
<tr>
<td align="center"><em>Figure 8 — Social engineering: the "mum" with a new number dodges the question and asks for information. In the book, about spoofing: "the intruder convinces someone that they are something or someone they are not" (p. 37).</em></td>
<td align="center"><em>Figure 9 — DoS: load against capacity. In the book: "It is based on capacity overload or on an unexpected failure" (p. 38).</em></td>
</tr>
</table>

The book is from 2003, and security has changed. Its table of contents does not contain the terms "SQL injection" or "social engineering": those two modes follow current references, such as the OWASP recommendations, and only their subject is related to the chapters listed.

| In 2003, in the book | In 2026, in CrackLab |
|---|---|
| Conversations on ICQ (ch. 21) | Messages on a mobile phone |
| Windows 95/98, NT, 2000 and Unix (chs. 6, 7 and 28) | A server in a Linux container, in the cloud |
| SSL (ch. 17) | HTTPS with TLS, the successor to SSL, provided by Vercel and Render |
| Rules for passwords (ch. 4) | A strength meter and a password policy, plus Argon2id and 2FA |

---

## 7. The game of hide-and-seek

The version 2.x reports name one more inspiration: hide-and-seek. It explains why a match has two phases, one to prepare, against the clock, and one to hunt.

| Hide-and-seek | CrackLab |
|---|---|
| Who hides | The Victim (or the bot), who creates the password |
| The hiding place | The password: the longer and more varied, the harder to find |
| The time to hide | The timer: 60, 30, 10 or 3 seconds, depending on the difficulty |
| Who counts with eyes closed | The Invader, who does not see the password: only the hash and a few clues |
| "Ready or not, here I come!" | The attack begins |
| Finding | The password is discovered, and the Invader scores the point |
| Not finding | The attack window runs out, and the Victim scores the point |

<p align="center"><img src="../../assets/docs/en-GB/fb_vitima_medidor.png" alt="Victim side creating a password with the timer and the strength meter" width="800"></p>
<p align="center"><em>Figure 10 — Time to hide: the Victim creates the password while the timer runs.</em></p>

---

## 8. From the inspirations to version 3.0

```mermaid
flowchart LR
    H["THC-Hydra<br/>2000"] -- "method" --> V1
    L["Técnicas para Hackers<br/>2000 and 2003"] -- "vocabulary" --> V1
    V1["1.0<br/>terminal<br/>11/11/2026"] --> V2["2.0<br/>Victim vs Cracker<br/>26/11/2026"]
    V2 --> V21["2.1<br/>SHA-256<br/>01/12/2026"]
    V21 --> V3["3.0<br/>browser<br/>11/12/2026"]
    V3 --> AD["Administrator<br/>bot versus bot<br/>19/12/2026"]
```

What came from Hydra changed shape with each version:

| Version | Date | How the attack works | Password hash |
|---|---|---|---|
| 1.0 | 11/11/2026 | Really tries every combination, in increasing lengths, only against the game's own password | djb2, which is not cryptographic |
| 2.0 | 26/11/2026 | The same, now with 3 difficulty levels, 7 languages and a scoreboard | djb2 |
| 2.1 | 01/12/2026 | The same, with 4 difficulty levels, 14 languages and terminal colours | SHA-256 |
| 3.0 | 11/12/2026 | Simulated: the server works out combinations and time, without trying passwords. SQL injection, DoS and social engineering arrive | Argon2id with a salt |
| 3.0, with Administrator | 19/12/2026 | The player picks up to 2 attacks and watches bot against bot | Argon2id or SHA-256, depending on what the victim buys |

The new modes brought the game closer to the book. The terminal versions dealt only with passwords, Hydra's subject. Version 3.0 also deals with service overload, databases, fake messages and a budget for defences.

---

## 9. Responsible use

Hydra and the book deal with techniques that serve both attack and defence. What separates one use from the other is **permission**.

| Situation | Allowed? |
|---|---|
| Testing your own computer, your own network or a lab built for it | Yes |
| Testing another person's or company's system with written permission, within what was agreed | Yes |
| Testing any other system, even "just to see if it works" | No |
| Playing CrackLab | Yes: the attacks are simulated and nothing leaves the game |

Breaking into systems is a crime in much of the world. In the United Kingdom, unauthorised access is an offence under section 1 of the [Computer Misuse Act 1990](https://www.legislation.gov.uk/ukpga/1990/18/section/1). In Brazil, article 154-A of the Penal Code, created by [Law 12.737/2012](https://planalto.gov.br/ccivil_03/_Ato2011-2014/2012/Lei/L12737.htm) and amended by [Law 14.155/2021](https://planalto.gov.br/ccivil_03/_ato2019-2022/2021/lei/l14155.htm), sets 1 to 4 years' imprisonment and a fine for anyone who breaks into a device used by someone else to obtain, tamper with or destroy data without permission. This paragraph is a summary, not legal advice.

---

## 10. Glossary

| Term | Meaning |
|---|---|
| Hacker | A specialist with deep technical knowledge, driven by curiosity. May act ethically, in authorised tests |
| Cracker | Someone who breaks protections, such as passwords and systems, with unlawful intent |
| Invader | Whoever gets in without permission. In the game, the attacking side |
| Brute force | Trying the possible combinations until one works |
| Dictionary attack | Trying a list of likely passwords, such as words and passwords that have already leaked |
| Online attack | Every attempt goes through the attacked service |
| Offline attack | The attempts happen on the attacker's computer, against a copy of the hashes |
| Search space | The number of possible combinations: N^L |
| Hash | The result of a calculation that is easy to do and infeasible to undo. It is what gets stored instead of the password |
| Salt | A random value mixed with the password before hashing. It makes equal passwords produce different hashes |
| Argon2id | A hash function for passwords, slow on purpose and memory-hungry |
| 2FA | A second proof of identity besides the password, such as a code on a phone |
| Spoofing | Pretending to be another address, system or person |
| DoS | Overloading a service until it stops responding |

---

## 11. Sources

| Subject | Source |
|---|---|
| THC: foundation, and the date of Hydra | [thc.org](https://www.thc.org/) |
| Hydra: authors, licence, parallel tasks and services | [Kali Linux Tools](https://www.kali.org/tools/hydra/) |
| Hydra: what it is for | [Debian manual page](https://manpages.debian.org/hydra/hydra.1) |
| Hydra: language, heads, brain and latest version | [Wikipedia](https://en.wikipedia.org/wiki/Hydra_%28software%29) |
| Book: title page, table of contents, page numbers and quoted passages | [Excerpt released by the publisher](http://www.centroatl.pt/titulos/tecnologias/imagens/excerto-ca-hackerseseguranca-v2.pdf) (PDF, in Portuguese) |
| Book: number of pages | [National Library of Portugal](https://bibliografia.bnportugal.gov.pt/bnp/bnp.exe/registo?mfn=62231&cl=en) |
| Book: April 2000 edition | [WOOK](https://www.wook.pt/livro/tecnicas-para-hackers-solucoes-para-seguranca-wilson-oliveira/108891) |
| Words of CrackLab's author | Version 2.0 and 2.1 reports, in commits `4d41d87` and `4e4b464` |
| Old versions of the game | Code in commits `0a96a78` (1.0), `af95d06` (2.0) and `660593e` (2.1) |

---

## 12. Image credits

| Figure | Credit |
|---|---|
| 1 | Composition made for this report with the Hydra logo, CrackLab's home screen and the book cover |
| 2 | THC-Hydra logo, a project by The Hacker's Choice |
| 3 and 4 | CrackLab 1.0, in the terminal |
| 5, 6, 8, 9 and 10 | CrackLab 3.0, in the browser |
| 7 | Cover by Paulo Buchinho, © Centro Atlântico, Lda., 2003. Reproduced only to identify the work |

The rights to the Hydra logo and to the book cover remain with their owners.
