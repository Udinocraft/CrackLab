# 🤖 CrackLab 3.0 — Relatório da Contribuição do Claude Code

> O que o agente de IA Claude Code fez no CrackLab, como trabalhou, quais decisões ficaram com o autor e como o trabalho foi verificado.
>
> **Versão:** 3.0 · **Idioma:** Português (Brasil) · **Outros relatórios:** [Código](Codigo.md) · [HTTP](HTTP.md) · [Vercel](Vercel.md) · [Auditoria](Auditoria.md)

---

## 📑 Índice

1. [O que é o Claude Code](#1-o-que-é-o-claude-code)
2. [Divisão de responsabilidades](#2-divisão-de-responsabilidades)
3. [Como o agente trabalhou](#3-como-o-agente-trabalhou)
4. [Linha do tempo das contribuições](#4-linha-do-tempo-das-contribuições)
5. [Decisões técnicas](#5-decisões-técnicas)
6. [Ferramentas usadas pelo agente](#6-ferramentas-usadas-pelo-agente)
7. [Verificação e testes](#7-verificação-e-testes)
8. [Problemas encontrados e corrigidos](#8-problemas-encontrados-e-corrigidos)
9. [Segurança e ética](#9-segurança-e-ética)
10. [Limites do agente](#10-limites-do-agente)
11. [Histórico do uso de IA no projeto](#11-histórico-do-uso-de-ia-no-projeto)
12. [Transparência](#12-transparência)

---

## 1. O que é o Claude Code

O **Claude Code** é o agente de programação da Anthropic. Diferente de um chat comum, ele trabalha **dentro do projeto**: lê e altera arquivos, roda comandos no terminal, compila, executa testes, abre um navegador sem interface para conferir as telas e faz commits no Git.

No CrackLab, o agente rodou numa **sessão na nuvem**, num container isolado com uma cópia do repositório `Udinocraft/CrackLab`. O autor conversou com ele em português, deu as instruções, respondeu às perguntas de decisão e revisou o resultado.

| Item | Detalhe |
|---|---|
| Ambiente | Container Linux na nuvem, com acesso ao repositório do GitHub |
| Branch de trabalho | `claude/brave-lamport-r5czuk` |
| Entrega | Commits nessa branch → pull requests → **merge feito pelo autor** |
| Integrações | GitHub (commits e pull requests) e Vercel (criação e consulta do projeto) |
| Idioma da conversa | Português |

---

## 2. Divisão de responsabilidades

| Atividade | Autor | Claude Code |
|---|:---:|:---:|
| Ideia do jogo, objetivo educativo e escopo da versão 3.0 | ✅ | |
| Escolha de lados, modos, dificuldades e idiomas | ✅ | |
| Decisões de arquitetura com mais de um caminho (ex.: onde hospedar o C, placar global ou por jogador) | ✅ decide | Propõe opções |
| Código C da versão 3.0 (servidor HTTP, API, simulações, Argon2id) | Revisão | ✅ |
| Interface web (HTML, CSS, JavaScript) | Revisão | ✅ |
| Traduções para 15 idiomas | | ✅ |
| README da versão 3.0 e capturas de tela | Revisão | ✅ |
| Configuração de publicação (`Dockerfile`, `render.yaml`, `vercel.json`) | | ✅ |
| Criação do projeto na Vercel | | ✅ (via integração) |
| Criação do serviço no Render e conta no Google Search Console | ✅ | Passo a passo |
| SEO (metadados, sitemap, robots, imagem de compartilhamento) | | ✅ |
| Testes automatizados (navegador, idiomas, Docker) | | ✅ |
| Testes jogando e aprovação final | ✅ | |
| Engenharia reversa do servidor no Ghidra e lista dos 16 problemas da auditoria | ✅ | |
| Reprodução, correção e testes dos 16 problemas | Revisão | ✅ |
| Merge dos pull requests na `main` | ✅ | |
| Estes relatórios | Pedido e revisão | ✅ |

---

## 3. Como o agente trabalhou

```mermaid
flowchart LR
    P["Pedido do autor<br/>(em português)"] --> L["Leitura do código<br/>e do contexto"]
    L --> Q{"Decisão com mais<br/>de um caminho?"}
    Q -- "sim" --> A["Pergunta ao autor<br/>com opções"]
    A --> I
    Q -- "não" --> I["Implementação"]
    I --> T["Compilação e testes<br/>(navegador, Docker, scripts)"]
    T -- "falhou" --> I
    T -- "passou" --> C["Commit na branch<br/>claude/brave-lamport-r5czuk"]
    C --> PR["Pull request"]
    PR --> M["Revisão e merge<br/>pelo autor"]
```

Regras seguidas durante o trabalho:

| Regra | Por quê |
|---|---|
| Nunca enviar direto para a `main` | O autor revisa tudo antes de entrar no projeto |
| Pull request só quando o autor pede | O autor controla o que vira proposta de mudança |
| Perguntar antes de decisões de arquitetura | Mudanças grandes têm de ser escolha do dono do projeto |
| Testar antes de dizer que funciona | Cada entrega foi compilada e testada no navegador |
| Manter tudo simulado | O jogo ensina defesa; nada pode funcionar como ferramenta de ataque real |
| Não expor dados pessoais | Nenhum e-mail ou dado do autor foi enviado a serviços externos |

---

## 4. Linha do tempo das contribuições

### 4.1 Versão 3.0 — do terminal para a web

| Commit | Data | Contribuição |
|---|---|---|
| `48dcdaa` | 11/12/2026 | Módulo de hash com **Argon2id**, SHA-256 mantido para comparação e números aleatórios de `/dev/urandom` |
| `1f0548a` | 11/12/2026 | O código C virou o **servidor do jogo**, com API JSON e os quatro modos nos dois lados |
| `ba38baf` | 11/12/2026 | **Interface web**: telas, modos e textos em português |
| `7360a0e` | 11/12/2026 | Correções de interface: fundo do lado Invasor, nível do bot, ajustes de layout |
| `1124470` | 11/12/2026 | Traduções: en-US, en-GB, es-419, es, pt-PT, ar e fr |
| `a151b46` | 11/12/2026 | Traduções: de e it |
| `874ab7b` | 11/12/2026 | Traduções: nl e sv |
| `33fb91d` | 11/12/2026 | Traduções: ru, zh, ja e ko |
| `35e8587` | 11/12/2026 | README da versão 3.0, capturas de tela e correção do "≈" duplicado nos tempos |

Entregue no pull request [Udinocraft/CrackLab#3](https://github.com/Udinocraft/CrackLab/pull/3).

<p align="center"><img src="../../assets/docs/pt-BR/modos_invasor.png" alt="Tela de escolha de ataque do lado Invasor" width="800"></p>
<p align="center"><em>Figura 1 — Escolha de ataque do lado Invasor, uma das telas criadas na versão 3.0.</em></p>

### 4.2 Publicação na internet

| Commit | Data | Contribuição |
|---|---|---|
| `d2b89e9` | 11/12/2026 | Interface na Vercel e servidor no Render: modo público, dificuldade por partida, placar no navegador, espera pelo servidor, `Dockerfile`, `render.yaml`, `vercel.json` |
| `f4d62b1` | 12/12/2026 | `render.yaml` simplificado |
| `efb51f5` | 12/12/2026 | `Dockerfile` movido para a raiz do repositório (caminho padrão do Render) |

Entregue no pull request [Udinocraft/CrackLab#4](https://github.com/Udinocraft/CrackLab/pull/4). O projeto `cracklab` na Vercel foi criado pelo agente, já ligado ao repositório.

### 4.3 Google

| Commit | Data | Contribuição |
|---|---|---|
| `e24ab4a` | 12/12/2026 | Descrição, Open Graph, dados estruturados, `robots.txt`, `sitemap.xml` e texto de apresentação |
| `a351606` | 12/12/2026 | Arquivo de verificação do Google Search Console |

Entregue no pull request [Udinocraft/CrackLab#5](https://github.com/Udinocraft/CrackLab/pull/5).

### 4.4 Documentação

Estes relatórios (em português e inglês), as capturas de tela em `assets/docs/` e a correção do "null" na tela de DoS do Invasor (seção 8).

### 4.5 Em números

| Medida | Valor |
|---|---|
| Commits do agente na `main` até a publicação | 14 |
| Pull requests | 3 (#3, #4 e #5), todos com merge feito pelo autor |
| Código C próprio na versão 3.0 | 3.576 linhas |
| JavaScript / CSS | 1.816 / 415 linhas |
| Idiomas | 16 (559 chaves de texto cada) |
| Capturas de tela para README e relatórios | 30 (português e inglês) |

### 4.6 Auditoria do servidor

O autor analisou o servidor com o Ghidra e listou 16 problemas. O agente reproduziu cada um no código original, corrigiu, mediu de novo e escreveu os testes. O [relatório da auditoria](Auditoria.md) traz as causas, as medidas e os limites que continuam.

| Commit | Data | Contribuição |
|---|---|---|
| `6f4d89f` | 23/12/2026 | JSON e nomes sempre em UTF-8 válido, histórico com troca de arquivo, porta estrita |
| `3b8b68d` | 23/12/2026 | Senhas em qualquer alfabeto, lista de senhas comuns, uma derivação de Argon2id, `getentropy` |
| `8c69386` | 23/12/2026 | Servidor HTTP com prazos totais, vagas sempre devolvidas e senha fora da memória |
| `445c00e` | 23/12/2026 | 4.096 vagas, partida em uso nunca apagada, hash fora da trava |
| `1c63d1f` | 23/12/2026 | Impostor em segredo, tela que destrava e avisa quando uma ação falha |
| `b021ed9` | 23/12/2026 | Escrita fora do vetor no bot defensor do DoS |

---

## 5. Decisões técnicas

| Decisão | Alternativas consideradas | Escolha e motivo | Quem decidiu |
|---|---|---|---|
| Hash de senhas | Manter SHA-256; bcrypt; scrypt; Argon2id | **Argon2id**: recomendação atual da OWASP, usa memória (encarece GPU) e salt | Proposta do agente, aprovada pelo autor |
| Interface | Continuar no terminal; framework web; HTML/JS puro | **HTML/CSS/JS sem framework**: o C serve os arquivos sem etapa de build | Pedido do autor; tecnologia escolhida pelo agente |
| Onde ficam as regras | No JavaScript; no C | **No C**: o navegador não decide quem vence nem vê segredos | Agente |
| Servidor HTTP | Biblioteca pronta; escrito do zero | **Do zero**, com POSIX e pthreads: coerente com o aprendizado de C | Agente |
| Hospedagem | Tudo na Vercel; reescrever em JS; banco de sessões; front na Vercel + C fora | **Front na Vercel + C fora** | **Autor** (pergunta com opções) |
| Placar | Global no servidor; por jogador | **Por jogador**, no navegador | **Autor** (pergunta com opções) |
| Serviço para o C | Render, Fly.io, Railway | **Render**: plano gratuito, Docker, configuração no repositório | Agente, informado ao autor |
| Textos | No C; no navegador | **No navegador**: o C devolve chaves, a interface traduz | Agente |

---

## 6. Ferramentas usadas pelo agente

| Ferramenta | Para quê |
|---|---|
| Terminal (bash) | Ler o código, rodar comandos, scripts |
| Git e GitHub | Commits, branch de trabalho, pull requests |
| CMake e GCC | Compilar com `-Wall -Wextra` |
| Chromium + Playwright | Abrir o jogo num navegador sem interface, jogar partidas inteiras, tirar capturas de tela |
| Docker | Montar e rodar a mesma imagem que o Render usa |
| Python | Validar os 16 arquivos de idioma; tratar imagens (Pillow); editar arquivos com segurança |
| Integração da Vercel (MCP) | Criar o projeto `cracklab`, listar publicações, conferir o site no ar |
| pdftotext | Ler os relatórios antigos (versão 2.1) antes de substituí-los |

---

## 7. Verificação e testes

| Teste | O que conferiu | Resultado |
|---|---|---|
| Compilação | Sem erros e sem avisos com `-Wall -Wextra` | ✅ |
| "Macaco" no navegador | Um script Playwright joga partidas inteiras clicando em opções aleatórias, nos 8 modos (4 ataques × 2 lados), em vários idiomas e dificuldades, e registra erros do console | ✅ Partidas terminam, sem erros |
| Placar | Cada partida aparece no `localStorage` com o lado, o ataque, a dificuldade e o nome certos | ✅ |
| Idiomas | Script compara cada arquivo com o `pt-BR`: chaves faltando, chaves sobrando, variáveis `{n}` diferentes | ✅ 16 arquivos válidos |
| Texto em árabe | Layout da direita para a esquerda | ✅ |
| Servidor dormindo | Página com a API desligada mostra "Ligando o servidor…" e entra no jogo quando a API volta | ✅ |
| Docker | `docker build` e `docker run` com `PORT=10000` | ✅ |
| Modo local | Pedido com `Host: evil.com` | ✅ `403` |
| Produção | `/api/estado` pelo domínio da Vercel chega ao Render | ✅ |
| SEO | Título, CSP sem erros com o JSON-LD, `robots.txt`, `sitemap.xml` e imagem respondendo 200 | ✅ |

---

## 8. Problemas encontrados e corrigidos

Os problemas da auditoria estão no [relatório próprio](Auditoria.md). Estes são os do desenvolvimento da versão 3.0:

| Problema | Causa | Correção |
|---|---|---|
| Tempo aparecia como "cerca de ≈ 10⁹ anos" | Duas funções acrescentavam o "aproximadamente" | `fmtTempo` não acrescenta o símbolo em potências grandes |
| Cartão do lado Invasor com o fundo errado | A classe `lado-invasor` também vai no `<body>` durante as partidas, e o seletor do cartão pegava os dois | Seletor mais específico: `.lado.lado-invasor` |
| "Nível do bot: ?" na engenharia social | O nível era lido de uma variável que mudava durante a partida | O nível é guardado no início da partida (`nivelBot`) |
| Texto "capacidade" sobreposto no gráfico de DoS | Rótulo desenhado no SVG além da legenda | Rótulo removido; a legenda já explica a linha |
| Chave sobrando em `es.json` | Chave que não existe no `pt-BR` | Removida; o validador acusa chaves extras |
| Nome do jogador "-" no placar | O placar no navegador usava o nome salvo, não o nome da partida | O servidor devolve `usuario` no objeto `partida` |
| Render não achava o `render.yaml` | O arquivo só existia na branch, não na `main` | Merge do pull request antes do Blueprint |
| Render só listava arquivos da raiz | `Dockerfile` estava em `CrackLab/` | `Dockerfile` movido para a raiz |
| "null" ao lado de "Pontos livres" no DoS | `append()` do DOM escreve `null` como texto (o helper `el()` ignora, o `append` não) | Troca de `null` por `''` nas duas telas de DoS; varredura confirmou que não havia outros casos |

<p align="center"><img src="../../assets/docs/pt-BR/dos_invasor.png" alt="Tela de DoS do Invasor já corrigida" width="800"></p>
<p align="center"><em>Figura 2 — Tela de DoS do Invasor depois da correção: "Onda 1 de 5 · Pontos livres: 0".</em></p>

---

## 9. Segurança e ética

O CrackLab ensina ataques para ensinar **defesa**. Desde o início, o autor e o agente combinaram que **tudo seria simulado**, e o autor aprovou essa linha explicitamente.

| O agente **não** fez | O que fez no lugar |
|---|---|
| Motor real de quebra de senhas | Estimativa matemática baseada na velocidade medida do Argon2id |
| Payloads de SQL injection | Técnicas e defesas como ids conceituais, com a tabela de bloqueios da OWASP |
| Código que gera tráfego de DoS | Modelo numérico de carga × capacidade |
| Modelos de phishing prontos para uso | Conversas fictícias com contatos fictícios e "sinais de alerta" explicados no fim |

Além disso, o próprio servidor recebeu proteções reais (ver [relatório HTTP](HTTP.md#8-segurança)): conferência do `Host`, exigência de JSON nos POST, bloqueio de *path traversal*, limites de tamanho e de conexões, ids de sessão aleatórios e cabeçalhos de segurança.

---

## 10. Limites do agente

| Limite | Consequência no projeto |
|---|---|
| Não acessa contas pessoais do autor | Criar o serviço no Render, verificar o site no Google e fazer o merge dos pull requests ficaram com o autor |
| Rede da sessão restrita a alguns endereços | Testes do site publicado foram feitos pela integração da Vercel |
| Traduções feitas por IA | Os 15 idiomas além do português devem ser revisados por falantes nativos |
| Não joga como uma pessoa | Os testes automáticos garantem que nada quebra; a diversão e o equilíbrio do jogo foram avaliados pelo autor |
| Pode errar | Por isso todo o trabalho passou por testes e pela revisão do autor antes do merge |

---

## 11. Histórico do uso de IA no projeto

| Versão | Ferramenta | Papel |
|---|---|---|
| 2.0 e 2.1 | Grok (xAI) | Segunda opinião sobre decisões de projeto (ex.: trocar o djb2 pelo SHA-256) |
| 2.0 e 2.1 | Claude (Anthropic), no chat | Redação dos relatórios e implementação das mudanças de código da 2.1 |
| 2.0 e 2.1 | ChatGPT (OpenAI) | Organização do repositório no GitHub |
| **3.0** | **Claude Code (Anthropic)**, agente | Reescrita para a web, servidor em C, traduções, publicação, SEO e estes relatórios |

Na versão 3.0, a IA deixou de ser só um chat de apoio e passou a trabalhar como um **agente dentro do repositório**, sempre com o autor decidindo o rumo e aprovando cada entrega.

---

## 12. Transparência

- Todos os commits do agente terminam com a linha `Co-Authored-By: Claude`, e o GitHub mostra o Claude como coautor.
- As descrições dos pull requests indicam que foram geradas com o Claude Code.
- O README tem uma seção "Inteligência Artificial" que explica o uso de IA no projeto.
- Este relatório documenta o que foi feito pelo agente e o que ficou com o autor.
