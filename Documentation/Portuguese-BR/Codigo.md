# 🧩 CrackLab 3.0 — Relatório do Código

> Documentação técnica do código-fonte do CrackLab: back-end em C, interface web (HTML, CSS e JavaScript), protocolo entre os dois, compilação e testes.
>
> **Versão:** 3.0 · **Idioma:** Português (Brasil) · **Outros relatórios:** [Claude Code](Claude-Code.md) · [HTTP](HTTP.md) · [Vercel](Vercel.md)

---

## 📑 Índice

1. [Visão geral](#1-visão-geral)
2. [Arquitetura](#2-arquitetura)
3. [Estrutura de pastas](#3-estrutura-de-pastas)
4. [Back-end em C](#4-back-end-em-c)
5. [Os quatro modos de jogo](#5-os-quatro-modos-de-jogo)
6. [Front-end](#6-front-end)
7. [Idiomas (i18n)](#7-idiomas-i18n)
8. [Compilação e execução](#8-compilação-e-execução)
9. [Testes e verificação](#9-testes-e-verificação)
10. [Limitações conhecidas](#10-limitações-conhecidas)

---

## 1. Visão geral

O CrackLab é um jogo educativo de cibersegurança. O jogador escolhe um **lado** (Vítima ou Invasor) e um **ataque** (Força bruta, SQL injection, DoS ou Engenharia social). Há ainda um terceiro lado, **Administrador**, em que o jogador só monta o confronto e assiste bot contra bot. Tudo é **simulado**: nenhum ataque real é executado, nenhuma consulta SQL é montada e nenhum tráfego de rede é gerado contra terceiros.

A versão 3.0 trocou a interface de terminal das versões 1.x e 2.x por uma **interface web**. O código em C continua sendo o coração do projeto: ele virou um **servidor HTTP** que guarda as regras, os segredos e o estado de cada partida.

| Métrica | Valor |
|---|---|
| Linguagem do back-end | C11 (POSIX: sockets e pthreads) |
| Linguagem do front-end | HTML5, CSS3 e JavaScript (módulos ES, sem framework e sem etapa de build) |
| Código C próprio | 4.236 linhas em 27 arquivos (`.c` e `.h`) |
| JavaScript | 2.630 linhas em 11 módulos |
| CSS | 499 linhas |
| Biblioteca de terceiros | Implementação de referência do Argon2 (CC0 / Apache 2.0), em `third_party/argon2/` |
| Idiomas | 16, com 814 chaves de texto por idioma completo |
| Dependências em tempo de execução | Nenhuma além da libc e das pthreads |

<p align="center"><img src="../../assets/docs/pt-BR/inicio.png" alt="Tela inicial do CrackLab com a escolha entre Vítima e Invasor" width="800"></p>
<p align="center"><em>Figura 1 — Tela inicial: o jogador escolhe o lado. O cabo de guerra no topo mostra o placar.</em></p>

---

## 2. Arquitetura

O navegador só desenha as telas. **Toda a lógica** (análise de senha, hash, sorteios, quem venceu) fica no back-end em C. Os segredos de cada partida, como a senha do bot, o impostor da engenharia social e as defesas escondidas do SQL injection, **nunca saem do servidor** antes do fim da partida.

```mermaid
flowchart LR
    subgraph Navegador
        UI["index.html + css/app.css"]
        APP["js/app.js<br/>menus, placar, configurações"]
        MODOS["js/modos/*.js<br/>telas de cada ataque"]
        LS[("localStorage<br/>placar, idioma,<br/>dificuldade, nome")]
        UI --> APP --> MODOS
        APP <--> LS
    end

    subgraph Servidor["Servidor em C (cracklab)"]
        HTTP["Http.c<br/>sockets, threads,<br/>arquivos estáticos"]
        API["Api.c<br/>rotas /api/... e sessões"]
        SIM["ForcaBruta.c · SqlSim.c<br/>DosSim.c · EngSocial.c"]
        HASH["Hash.c (Argon2id)<br/>Sha256.c (comparação)"]
        AUX["Json.c · Config.c<br/>Aleatorio.c · Placar.c"]
        HTTP --> API --> SIM --> HASH
        API --> AUX
    end

    MODOS -- "fetch() com JSON" --> HTTP
```

### 2.1 Princípios de projeto

| Princípio | Como aparece no código |
|---|---|
| **O servidor é a fonte da verdade** | O front-end envia escolhas (ids de defesas, técnicas, opções) e recebe resultados. Ele nunca decide quem venceu. |
| **Segredos ficam no servidor** | `FbInvasor.senha`, `SqlInvasor.defesas` e `SeVitima.impostor` só são enviados no JSON quando `fim` é verdadeiro. |
| **Textos ficam no navegador** | O C devolve **chaves** (ex.: `se.v.imp.irmao.1.o`) e números; a interface traduz para o idioma escolhido. |
| **Tudo é simulação** | Força bruta é uma estimativa matemática; SQL injection é uma tabela de técnicas × defesas; DoS é um modelo de carga × capacidade; engenharia social é um roteiro de conversa. |
| **Sem dependências pesadas** | O servidor HTTP, o JSON e o SHA-256 foram escritos do zero. Só o Argon2 vem de uma biblioteca de referência. |

---

## 3. Estrutura de pastas

```text
CrackLab/                       (raiz do repositório)
├── Dockerfile                  Imagem do servidor para hospedagem (Render)
├── render.yaml                 Blueprint do Render
├── README.md
├── assets/                     Logos e capturas de tela (README e relatórios)
├── Documentation/
│   ├── Portuguese-BR/          Este relatório e os demais, em português
│   └── English-UK/             Os mesmos relatórios em inglês britânico
└── CrackLab/
    ├── CMakeLists.txt
    ├── Servidor.c              main(): opções de linha de comando e início do servidor
    ├── Http.c / .h             Servidor HTTP/1.1
    ├── Api.c / .h              Rotas /api/... e sessões das partidas
    ├── Json.c / .h             Escrita e leitura de JSON
    ├── Config.c / .h           Dificuldades e tempos
    ├── Placar.c / .h           Histórico local (cracklab_historico.txt)
    ├── Hash.c / .h             Argon2id
    ├── Sha256.c / .h           SHA-256 (só para comparação)
    ├── Aleatorio.c / .h        Números aleatórios de /dev/urandom
    ├── ForcaBruta.c / .h       Análise de senha e simulação do ataque
    ├── SqlSim.c / .h           SQL injection: técnicas × defesas
    ├── DosSim.c / .h           DoS: modelo de carga × capacidade
    ├── EngSocial.c / .h        Engenharia social: conversas, impostor e suspeita
    ├── AdminSim.c / .h         Lado Administrador: orçamento, compras e ataques bot × bot
    ├── tests/                  Testes da API em Python (unittest, sem dependências)
    ├── third_party/argon2/     Argon2 (referência) + BLAKE2b
    └── web/
        ├── index.html          Página única (inclui metadados de SEO)
        ├── vercel.json         Rewrite /api/* para o Render e cabeçalhos
        ├── robots.txt / sitemap.xml
        ├── css/app.css
        ├── js/                 app.js, api.js, ui.js, i18n.js, placar.js
        │   └── modos/          forca.js, sqli.js, dos.js, social.js, admin.js, admin-codigo.js
        ├── i18n/               Um arquivo JSON por idioma (16)
        ├── fonts/              Chakra Petch (licença OFL)
        └── img/                Ícone e imagem de compartilhamento
```

---

## 4. Back-end em C

### 4.1 Módulos

| Arquivo | Linhas (.c) | Responsabilidade | Funções principais |
|---|---:|---|---|
| `Servidor.c` | 96 | Ponto de entrada. Lê `--porta`, `--web`, `--host` e a variável `PORT`, mede a velocidade do Argon2id e inicia o servidor. | `main`, `achar_pasta_web` |
| `Http.c` | 342 | Servidor HTTP/1.1: aceita conexões, lê a requisição, serve arquivos de `web/` e repassa `/api/...` para a API. Detalhes no [relatório HTTP](HTTP.md). | `http_servir`, `atender`, `servir_arquivo`, `caminho_seguro`, `host_permitido` |
| `Api.c` | 1171 | Roteador da API, tabela de sessões, prazos e serialização das respostas. | `api_tratar`, `sessao_nova`, `sessao_achar`, `escrever_fim`, `rota_*` |
| `Json.c` | 238 | Escrita de JSON num buffer que cresce sozinho e leitura de campos do objeto raiz. | `json_abre_obj`, `json_str`, `json_ler_str`, `json_ler_arr_int` |
| `Config.c` | 33 | Tabela de dificuldades. | `config_tempo_de`, `config_validar`, `config_mostrar_indicador_forca` |
| `Hash.c` | 41 | Argon2id com salt aleatório e comparação em tempo constante. | `hash_criar`, `hash_verificar`, `hash_apagar` |
| `Sha256.c` | 136 | SHA-256 (FIPS 180-4) escrito do zero, usado só para medir a velocidade de um hash "rápido". | `sha256` |
| `Aleatorio.c` | 39 | Bytes e inteiros aleatórios lidos de `/dev/urandom` (seguros entre threads). | `aleatorio_bytes`, `aleatorio_int`, `aleatorio_real` |
| `ForcaBruta.c` | 344 | Análise de senha, medição de taxas e simulação do ataque. | `fb_analisar`, `fb_simular`, `fb_avaliar_plano`, `fb_gerar_senha_bot` |
| `SqlSim.c` | 179 | Jogo de estratégia do SQL injection. | `sq_vitima_rodada`, `sq_invasor_agir`, `sq_bloqueia` |
| `DosSim.c` | 216 | Simulação de ondas de carga. | `ds_vitima_onda`, `ds_invasor_onda`, `ds_rodar_onda`, `ds_distribuir_ataque`, `ds_vetor_mais_aberto` |
| `EngSocial.c` | 193 | Regras das conversas, impostor, verificações e suspeita. | `se_vitima_responder`, `se_vitima_denunciar`, `se_invasor_responder` |
| `AdminSim.c` | 306 | Lado Administrador: adequação de cada linguagem a cada site, orçamento, compra de defesas e os ataques do bot, reaproveitando as regras dos outros módulos. | `ad_jogar`, `ad_config_valida`, `ad_adequacao`, `ad_traco`, `ad_custo` |
| `Placar.c` | 35 | Acrescenta uma linha por partida em `cracklab_historico.txt` (só no modo local). | `placar_registrar` |

### 4.2 Inicialização

```mermaid
sequenceDiagram
    participant SO as Sistema operacional
    participant M as main() — Servidor.c
    participant FB as ForcaBruta.c
    participant A as Api.c
    participant H as Http.c
    SO->>M: ./cracklab [--host] [--porta] [--web]
    M->>M: lê PORT (variável de ambiente) e argumentos
    M->>M: procura a pasta web/ (index.html)
    M->>FB: fb_medir_taxas()
    FB-->>M: Argon2id/s e SHA-256/s desta máquina
    M->>A: api_iniciar(salvarHistorico = host é 127.0.0.1)
    M->>H: http_servir(host, porta, pasta, api_tratar)
    H->>H: socket → bind → listen → laço de accept()
```

A medição de velocidade é feita uma vez, na inicialização. Os tempos mostrados ao jogador ("o atacante levaria X anos") são calculados a partir da velocidade **medida na máquina que roda o servidor**.

### 4.3 Sessões de partida

Cada partida é uma **sessão** guardada na memória do servidor. A interface recebe um id e o envia de volta a cada jogada.

```c
typedef struct {
    int usada;
    char id[33];             /* 128 bits aleatórios em hexadecimal */
    TipoSessao tipo;         /* S_FB_VIT, S_FB_INV, S_SQ_VIT, ... (8 tipos) */
    Dificuldade dif;         /* escolhida pelo jogador nesta partida */
    double ultimoUso;
    double prazo;            /* fim da decisão atual (relógio monotônico) */
    char usuario[64];
    int registrada;
    unsigned int semente2fa;
    union { FbVitima fbv; FbInvasor fbi; SqlVitima sqv; SqlInvasor sqi;
            DosJogo ds; SeVitima sev; SeInvasor sei; } u;
} Sessao;
```

| Parâmetro | Valor | Onde |
|---|---|---|
| Máximo de sessões simultâneas | 512 | `MAX_SESSOES` em `Api.c` |
| Expiração por inatividade | 3.600 s (1 hora) | `SESSAO_EXPIRA_S` |
| Tabela cheia | A sessão usada há mais tempo é reaproveitada | `sessao_nova` |
| Id da sessão | 16 bytes de `/dev/urandom` → 32 caracteres hexadecimais | `sessao_nova` |
| Concorrência | Um `pthread_mutex_t` protege toda a tabela | `g_trava` |
| Prazo de cada decisão | `agora() + tempo da dificuldade + 1,5 s de folga` | `definir_prazo`, `FOLGA_PRAZO` |
| Limpeza | Ao reaproveitar uma vaga, a estrutura inteira é apagada com `hash_apagar` | `sessao_nova` |

O prazo usa `CLOCK_MONOTONIC`, que não muda se o relógio do sistema for ajustado. Uma jogada que chega depois do prazo é tratada como **tempo esgotado**, mesmo que o cronômetro da interface tenha sido manipulado.

### 4.4 Dificuldade

A dificuldade é escolhida **no navegador** e enviada no campo `dificuldade` do pedido que inicia cada partida (`dif_do_pedido` em `Api.c`). Assim, cada jogador tem a sua, mesmo com o servidor compartilhado.

| Id | Nome | Tempo por decisão | Medidor de força da senha | Na engenharia social |
|---:|---|---:|:---:|---|
| 0 | Easy | 60 s | ✅ | Bot iniciante |
| 1 | Ok | 30 s | ✅ | Bot intermediário |
| 2 | Hard | 10 s | ❌ | Bot esperto |
| 3 | Ultra Hard | 3 s | ❌ | Bot experiente |

A engenharia social **não tem cronômetro**: a dificuldade só define o nível do bot.

<p align="center"><img src="../../assets/docs/pt-BR/configuracoes.png" alt="Tela de configurações com dificuldade, idioma e nome do jogador" width="800"></p>
<p align="center"><em>Figura 2 — Configurações: dificuldade, idioma e nome do jogador ficam salvos no navegador.</em></p>

### 4.5 Hash de senhas: Argon2id

O SHA-256 das versões 2.x foi substituído pelo **Argon2id** (RFC 9106), vencedor da Password Hashing Competition. O SHA-256 continua no projeto **apenas como comparação**.

| Parâmetro | No jogo | Em produção (mínimo OWASP) | Por quê |
|---|---|---|---|
| `t` (passadas) | 2 | 2 | Cada passada torna o cálculo mais lento |
| `m` (memória) | 1 MiB (1.024 KiB) | 19 MiB (19.456 KiB) | Memória encarece ataques com GPU e ASIC |
| `p` (paralelismo) | 1 | 1 | — |
| Salt | 16 bytes aleatórios | 16 bytes aleatórios | Mesma senha gera hashes diferentes; tabelas pré-calculadas deixam de funcionar |
| Tamanho do hash | 32 bytes | 32 bytes | — |

O jogo usa parâmetros mais leves para a partida durar segundos, mas a tela de resultado mostra também a estimativa com os parâmetros de produção.

| Propriedade | SHA-256 | Argon2id |
|---|---|---|
| Velocidade | Muito rápido (milhões por segundo por núcleo) | Lento de propósito (centenas por segundo por núcleo, com `m` = 1 MiB) |
| Uso de memória | Quase nenhum | Configurável (`m`) |
| Salt | Não embutido | Embutido no formato `$argon2id$v=19$m=…,t=…,p=…$salt$hash` |
| Adequado para guardar senhas | ❌ | ✅ |

Outros cuidados em `Hash.c`:

- `hash_verificar` compara o resultado em **tempo constante**, para não vazar quantos bytes coincidiram.
- `hash_apagar` sobrescreve senhas na memória de um jeito que o compilador não pode remover.

### 4.6 Fim de partida e placar

Quando uma partida termina, a resposta da API inclui o objeto `partida`. O navegador soma esse objeto ao placar do jogador.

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

| Campo | Significado |
|---|---|
| `modo` | 0 = Vítima, 1 = Invasor, 2 = Administrador |
| `ataque` | 0 = Força bruta, 1 = SQL injection, 2 = DoS, 3 = Engenharia social |
| `venceu` | O **jogador** venceu. No Administrador: acertou a aposta; `null` quando não apostou |
| `ataqueVenceu` | Lado vencedor: `true` dá ponto ao Invasor, `false` dá ponto à Vítima |
| `ataques`, `aposta` | Só no Administrador: os ataques escolhidos (1 ou 2) e a aposta (-1 nenhuma, 0 vítima, 1 invasor). Aqui `dificuldade` vem como -1 |

No modo local, o servidor também grava uma linha em `cracklab_historico.txt`:

```text
v3|1797031937|1|1|3|0|0|0.0000|-
│  │          │ │ │ │ │ │      └─ usuário
│  │          │ │ │ │ │ └─ pontos (métrica do modo)
│  │          │ │ │ │ └─ ataque venceu
│  │          │ │ │ └─ jogador venceu
│  │          │ │ └─ dificuldade
│  │          │ └─ ataque
│  │          └─ modo
│  └─ data/hora (Unix)
└─ versão do formato
```

No Administrador a linha usa `modo` 2, o primeiro ataque escolhido, dificuldade -1, "jogador venceu" = acertou a aposta (-1 sem aposta) e, em pontos, o orçamento gasto pela vítima.

---

## 5. Os quatro modos de jogo

### 5.1 Força bruta

**Vítima:** o jogador cria uma senha com o cronômetro correndo. Ao salvar, o servidor calcula o Argon2id e estima quanto tempo um atacante levaria para quebrá-la.

**Invasor:** o bot cria uma senha e guarda o hash Argon2id. O jogador monta um **plano de ataque**: quais classes de caracteres e qual faixa de tamanho cobrir. Um plano estreito demais pode não cobrir a senha; um largo demais leva tempo demais.

<table>
<tr>
<td><img src="../../assets/docs/pt-BR/fb_vitima_medidor.png" alt="Criação de senha com medidor de força"></td>
<td><img src="../../assets/docs/pt-BR/fb_vitima_resultado.png" alt="Resultado do ataque simulado com comparação de hashes"></td>
</tr>
<tr>
<td align="center"><em>Figura 3 — Vítima: medidor de força (Easy e Ok).</em></td>
<td align="center"><em>Figura 4 — Resultado: hash guardado e comparação Argon2id × SHA-256.</em></td>
</tr>
</table>

**Análise da senha (`fb_analisar`):**

| Etapa | O que faz |
|---|---|
| Classes | Detecta minúsculas (26), maiúsculas (26), dígitos (10) e símbolos (33). O alfabeto é a soma das classes presentes. |
| Padrões fracos | Repetição (`aaaa`), sequência (`abcd`, `1234`, `9876`), linhas do teclado (`qwerty`, `asdf`), só dígitos. Cada padrão reduz as combinações efetivas. |
| Combinações | `alfabeto ^ comprimento`, ajustado pelos padrões, guardado em `log10` para não estourar `double`. |
| Entropia | `log2` das combinações efetivas, em bits. |
| Pontuação | 0 a 6 (barra de força) e classificação fraca / média / forte. |

**Simulação (`fb_simular`):**

```text
tempo médio = (combinações / 2) / (velocidade medida × multiplicador do atacante)
quebrada    = tempo médio ≤ janela de ataque
```

| Dificuldade | Multiplicador do atacante (lado Vítima) |
|---|---:|
| Easy | 10⁵ |
| Ok | 10⁶ |
| Hard | 10⁷ |
| Ultra Hard | 10⁸ |

| Parâmetro | Lado Vítima | Lado Invasor |
|---|---|---|
| Janela de ataque | 30 dias simulados | 3 dias simulados |
| Poder do atacante | Multiplicador da tabela acima | 3 × 10⁷ |

A animação "combinações testadas" usa `fracaoPercorrida` para mostrar até onde o ataque chegou antes de parar.

### 5.2 SQL injection

Jogo de estratégia com **técnicas** e **defesas** conceituais, seguindo as boas práticas da OWASP. Nenhuma consulta SQL é montada ou executada.

| Id | Técnica | Dano |
|---:|---|---:|
| 0 | Contorno de login | 1 |
| 1 | Extração por união | 2 |
| 2 | Baseada em erros | 1 |
| 3 | Cega (verdadeiro/falso) | 1 |
| 4 | Cega por tempo | 1 |
| 5 | Consultas empilhadas | 2 |
| 6 | Segunda ordem | 2 |

| Id | Defesa | Custo | Bloqueia sempre |
|---:|---|---:|---|
| 0 | Consultas parametrizadas | 6 | 0, 1, 2, 3, 4, 5 |
| 1 | Parametrizar consultas internas | 3 | 6 |
| 2 | Erros genéricos | 1 | 2 |
| 3 | Privilégio mínimo | 2 | 1, 5 |
| 4 | Validação por lista de permissões | 2 | 0, 3 |
| 5 | WAF (firewall de aplicação) | 2 | Nenhuma: bloqueio **com chance** contra 0, 1, 2 e 5 |
| 6 | Limite de tentativas + monitoramento | 2 | 3, 4 |
| 7 | Tempo máximo de consulta | 1 | 4 |

A tabela mostra a lição principal: **consultas parametrizadas** resolvem quase tudo; o que sobra (segunda ordem) exige parametrizar também as consultas internas.

| Regra | Easy | Ok | Hard | Ultra Hard |
|---|---:|---:|---:|---:|
| Vítima: orçamento por rodada | 6 | 5 | 5 | 4 |
| Vítima: integridade dos dados | 4 | 4 | 5 | 5 |
| Vítima: o bot mira nas brechas | 0 % | 50 % | 75 % | 100 % |
| Invasor: defesas escondidas | 2 | 3 | 4 | 5 |
| Invasor: tentativas | 7 | 6 | 5 | 4 |

A Vítima joga 3 rodadas, com 2 ataques do bot em cada uma. As defesas compradas continuam ativas até o fim e o orçamento que sobra acumula. No lado Invasor, a ação "reconhecimento" (técnica `-1`) revela uma defesa, mas gasta uma tentativa.

<table>
<tr>
<td><img src="../../assets/docs/pt-BR/sqli_vitima_rodada.png" alt="SQL injection, lado Vítima, depois da primeira rodada"></td>
<td><img src="../../assets/docs/pt-BR/sqli_invasor.png" alt="SQL injection, lado Invasor, escolha de técnica"></td>
</tr>
<tr>
<td align="center"><em>Figura 5 — Vítima: defesas, integridade e registro da rodada.</em></td>
<td align="center"><em>Figura 6 — Invasor: técnicas e defesas descobertas.</em></td>
</tr>
</table>

### 5.3 DoS (negação de serviço)

Modelo abstrato de **carga × capacidade** de um servidor fictício. "Tráfego", aqui, são números.

| Vetor | Peso na carga |
|---|---:|
| Inundação de volume | 1,0 |
| Abuso de protocolo | 1,2 |
| Sobrecarga da aplicação | 1,5 |

| Defesa | Custo | Mitiga volume | Mitiga protocolo | Mitiga aplicação |
|---|---:|---:|---:|---:|
| CDN / limpeza de tráfego | 3 | 85 % | 40 % | 10 % |
| Regras de firewall | 2 | 10 % | 80 % | 0 % |
| Limite de requisições | 2 | 0 % | 10 % | 60 % |
| Cache de páginas | 1 | 0 % | 0 % | 40 % |
| Autoescala | 3 | — | — | — (multiplica a capacidade por 1,8) |
| Desafio anti-bot | 2 | 0 % | 0 % | 80 % (atrapalha um pouco usuários reais) |

| Regra | Valor |
|---|---|
| Ondas por partida | 5 |
| Medições ("ticks") por onda | 8 |
| Orçamento da Vítima por onda | 7 / 6 / 6 / 6 (Easy → Ultra Hard) |
| Orçamento do bot defensor | 3 / 4 / 5 / 6 |
| Pontos do Invasor por onda | 10, distribuídos entre os 3 vetores |
| Vitória da Vítima | Disponibilidade média ≥ 75 % |
| Vitória do Invasor | Disponibilidade média ≤ 60 % |
| Informação sobre a próxima onda (Vítima) | Easy: força de cada vetor · Ok: só o vetor principal · Hard e Ultra Hard: nenhuma |

No lado Invasor, o bot defensor **reage** ao que o jogador fez na onda anterior (0 % no Easy, 50 % no Ok, 80 % no Hard, 100 % no Ultra Hard).

<p align="center"><img src="../../assets/docs/pt-BR/dos_invasor.png" alt="DoS, lado Invasor, distribuição de pontos entre vetores" width="800"></p>
<p align="center"><em>Figura 7 — DoS, lado Invasor: distribuição dos 10 pontos entre os vetores.</em></p>

### 5.4 Engenharia social

Conversas por mensagens com opções de resposta. **Não há cronômetro.**

**Vítima:** o jogador tem um site (painel com senha, código 2FA e e-mail de administrador) e um celular com conversas da mãe, do irmão, de uma amiga e do suporte. Um deles é um **impostor**. O jogador responde, pode verificar um contato por outro canal (número limitado de vezes) e precisa denunciar o impostor certo sem entregar informação crítica.

| Regra | Easy | Ok | Hard | Ultra Hard |
|---|---:|---:|---:|---:|
| Verificações por outro canal | 3 | 2 | 1 | 1 |
| Vidas (denúncias erradas permitidas) | 2 | 2 | 1 | 1 |
| Mensagem do impostor | Óbvia | Óbvia | Sutil | Sutil + pistas falsas de contatos verdadeiros |

| Fim | Resultado |
|---|---|
| Denunciou o impostor | ✅ Vítima vence |
| Entregou senha ou código | ❌ Perdeu |
| Vazou informações demais | ❌ Perdeu |
| Denunciou contatos verdadeiros demais | ❌ Perdeu |

**Invasor:** os papéis se invertem. O jogador escolhe um disfarce (primo, suporte do site ou colega de trabalho) e, a cada mensagem, a opção que levanta menos suspeita. No fim, o jogo mostra os **sinais de alerta** que o jogador deixou.

| Regra | Easy | Ok | Hard | Ultra Hard |
|---|---:|---:|---:|---:|
| Multiplicador de suspeita | 0,6 | 1,0 | 1,4 | 1,8 |
| Confiança mínima para conseguir o código | 4 | 5 | 6 | 6 |
| Chance de o bot verificar por outro canal | 0 % | 15 % | 30 % | 60 % |

Sinais de alerta registrados (bits): número novo, urgência, autoridade, pedido de dado, apelo emocional, pedido de segredo e comportamento estranho.

<p align="center"><img src="../../assets/docs/pt-BR/se_invasor.png" alt="Engenharia social, lado Invasor, escolha do disfarce" width="800"></p>
<p align="center"><em>Figura 8 — Engenharia social, lado Invasor: escolha do disfarce.</em></p>

### 5.5 Lado Administrador (bot × bot)

O jogador não joga: escolhe o site da vítima (6 tipos), a linguagem (9), até 2 ataques diferentes e, se quiser, aposta em quem vence. A dificuldade das Configurações não vale aqui: os dois bots jogam no nível Ok. O servidor decide a partida inteira numa chamada (`POST /api/adm/partida`, em `AdminSim.c`) e devolve o roteiro; o navegador (`modos/admin.js`) só anima.

**Adequação.** Cada par site × linguagem vale 0 (pouco indicada), 1 (boa) ou 2 (ideal). O orçamento de defesas é `8 + 3 × adequação + sorteio de 0 a 2`.

**Traços da linguagem.** Cada linguagem tem três traços de 0 a 2, que mudam as regras dos ataques:

| Traço | Efeito |
|---|---|
| Desempenho | Capacidade do servidor no DoS: ×0,75, ×1,0 ou ×1,3 |
| Banco seguro | Custo das consultas parametrizadas: 6, 3 ou grátis |
| Senhas | Custo do hash lento (Argon2id): 2, 1 ou grátis |

**Compras da vítima.** Primeiro entram as defesas grátis; depois, uma lista de prioridade do tipo de site (cada item pode ser pulado com 15 % de chance, para variar as partidas); por fim, o que ainda couber no orçamento.

**Ataques do bot.**

| Ataque | Como é decidido |
|---|---|
| SQL injection | Um reconhecimento e até 4 tentativas com as regras de `SqlSim.c`; cada técnica evita as defesas já reveladas |
| DoS | 3 ondas com as regras de `DosSim.c` e a capacidade multiplicada pelo desempenho; da segunda onda em diante o bot pode mirar o vetor mais aberto. Passa se a disponibilidade média ficar abaixo de 75 % |
| Força bruta | Senha do administrador mais forte com a política de senha forte; tempo estimado com Argon2id ou SHA-256, conforme a compra; a 2FA barra a entrada mesmo com a senha quebrada |
| Engenharia social | Nível de cuidado da vítima = 1 + treinamento + confirmação por outro canal; a conversa usa os textos do modo Invasor e mostra os dois celulares |

O invasor vence se pelo menos um ataque passar. A rota `GET /api/adm/catalogo` entrega a tabela de adequação e os traços, que a tela de configuração mostra como etiquetas *ideal*, *boa* e *pouco indicada*. Configurações inválidas (site ou linguagem fora da faixa, 0 ou 3+ ataques, ataque repetido, aposta fora de -1 a 1) recebem `400 config`.

---

## 6. Front-end

### 6.1 Tecnologias

| Item | Escolha | Motivo |
|---|---|---|
| Estrutura | Uma página (`index.html`) | O servidor em C só precisa servir arquivos estáticos |
| JavaScript | Módulos ES nativos (`<script type="module">`) | Sem framework e sem etapa de build: o mesmo arquivo roda no C local e na Vercel |
| CSS | Um arquivo com variáveis (`--tinta`, `--defesa`, `--ataque`…) | Tema único, fácil de manter |
| Fonte | Chakra Petch (licença OFL), servida localmente | Nenhuma requisição a terceiros; compatível com a CSP `'self'` |
| Gráficos | SVG gerado em JavaScript | Sem bibliotecas de gráficos |

### 6.2 Módulos JavaScript

| Arquivo | Linhas | Responsabilidade |
|---|---:|---|
| `js/app.js` | 356 | Menu inicial, escolha de modo, configurações, tela de placar, inicialização e espera pelo servidor |
| `js/api.js` | 32 | Cliente da API: `api.get` e `api.post` (JSON), classe `ErroApi` |
| `js/ui.js` | 89 | Utilidades de DOM: `el`, `svg`, `limpar`, `icone`, cronômetro `Relogio`, `reduzMovimento` |
| `js/i18n.js` | 106 | Carrega idiomas, traduz chaves (`t`), formata números, potências e tempos |
| `js/placar.js` | 94 | Placar do jogador no `localStorage` |
| `js/modos/forca.js` | 370 | Força bruta (Vítima e Invasor) |
| `js/modos/sqli.js` | 226 | SQL injection |
| `js/modos/dos.js` | 266 | DoS, incluindo o gráfico de carga em SVG |
| `js/modos/social.js` | 339 | Engenharia social, incluindo o celular com conversas |
| `js/modos/admin.js` | 533 | Lado Administrador: tela de configuração e a animação da partida (editor, terminal, gráfico do DoS e celulares) |
| `js/modos/admin-codigo.js` | 214 | Trechos de código da rota de login em cada uma das 9 linguagens, mostrados no editor da vítima |

### 6.3 Inicialização da interface

```mermaid
sequenceDiagram
    participant N as Navegador
    participant A as app.js
    participant S as Servidor (/api/estado)
    N->>A: carrega index.html (texto de apresentação já visível)
    A->>A: carrega o idioma salvo (i18n/xx.json)
    loop a cada 4 s, por até 120 s
        A->>S: GET /api/estado
        alt servidor dormindo
            S--xA: falha
            A->>N: mostra "Ligando o servidor…"
        else servidor no ar
            S-->>A: dificuldades + parâmetros do Argon2id
        end
    end
    A->>A: aplica a dificuldade salva no navegador
    A->>N: tela inicial (Vítima × Invasor)
```

<p align="center"><img src="../../assets/docs/pt-BR/acordando.png" alt="Página mostrando o texto de apresentação e o aviso Ligando o servidor" width="800"></p>
<p align="center"><em>Figura 9 — Enquanto o servidor acorda, a página mostra a apresentação do jogo e o aviso de espera.</em></p>

### 6.4 Contrato entre o menu e os modos

Cada modo exporta `iniciar(ctx)`. O objeto `ctx` é montado por `jogar()` em `app.js`:

| Campo de `ctx` | Uso |
|---|---|
| `main` | Elemento `<main>` onde o modo desenha |
| `lado` | `'vitima'` ou `'invasor'` (o Administrador recebe um `ctx` próprio de `telaAdmin()`, com `main`, `estado`, `usuario`, `registrarPartida`, `definirLimpeza` e navegação) |
| `estado` | Resposta de `/api/estado` (inclui `dificuldade` escolhida) |
| `usuario` | Nome do jogador |
| `registrarPartida(partida)` | Soma o resultado ao placar e atualiza o cabo de guerra |
| `definirLimpeza(fn)` | Registra uma função para parar cronômetros ao sair |
| `voltar()`, `jogarDeNovo()`, `trocarLado()` | Navegação |
| `nomeDificuldade(d)`, `tempoDificuldade(d)` | Textos da dificuldade |
| `botoesFim()` | Botões padrão do fim da partida |

### 6.5 Dados guardados no navegador

| Chave do `localStorage` | Conteúdo |
|---|---|
| `cracklab.partidas` | Lista das últimas **200** partidas (`quando`, `modo`, `ataque`, `dificuldade`, `venceu`, `ataqueVenceu`, `usuario`; no Administrador também `ataques` e `aposta`) |
| `cracklab.dificuldade` | Id da dificuldade (0 a 3) |
| `cracklab.idioma` | Código do idioma (ex.: `pt-BR`) |
| `cracklab.usuario` | Nome do jogador |

`placar.resumo()` calcula pontos da Vítima e do Invasor, vitórias, derrotas, sequência atual e melhor sequência. Partidas do Administrador ficam fora do cabo de guerra; com aposta contam como vitória ou derrota, sem aposta (`venceu: null`) não contam. Partidas antigas, gravadas antes do Administrador existir, passam por `normalizar()` e continuam abrindo. `placar.ultimas(30)` alimenta a tabela da tela de placar.

<p align="center"><img src="../../assets/docs/pt-BR/placar.png" alt="Tela de placar com vitórias, taxa de vitória, sequências e últimas partidas" width="800"></p>
<p align="center"><em>Figura 10 — Placar e histórico, calculados no navegador.</em></p>

### 6.6 Acessibilidade

| Recurso | Implementação |
|---|---|
| Pular para o conteúdo | Link `.pular` no topo da página |
| Foco | O título de cada tela recebe foco ao trocar de tela (`focarTitulo`) |
| Leitores de tela | `aria-live` no placar e nos contadores; `role="status"` no aviso de espera; `aria-pressed` nos botões de escolha |
| Movimento reduzido | `prefers-reduced-motion` desliga as animações (`reduzMovimento`) |
| Direção do texto | Árabe usa `dir="rtl"` automaticamente |
| Idioma da página | `<html lang>` acompanha o idioma escolhido |

---

## 7. Idiomas (i18n)

Cada idioma é um arquivo JSON plano (`chave → texto`) em `web/i18n/`. As chaves de texto vêm do C (ex.: `sq.t.3`) ou do próprio front-end.

| Código | Idioma | Tipo |
|---|---|---|
| `pt-BR` | Português (Brasil) | Completo (referência) |
| `pt-PT` | Português (Portugal) | Variante de `pt-BR` |
| `en-US` | English (US) | Completo |
| `en-GB` | English (UK) | Variante de `en-US` |
| `es-419` | Español (Latinoamérica) | Completo |
| `es` | Español (España) | Variante de `es-419` |
| `fr`, `de`, `it`, `nl`, `sv` | Francês, alemão, italiano, holandês, sueco | Completos |
| `ru`, `zh`, `ja`, `ko` | Russo, chinês, japonês, coreano | Completos |
| `ar` | Árabe | Completo, da direita para a esquerda |

| Regra | Detalhe |
|---|---|
| Variantes | O arquivo declara `"_base": "pt-BR"` e só traz as chaves que mudam |
| Chave faltando | Cai no inglês (`en-US`) |
| Variáveis | `{n}`, `{s}` etc. são substituídas por `t(chave, params)`; precisam ser as mesmas do `pt-BR` |
| Números | `fmtNum` usa `Intl.NumberFormat` do idioma; potências grandes aparecem como `6,6 × 10¹⁸` |

---

## 8. Compilação e execução

| Forma | Comando |
|---|---|
| CMake | `cmake -S CrackLab -B build && cmake --build build` |
| Só GCC | `gcc -std=c11 -O2 -pthread -ICrackLab/third_party/argon2/include -ICrackLab/third_party/argon2/src CrackLab/*.c CrackLab/third_party/argon2/src/{argon2,core,encoding,ref,thread}.c CrackLab/third_party/argon2/src/blake2/blake2b.c -lm -o cracklab` |
| Docker | `docker build -t cracklab . && docker run -p 8080:8080 cracklab` |
| Executar (local) | `./build/cracklab` e abrir `http://localhost:8080` |

O `CMakeLists.txt` compila com `-Wall -Wextra` e não gera avisos. As opções de linha de comando estão no [relatório HTTP](HTTP.md#9-executando-o-servidor).

---

## 9. Testes e verificação

| Verificação | Como foi feita | Resultado |
|---|---|---|
| Compilação | CMake com `-Wall -Wextra` | Sem avisos |
| Todos os modos, nos dois lados | Script Playwright que joga partidas inteiras clicando em opções aleatórias, em vários idiomas e dificuldades | Partidas terminam, sem erros no console; placar atualizado |
| Dificuldade por partida | Pedido com `"dificuldade": 3` | Servidor responde `"tempo": 3` |
| Arquivos de idioma | Script que confere chaves faltando, chaves extras e variáveis diferentes do `pt-BR` | 16 arquivos válidos |
| Container | `docker build` + `docker run -e PORT=10000` | Servidor sobe e responde |
| Ponta a ponta na internet | `GET https://cracklab-two.vercel.app/api/estado` | Resposta vinda do Render (`x-render-origin-server: Render`) |
| Proteção do modo local | Pedido com `Host: evil.com` | `403` |
| Testes da API | `python3 -m unittest discover -s CrackLab/tests` (sobe o servidor e chama as rotas): respostas da engenharia social por opção e o lado Administrador (configuração inválida, vencedor e aposta, coerência das conversas, chaves de texto, efeito da linguagem, 2FA, catálogo, textos em todos os idiomas) | Todos passam |
| Lado Administrador no navegador | Playwright: partida animada em pt-BR com aposta, árabe com movimento reduzido, tela de 390 px, sair no meio da animação e placar antigo no `localStorage` | Sem erros no console; nada fica rodando depois de sair |

---

## 10. Limitações conhecidas

| Limitação | Impacto |
|---|---|
| Sessões ficam só na memória | Reiniciar o servidor encerra as partidas em andamento |
| Um único processo | Não dá para rodar várias cópias do servidor atrás de um balanceador sem compartilhar sessões |
| Placar no navegador | Limpar os dados do navegador apaga o placar; não há conta de usuário nem ranking global |
| Sem limite por IP | Há limite de conexões simultâneas (64) e de sessões (512), mas não por pessoa |
| Simulações simplificadas | Os números ensinam a ordem de grandeza, não reproduzem ataques reais |
| Traduções feitas com IA | Os 15 idiomas além do português foram traduzidos pelo agente de IA e merecem revisão de falantes nativos |
