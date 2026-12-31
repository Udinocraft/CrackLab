# ▲ CrackLab 3.0 — Relatório de Publicação (Vercel + Render)

> Como o CrackLab foi colocado na internet: a interface na Vercel, o servidor em C no Render, a configuração de cada um e a preparação para o Google.
>
> **Versão:** 3.0 · **Idioma:** Português (Brasil) · **Outros relatórios:** [Código](Codigo.md) · [HTTP](HTTP.md) · [Claude Code](Claude-Code.md) · [Auditoria](Auditoria.md) · [Inspirações](Inspiracoes.md)
>
> **Site:** https://cracklab-two.vercel.app

---

## 📑 Índice

1. [Resumo](#1-resumo)
2. [Por que Vercel + Render](#2-por-que-vercel--render)
3. [Arquitetura em produção](#3-arquitetura-em-produção)
4. [Projeto na Vercel](#4-projeto-na-vercel)
5. [O arquivo vercel.json](#5-o-arquivo-verceljson)
6. [Servidor no Render](#6-servidor-no-render)
7. [Mudanças no código para rodar online](#7-mudanças-no-código-para-rodar-online)
8. [Fluxo de publicação](#8-fluxo-de-publicação)
9. [Google e SEO](#9-google-e-seo)
10. [Verificação em produção](#10-verificação-em-produção)
11. [Limitações e custos](#11-limitações-e-custos)
12. [Manutenção](#12-manutenção)

---

## 1. Resumo

| Item | Valor |
|---|---|
| Endereço público | `https://cracklab-two.vercel.app` |
| Interface (HTML, CSS, JS, idiomas) | **Vercel**, projeto `cracklab`, arquivos estáticos da pasta `CrackLab/web` |
| Servidor em C (API) | **Render**, serviço `cracklab-api` (Docker, plano gratuito), `https://cracklab-api.onrender.com` |
| Ligação entre os dois | *Rewrite* da Vercel: `/api/*` → Render. Para o navegador, tudo é o mesmo domínio |
| Placar | No navegador de cada jogador (`localStorage`) |
| Publicação | Automática a cada merge na branch `main` do GitHub |
| Busca | Site verificado no Google Search Console, com `sitemap.xml` |

---

## 2. Por que Vercel + Render

O servidor do CrackLab guarda as **partidas em andamento na memória** (a senha do bot, as defesas escondidas, o prazo de cada jogada). Isso exige um processo que **fique ligado** entre uma jogada e outra.

As funções da Vercel (inclusive as que rodam containers) são **sem estado**: cada pedido pode cair numa instância diferente, e as instâncias desligam quando não há tráfego. Uma partida começada numa instância poderia não existir na seguinte.

| Opção avaliada | Funcionaria? | Motivo |
|---|---|---|
| Tudo na Vercel, com o C num container | ❌ | Sessões em memória se perdem entre instâncias e quando a instância desliga |
| Reescrever o back-end em JavaScript para a Vercel | ⚠️ | Funcionaria, mas o projeto deixaria de ser em C, que é o objetivo de aprendizado |
| Guardar sessões num banco (Redis etc.) | ⚠️ | Muita mudança no C e um serviço a mais para manter |
| **Interface na Vercel + C num serviço que fica ligado** | ✅ | O C roda quase sem mudanças; a Vercel entrega a interface rápido e com HTTPS |

**Decisões tomadas com o autor:**

| Pergunta | Escolha |
|---|---|
| Onde roda o servidor em C? | Fora da Vercel, num serviço que mantém o processo ligado |
| Placar global ou por jogador? | **Por jogador**: a dificuldade vai junto com cada partida, e o placar e o histórico ficam no navegador |
| Qual serviço para o C? | **Render**: plano gratuito, suporta Docker e lê a configuração do próprio repositório (`render.yaml`). O mesmo `Dockerfile` serve para Fly.io ou Railway |

---

## 3. Arquitetura em produção

```mermaid
flowchart LR
    U["Jogador<br/>(navegador)"] -- "HTTPS" --> V["Vercel<br/>cracklab-two.vercel.app"]
    V -- "/, /js/*, /css/*, /i18n/*, /img/*" --> S[("Arquivos estáticos<br/>CrackLab/web")]
    V -- "/api/* (rewrite)" --> R["Render<br/>cracklab-api.onrender.com"]
    R --> C["Container Docker<br/>cracklab --host 0.0.0.0"]
    U -. "placar, idioma, dificuldade" .-> L[("localStorage")]
```

Como o navegador só fala com `cracklab-two.vercel.app`:

- não é preciso configurar **CORS**;
- a política de segurança `connect-src 'self'` continua valendo;
- o endereço do Render pode mudar sem mexer no JavaScript, só no `vercel.json`.

---

## 4. Projeto na Vercel

| Configuração | Valor |
|---|---|
| Nome do projeto | `cracklab` |
| Repositório ligado | `Udinocraft/CrackLab` (GitHub) |
| Branch de produção | `main` |
| Root Directory | `CrackLab/web` |
| Framework | Nenhum ("Other") |
| Comando de build | Nenhum (os arquivos são publicados como estão) |
| Pasta de saída | `.` (a própria `CrackLab/web`) |
| Domínio de produção | `cracklab-two.vercel.app` |
| Pré-visualizações | Uma por push em outras branches. Os endereços individuais de cada publicação ficam atrás da proteção padrão da Vercel (pedem login); o domínio de produção é o endereço público |

O projeto foi criado pelo agente de IA através da integração da Vercel (MCP), já ligado ao repositório do GitHub. Desde então, cada merge na `main` gera uma publicação de produção, e cada push em outra branch gera uma pré-visualização.

---

## 5. O arquivo vercel.json

Arquivo: `CrackLab/web/vercel.json`.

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

| Parte | O que faz |
|---|---|
| `rewrites` | Todo pedido para `/api/...` é repassado ao Render **por dentro da Vercel**. O navegador não vê o endereço do Render |
| `headers` | Aplica os **mesmos cabeçalhos de segurança** que o servidor em C usa localmente (ver [relatório HTTP](HTTP.md#6-cabeçalhos-de-resposta)) |

O `vercel.json` fica fora da imagem Docker (`.dockerignore`), então o servidor em C não o entrega.

---

## 6. Servidor no Render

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

| Campo | Significado |
|---|---|
| `type: web` | Serviço web com endereço público HTTPS |
| `runtime: docker` | Montado a partir do `Dockerfile`, sem comando de build ou de start separado |
| `plan: free` | Plano gratuito |
| `healthCheckPath` | O Render chama `/api/estado` para saber se o servidor está no ar |

### 6.2 Dockerfile

Construção em **dois estágios**: o primeiro compila, o segundo só leva o executável e a pasta `web/`.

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

| Cuidado | Por quê |
|---|---|
| Dois estágios | A imagem final não leva compilador nem código-fonte |
| Usuário `cracklab` sem privilégios | Se algo der errado, o processo não roda como root |
| `--host 0.0.0.0` | Liga o modo público (ver [relatório HTTP](HTTP.md#7-modo-local-e-modo-público)) |
| `PORT` | O Render define a porta; o servidor lê a variável |
| `Dockerfile` na raiz do repositório | É o caminho padrão do Render (`./Dockerfile`); na primeira tentativa, o painel só listava arquivos da raiz |

### 6.3 Plano gratuito

| Comportamento | Efeito no jogo |
|---|---|
| O serviço dorme depois de ~15 minutos sem pedidos | A primeira visita depois disso espera o servidor acordar (perto de um minuto) |
| Reinício ao dormir ou a cada nova publicação | Partidas em andamento são perdidas (o placar no navegador não) |

Para não deixar o jogador diante de um erro, a interface tenta `/api/estado` a cada 4 segundos, por até 2 minutos, mostrando o aviso abaixo:

<p align="center"><img src="../../assets/docs/pt-BR/acordando.png" alt="Página com a apresentação do jogo e o aviso Ligando o servidor" width="800"></p>
<p align="center"><em>Figura 1 — Primeira visita com o servidor dormindo.</em></p>

---

## 7. Mudanças no código para rodar online

| Mudança | Arquivos | Motivo |
|---|---|---|
| Modo público (`--host 0.0.0.0`): porta pela variável `PORT`, sem conferir `Host`, sem gravar em disco | `Servidor.c`, `Http.c`, `Api.c` | O domínio chega pelo proxy; o disco do container é temporário |
| Dificuldade enviada em cada partida (`"dificuldade"` no pedido de início) | `Api.c`, `js/modos/*.js` | Um servidor compartilhado não pode ter uma dificuldade global |
| Fim da partida devolve o objeto `partida` | `Api.c` | O navegador monta o placar |
| Placar no `localStorage` (até 200 partidas) | `js/placar.js`, `js/app.js` | Cada jogador tem o seu |
| Rotas `/api/placar` e `/api/config` removidas | `Api.c` | O placar e a configuração passaram para o navegador |
| Espera pelo servidor ("Ligando o servidor…") em 16 idiomas | `js/app.js`, `i18n/*.json` | Plano gratuito do Render dorme |
| `Dockerfile`, `.dockerignore`, `render.yaml`, `web/vercel.json` | raiz e `web/` | Configuração da hospedagem |

O modo local continua igual: rodando `./cracklab` no computador, o servidor confere o `Host` e grava `cracklab_historico.txt`.

---

## 8. Fluxo de publicação

```mermaid
sequenceDiagram
    participant D as Desenvolvedor
    participant G as GitHub (main)
    participant V as Vercel
    participant R as Render
    D->>G: merge do pull request
    G-->>V: webhook
    G-->>R: webhook
    V->>V: publica CrackLab/web (sem build)
    R->>R: docker build + health check em /api/estado
    V-->>D: produção atualizada em cracklab-two.vercel.app
    R-->>D: novo container no ar
```

**As duas partes não ficam prontas juntas.** A Vercel publica em segundos; o Render só troca o servidor depois do build do Docker, minutos mais tarde. A versão da [auditoria](Auditoria.md) mudou o formato das falas da engenharia social, e as combinações foram testadas no navegador:

| Interface | Servidor | Quando acontece | Resultado |
|---|---|---|---|
| Nova | Novo | Depois da publicação | ✅ Tudo funciona |
| Nova | Anterior | Entre a Vercel e o Render ficarem prontos | ✅ Todos os modos funcionam; as correções do servidor ainda não valem |
| Anterior | Novo | Página aberta antes da publicação e não recarregada | ⚠️ A engenharia social e as conversas do Administrador mostram códigos no lugar das falas até recarregar |

Para desfazer a publicação, volte **as duas partes**: a interface anterior não entende os códigos do servidor novo.

| Pull request | Conteúdo |
|---|---|
| [Udinocraft/CrackLab#4](https://github.com/Udinocraft/CrackLab/pull/4) | Interface na Vercel, servidor no Render, placar no navegador, `Dockerfile` e `render.yaml` |
| [Udinocraft/CrackLab#5](https://github.com/Udinocraft/CrackLab/pull/5) | SEO e arquivo de verificação do Google |
| [Udinocraft/CrackLab#6](https://github.com/Udinocraft/CrackLab/pull/6) | Relatórios em Markdown, em português e inglês |
| [Udinocraft/CrackLab#8](https://github.com/Udinocraft/CrackLab/pull/8) | Lado Administrador e respostas coerentes na engenharia social |
| [Udinocraft/CrackLab#9](https://github.com/Udinocraft/CrackLab/pull/9) | Correções da auditoria no servidor e na interface |
| [Udinocraft/CrackLab#11](https://github.com/Udinocraft/CrackLab/pull/11) | Capturas novas e imagem de compartilhamento com os três lados |

---

## 9. Google e SEO

O jogo é montado por JavaScript, e a página começava com o `<main>` vazio. Para o Google entender o site, foram adicionados:

| Item | Arquivo | Conteúdo |
|---|---|---|
| Título | `index.html` | `CrackLab — jogo educativo de cibersegurança` (a aba traduz o título conforme o idioma) |
| Descrição | `index.html` | `<meta name="description">` com os quatro ataques, "grátis, no navegador, em 16 idiomas" |
| Endereço canônico | `index.html` | `<link rel="canonical" href="https://cracklab-two.vercel.app/">` |
| Texto de apresentação | `index.html` | Título, parágrafo e lista dos quatro modos dentro do `<main>`. O jogo substitui esse texto quando o servidor responde |
| Open Graph / Twitter | `index.html` | Título, descrição e imagem 1200×630 para quando o link é compartilhado |
| Dados estruturados | `index.html` | JSON-LD do tipo `WebApplication`, categoria `EducationalApplication`, preço 0, 16 idiomas |
| `robots.txt` | `web/robots.txt` | Permite tudo e aponta o sitemap |
| `sitemap.xml` | `web/sitemap.xml` | A página inicial |
| Verificação | `web/google577af8b2c034e5db.html` | Arquivo enviado pelo Google Search Console (não apagar) |

<p align="center"><img src="../../CrackLab/web/img/compartilhar.png" alt="Imagem de compartilhamento do CrackLab" width="600"></p>
<p align="center"><em>Figura 2 — Imagem de compartilhamento (<code>og:image</code>), 1200×630.</em></p>

**Passos no Google Search Console:**

| Passo | Ação |
|---|---|
| 1 | Adicionar propriedade do tipo **Prefixo do URL**: `https://cracklab-two.vercel.app/` (o tipo "Domínio" exige DNS, e `vercel.app` não pertence ao projeto) |
| 2 | Verificar pelo **arquivo HTML** (`google577af8b2c034e5db.html`) |
| 3 | Em **Sitemaps**, enviar `sitemap.xml` |
| 4 | Em **Inspeção de URL**, solicitar a indexação da página inicial |
| 5 | Acompanhar com a busca `site:cracklab-two.vercel.app` |

---

## 10. Verificação em produção

Pedido feito ao endereço público depois da publicação:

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

| Cabeçalho | O que comprova |
|---|---|
| `server: Vercel` | O pedido entrou pela Vercel |
| `x-render-origin-server: Render` | O *rewrite* levou o pedido até o Render |
| `cache-control: no-store` | Resposta gerada pelo servidor em C (API nunca em cache) |
| `content-security-policy`, `x-frame-options` | Cabeçalhos do `vercel.json` aplicados |

Também foram conferidos `sitemap.xml` (status 200, endereço correto) e o arquivo de verificação do Google.

Na [auditoria](Auditoria.md), em 23/12/2026, o site no ar foi conferido de novo, só com consultas de leitura. Ele ainda rodava a versão anterior às correções:

| Verificação | Resultado |
|---|---|
| HTTPS | Página e API respondem, e a Vercel manda `strict-transport-security` (o navegador passa a usar só HTTPS) |
| Render dormindo | 12,6 s na primeira resposta, 0,4 s na seguinte |
| Outro site chamando a API | `OPTIONS`: `405`; texto simples: `415`; nenhum cabeçalho que libere a leitura |
| Interface publicada | 37 arquivos comparados, todos iguais aos da `main` |

As correções entraram no ar no mesmo dia, com o merge de [Udinocraft/CrackLab#9](https://github.com/Udinocraft/CrackLab/pull/9). Em 30/12/2026 o site foi conferido outra vez, já na versão atual:

| Verificação | Resultado |
|---|---|
| Interface publicada | 37 arquivos comparados, todos iguais aos da `main` |
| Servidor | Manda as falas da engenharia social em código (`se.c.…`) e atende as rotas do Administrador: é a versão da auditoria |
| Partidas num navegador | 7 partidas até o fim, nos cinco modos, sem erro no console e sem código no lugar das falas. A engenharia social foi jogada como Vítima, em português e em inglês, e como Invasor |
| Render dormindo | 14,1 s entre abrir a página e a tela inicial aparecer |

---

## 11. Limitações e custos

| Ponto | Situação |
|---|---|
| Custo | Zero: plano gratuito da Vercel (Hobby) e do Render (Free) |
| Primeira visita lenta | Até ~1 minuto quando o servidor do Render está dormindo |
| Partidas em andamento | Perdidas se o Render reiniciar o container |
| Limite de uso | Por conexões simultâneas (64) e partidas abertas (4.096), não por pessoa |
| Endereço do Render público | Dá para chamar `cracklab-api.onrender.com` direto, sem passar pela Vercel. As regras do servidor valem do mesmo jeito, mas um limite criado só na Vercel não valeria |
| Pré-visualizações da Vercel | Os endereços individuais de cada publicação pedem login da Vercel; o público usa o domínio de produção |
| Domínio | `cracklab-two.vercel.app`, escolhido automaticamente pela Vercel. Pode ser trocado, mas aí é preciso atualizar `index.html`, `robots.txt`, `sitemap.xml` e o Search Console |

---

## 12. Manutenção

| Tarefa | Como fazer |
|---|---|
| Publicar uma mudança | Merge na `main`. Vercel e Render publicam sozinhos |
| O endereço do Render mudou | Atualizar o `destination` em `CrackLab/web/vercel.json` |
| Trocar o domínio | Vercel → Settings → Domains; depois atualizar os endereços citados na seção 11 |
| Ver se a API está no ar | Abrir `https://cracklab-two.vercel.app/api/estado` |
| Testar o container localmente | `docker build -t cracklab .` e `docker run -p 8080:8080 cracklab` |
| Ver logs | Painel do Render (serviço `cracklab-api`) e painel da Vercel (projeto `cracklab` → Deployments) |
