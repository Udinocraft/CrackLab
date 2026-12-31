# ▲ CrackLab 3.0 — Deployment Report (Vercel + Render)

> How CrackLab was put online: the interface on Vercel, the C server on Render, how each is configured, and the preparation for Google.
>
> **Version:** 3.0 · **Language:** English (UK) · **Other reports:** [Code](Code.md) · [HTTP](HTTP.md) · [Claude Code](Claude-Code.md) · [Audit](Audit.md) · [Inspirations](Inspirations.md)
>
> **Site:** https://cracklab-two.vercel.app

---

## 📑 Contents

1. [Summary](#1-summary)
2. [Why Vercel + Render](#2-why-vercel--render)
3. [Production architecture](#3-production-architecture)
4. [The Vercel project](#4-the-vercel-project)
5. [The vercel.json file](#5-the-verceljson-file)
6. [The server on Render](#6-the-server-on-render)
7. [Code changes for running online](#7-code-changes-for-running-online)
8. [Deployment flow](#8-deployment-flow)
9. [Google and SEO](#9-google-and-seo)
10. [Checks in production](#10-checks-in-production)
11. [Limitations and costs](#11-limitations-and-costs)
12. [Maintenance](#12-maintenance)

---

## 1. Summary

| Item | Value |
|---|---|
| Public address | `https://cracklab-two.vercel.app` |
| Interface (HTML, CSS, JS, languages) | **Vercel**, project `cracklab`, static files from the `CrackLab/web` folder |
| C server (API) | **Render**, service `cracklab-api` (Docker, free plan), `https://cracklab-api.onrender.com` |
| Link between the two | Vercel *rewrite*: `/api/*` → Render. To the browser, everything is the same domain |
| Scoreboard | In each player's browser (`localStorage`) |
| Deployment | Automatic on every merge into the GitHub `main` branch |
| Search | Site verified in Google Search Console, with a `sitemap.xml` |

---

## 2. Why Vercel + Render

The CrackLab server keeps **matches in progress in memory** (the bot's password, the hidden defences, the deadline for each move). That needs a process that **stays running** between one move and the next.

Vercel Functions (including those that run containers) are **stateless**: each request may land on a different instance, and instances shut down when there is no traffic. A match started on one instance might not exist on the next.

| Option considered | Would it work? | Reason |
|---|---|---|
| Everything on Vercel, with the C code in a container | ❌ | In-memory sessions are lost between instances and when an instance shuts down |
| Rewrite the back end in JavaScript for Vercel | ⚠️ | It would work, but the project would no longer be in C, which is the learning goal |
| Store sessions in a database (Redis etc.) | ⚠️ | Many changes to the C code and one more service to maintain |
| **Interface on Vercel + C on a service that stays running** | ✅ | The C code runs almost unchanged; Vercel serves the interface quickly and over HTTPS |

**Decisions taken with the author:**

| Question | Choice |
|---|---|
| Where does the C server run? | Outside Vercel, on a service that keeps the process running |
| Global scoreboard or per player? | **Per player**: the difficulty travels with each match, and the scoreboard and history stay in the browser |
| Which service for the C code? | **Render**: free plan, supports Docker and reads its configuration from the repository itself (`render.yaml`). The same `Dockerfile` works on Fly.io or Railway |

---

## 3. Production architecture

```mermaid
flowchart LR
    U["Player<br/>(browser)"] -- "HTTPS" --> V["Vercel<br/>cracklab-two.vercel.app"]
    V -- "/, /js/*, /css/*, /i18n/*, /img/*" --> S[("Static files<br/>CrackLab/web")]
    V -- "/api/* (rewrite)" --> R["Render<br/>cracklab-api.onrender.com"]
    R --> C["Docker container<br/>cracklab --host 0.0.0.0"]
    U -. "scoreboard, language, difficulty" .-> L[("localStorage")]
```

Because the browser only ever talks to `cracklab-two.vercel.app`:

- there is no need to configure **CORS**;
- the `connect-src 'self'` security policy still holds;
- the Render address can change without touching the JavaScript, only `vercel.json`.

---

## 4. The Vercel project

| Setting | Value |
|---|---|
| Project name | `cracklab` |
| Linked repository | `Udinocraft/CrackLab` (GitHub) |
| Production branch | `main` |
| Root Directory | `CrackLab/web` |
| Framework | None ("Other") |
| Build command | None (the files are published as they are) |
| Output directory | `.` (`CrackLab/web` itself) |
| Production domain | `cracklab-two.vercel.app` |
| Previews | One per push to other branches. The individual address of each deployment sits behind Vercel's default protection (it asks for a login); the production domain is the public address |

The project was created by the AI agent through the Vercel integration (MCP), already linked to the GitHub repository. Since then, every merge into `main` produces a production deployment, and every push to another branch produces a preview.

---

## 5. The vercel.json file

File: `CrackLab/web/vercel.json`.

```json
{
  "$schema": "https://openapi.vercel.sh/vercel.json",
  "rewrites": [
    {
      "source": "/api/:caminho*",
      "destination": "https://cracklab-api.onrender.com/api/:caminho*"
    }
  ],
  "headers": [
    {
      "source": "/(.*)",
      "headers": [
        { "key": "X-Content-Type-Options", "value": "nosniff" },
        { "key": "Referrer-Policy", "value": "no-referrer" },
        { "key": "X-Frame-Options", "value": "DENY" },
        { "key": "Content-Security-Policy", "value": "default-src 'self'; img-src 'self' data:; style-src 'self'; script-src 'self'; connect-src 'self'; frame-ancestors 'none'; base-uri 'none'; form-action 'none'" }
      ]
    }
  ]
}
```

| Part | What it does |
|---|---|
| `rewrites` | Every request to `/api/...` is passed on to Render **from inside Vercel** (`:caminho*` = the rest of the path). The browser never sees the Render address |
| `headers` | Applies the **same security headers** the C server uses locally (see the [HTTP report](HTTP.md#6-response-headers)) |

`vercel.json` is kept out of the Docker image (`.dockerignore`), so the C server does not serve it.

---

## 6. The server on Render

### 6.1 render.yaml (Blueprint)

```yaml
services:
  - type: web
    name: cracklab-api
    runtime: docker
    plan: free
    dockerfilePath: ./Dockerfile
    dockerContext: .
    healthCheckPath: /api/estado
```

| Field | Meaning |
|---|---|
| `type: web` | Web service with a public HTTPS address |
| `runtime: docker` | Built from the `Dockerfile`, with no separate build or start command |
| `plan: free` | Free plan |
| `healthCheckPath` | Render calls `/api/estado` to check that the server is up |

### 6.2 Dockerfile

A **two-stage** build: the first stage compiles, the second only carries the executable and the `web/` folder.

```dockerfile
FROM ubuntu:24.04 AS build
RUN apt-get update \
 && apt-get install -y --no-install-recommends gcc libc6-dev cmake make \
 && rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY CrackLab/ .
RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
 && cmake --build build -j"$(nproc)"

FROM ubuntu:24.04
RUN useradd --system --no-create-home --shell /usr/sbin/nologin cracklab
WORKDIR /app
COPY --from=build /src/build/cracklab /app/cracklab
COPY CrackLab/web /app/web
USER cracklab
ENV PORT=8080
EXPOSE 8080
CMD ["/app/cracklab", "--host", "0.0.0.0", "--web", "/app/web"]
```

| Precaution | Why |
|---|---|
| Two stages | The final image carries no compiler and no source code |
| Unprivileged `cracklab` user | If something goes wrong, the process is not running as root |
| `--host 0.0.0.0` | Turns on public mode (see the [HTTP report](HTTP.md#7-local-mode-and-public-mode)) |
| `PORT` | Render sets the port; the server reads the variable |
| `Dockerfile` at the repository root | It is Render's default path (`./Dockerfile`); on the first attempt the dashboard only listed files at the root |

### 6.3 Free plan

| Behaviour | Effect on the game |
|---|---|
| The service sleeps after ~15 minutes without requests | The first visit after that waits for the server to wake up (about a minute) |
| Restart on sleep or on each new deployment | Matches in progress are lost (the scoreboard in the browser is not) |

So that the player never faces an error, the interface tries `/api/estado` every 4 seconds, for up to 2 minutes, and shows the notice below:

<p align="center"><img src="../../assets/docs/en-GB/acordando.png" alt="Page with the game introduction and the notice Waking up the server" width="800"></p>
<p align="center"><em>Figure 1 — First visit while the server is asleep.</em></p>

---

## 7. Code changes for running online

| Change | Files | Reason |
|---|---|---|
| Public mode (`--host 0.0.0.0`): port from the `PORT` variable, no `Host` check, nothing written to disk | `Servidor.c`, `Http.c`, `Api.c` | The domain arrives through the proxy; the container's disk is temporary |
| Difficulty sent with every match (`"dificuldade"` in the start request) | `Api.c`, `js/modos/*.js` | A shared server cannot have one global difficulty |
| The end of a match returns the `partida` object | `Api.c` | The browser builds the scoreboard |
| Scoreboard in `localStorage` (up to 200 matches) | `js/placar.js`, `js/app.js` | Each player has their own |
| `/api/placar` and `/api/config` routes removed | `Api.c` | The scoreboard and settings moved to the browser |
| Waiting for the server ("Waking up the server…") in 16 languages | `js/app.js`, `i18n/*.json` | Render's free plan sleeps |
| `Dockerfile`, `.dockerignore`, `render.yaml`, `web/vercel.json` | root and `web/` | Hosting configuration |

Local mode is unchanged: when you run `./cracklab` on your own computer, the server checks `Host` and writes `cracklab_historico.txt`.

---

## 8. Deployment flow

```mermaid
sequenceDiagram
    participant D as Developer
    participant G as GitHub (main)
    participant V as Vercel
    participant R as Render
    D->>G: merges the pull request
    G-->>V: webhook
    G-->>R: webhook
    V->>V: publishes CrackLab/web (no build)
    R->>R: docker build + health check on /api/estado
    V-->>D: production updated at cracklab-two.vercel.app
    R-->>D: new container live
```

**The two parts are not ready at the same time.** Vercel publishes in seconds; Render only swaps the server after the Docker build, minutes later. The [audit](Audit.md) version changed the format of the social engineering lines, and the combinations were tested in the browser:

| Interface | Server | When it happens | Result |
|---|---|---|---|
| New | New | After deployment | ✅ Everything works |
| New | Previous | Between Vercel and Render being ready | ✅ Every mode works; the server fixes are not live yet |
| Previous | New | A page opened before the deployment and not reloaded | ⚠️ Social engineering and the Administrator's chats show codes instead of the lines until it is reloaded |

To undo the deployment, roll back **both parts**: the previous interface does not understand the new server's codes.

| Pull request | Content |
|---|---|
| [Udinocraft/CrackLab#4](https://github.com/Udinocraft/CrackLab/pull/4) | Interface on Vercel, server on Render, scoreboard in the browser, `Dockerfile` and `render.yaml` |
| [Udinocraft/CrackLab#5](https://github.com/Udinocraft/CrackLab/pull/5) | SEO and the Google verification file |
| [Udinocraft/CrackLab#6](https://github.com/Udinocraft/CrackLab/pull/6) | Markdown reports, in Portuguese and English |
| [Udinocraft/CrackLab#8](https://github.com/Udinocraft/CrackLab/pull/8) | Administrator side and coherent replies in social engineering |
| [Udinocraft/CrackLab#9](https://github.com/Udinocraft/CrackLab/pull/9) | Audit fixes in the server and the interface |
| [Udinocraft/CrackLab#11](https://github.com/Udinocraft/CrackLab/pull/11) | New screenshots and a sharing image with the three sides |

---

## 9. Google and SEO

The game is built by JavaScript, and the page used to start with an empty `<main>`. To help Google understand the site, the following were added:

| Item | File | Content |
|---|---|---|
| Title | `index.html` | `CrackLab — jogo educativo de cibersegurança` (the tab translates the title to match the chosen language) |
| Description | `index.html` | `<meta name="description">` with the four attacks, "free, in the browser, in 16 languages" |
| Canonical address | `index.html` | `<link rel="canonical" href="https://cracklab-two.vercel.app/">` |
| Introduction text | `index.html` | Heading, paragraph and list of the four modes inside `<main>`. The game replaces this text once the server answers |
| Open Graph / Twitter | `index.html` | Title, description and a 1200×630 image for when the link is shared |
| Structured data | `index.html` | JSON-LD of type `WebApplication`, category `EducationalApplication`, price 0, 16 languages |
| `robots.txt` | `web/robots.txt` | Allows everything and points to the sitemap |
| `sitemap.xml` | `web/sitemap.xml` | The home page |
| Verification | `web/google577af8b2c034e5db.html` | File issued by Google Search Console (do not delete) |

The static text in `index.html` is in Portuguese, the project's main language; the game itself switches to the player's language.

<p align="center"><img src="../../CrackLab/web/img/compartilhar.png" alt="CrackLab sharing image" width="600"></p>
<p align="center"><em>Figure 2 — Sharing image (<code>og:image</code>), 1200×630.</em></p>

**Steps in Google Search Console:**

| Step | Action |
|---|---|
| 1 | Add a property of type **URL prefix**: `https://cracklab-two.vercel.app/` (the "Domain" type needs DNS access, and `vercel.app` does not belong to the project) |
| 2 | Verify with the **HTML file** (`google577af8b2c034e5db.html`) |
| 3 | Under **Sitemaps**, submit `sitemap.xml` |
| 4 | Under **URL Inspection**, request indexing of the home page |
| 5 | Follow progress with the search `site:cracklab-two.vercel.app` |

---

## 10. Checks in production

Request made to the public address after deployment:

```http
GET https://cracklab-two.vercel.app/api/estado

200 OK
content-type: application/json; charset=utf-8
cache-control: no-store
content-security-policy: default-src 'self'; img-src 'self' data:; ...
x-frame-options: DENY
x-content-type-options: nosniff
referrer-policy: no-referrer
x-render-origin-server: Render
server: Vercel
```

| Header | What it proves |
|---|---|
| `server: Vercel` | The request came in through Vercel |
| `x-render-origin-server: Render` | The *rewrite* carried the request through to Render |
| `cache-control: no-store` | The response was produced by the C server (the API is never cached) |
| `content-security-policy`, `x-frame-options` | The headers from `vercel.json` were applied |

`sitemap.xml` (status 200, correct address) and the Google verification file were also checked.

In the [audit](Audit.md), on 23/12/2026 (day/month/year), the live site was checked again, with read-only requests. It was still running the version before the fixes:

| Check | Result |
|---|---|
| HTTPS | Page and API answer, and Vercel sends `strict-transport-security` (the browser then uses HTTPS only) |
| Render asleep | 12.6 s for the first answer, 0.4 s for the next |
| Another site calling the API | `OPTIONS`: `405`; plain text: `415`; no header that allows reading |
| Published interface | 37 files compared, all identical to those in `main` |

The fixes went live the same day, with the merge of [Udinocraft/CrackLab#9](https://github.com/Udinocraft/CrackLab/pull/9). On 30/12/2026 the site was checked once more, now on the current version:

| Check | Result |
|---|---|
| Published interface | 37 files compared, all identical to those in `main` |
| Server | Sends the social engineering lines as codes (`se.c.…`) and answers the Administrator routes: it is the audited version |
| Matches in a browser | 7 matches to the end, in the five modes, with no console errors and no codes in place of the lines. Social engineering was played as the Victim, in Portuguese and English, and as the Invader |
| Render asleep | 14.1 s between opening the page and the home screen appearing |

---

## 11. Limitations and costs

| Point | Status |
|---|---|
| Cost | Zero: Vercel's free plan (Hobby) and Render's free plan (Free) |
| Slow first visit | Up to ~1 minute while the Render server is asleep |
| Matches in progress | Lost if Render restarts the container |
| Usage limit | By concurrent connections (64) and open matches (4,096), not per person |
| Public Render address | `cracklab-api.onrender.com` can be called directly, without going through Vercel. The server's rules apply all the same, but a limit set only on Vercel would not |
| Vercel previews | The individual address of each deployment asks for a Vercel login; the public uses the production domain |
| Domain | `cracklab-two.vercel.app`, chosen automatically by Vercel. It can be changed, but then `index.html`, `robots.txt`, `sitemap.xml` and Search Console must be updated |

---

## 12. Maintenance

| Task | How to do it |
|---|---|
| Publish a change | Merge into `main`. Vercel and Render deploy on their own |
| The Render address changed | Update `destination` in `CrackLab/web/vercel.json` |
| Change the domain | Vercel → Settings → Domains; then update the addresses listed in section 11 |
| Check that the API is up | Open `https://cracklab-two.vercel.app/api/estado` |
| Test the container locally | `docker build -t cracklab .` and `docker run -p 8080:8080 cracklab` |
| View logs | Render dashboard (service `cracklab-api`) and Vercel dashboard (project `cracklab` → Deployments) |
