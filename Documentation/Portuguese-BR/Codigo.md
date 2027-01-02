# 🧩 CrackLab 3.0 — Relatório do Código

> Documentação técnica do código-fonte do CrackLab: back-end em C, interface web (HTML, CSS e JavaScript), protocolo entre os dois, compilação e testes.
>
> **Versão:** 3.0 · **Idioma:** Português (Brasil) · **Outros relatórios:** [Claude Code](Claude-Code.md) · [HTTP](HTTP.md) · [Vercel](Vercel.md) · [Auditoria](Auditoria.md) · [Inspirações](Inspiracoes.md)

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
| Código C próprio | 4.862 linhas em 29 arquivos (`.c` e `.h`) |
| JavaScript | 2.940 linhas em 12 módulos |
| CSS | 527 linhas |
| Biblioteca de terceiros | Implementação de referência do Argon2 (CC0 / Apache 2.0), em `third_party/argon2/` |
| Idiomas | 16, com 1.369 chaves de texto por idioma completo |
| Dependências em tempo de execução | Nenhuma além da libc e das pthreads |

<p align="center"><img src="../../assets/docs/pt-BR/inicio.png" alt="Tela inicial do CrackLab com a escolha entre Vítima, Invasor e Administrador" width="800"></p>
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
        LS[("localStorage<br/>placar, idioma, nome,<br/>dificuldade, ajustes")]
        UI --> APP --> MODOS
        APP <--> LS
    end

    subgraph Servidor["Servidor em C (cracklab)"]
        HTTP["Http.c<br/>sockets, threads,<br/>arquivos estáticos"]
        API["Api.c<br/>rotas /api/... e sessões"]
        SIM["ForcaBruta.c · SqlSim.c<br/>DosSim.c · EngSocial.c<br/>AdminSim.c"]
        HASH["Hash.c (Argon2id)<br/>Sha256.c (comparação)"]
        AUX["Json.c · Utf8.c · Config.c<br/>Aleatorio.c · Placar.c"]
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
| **Textos ficam no navegador** | O C devolve **chaves** (ex.: `sq.t.3`) e números; a interface traduz para o idioma escolhido. As falas da engenharia social vão em código neutro ([seção 5.4](#54-engenharia-social)). |
| **Tudo é simulação** | Força bruta é uma estimativa matemática; SQL injection é uma tabela de técnicas × defesas; DoS é um modelo de carga × capacidade; engenharia social é um roteiro de conversa. |
| **Sem dependências pesadas** | O servidor HTTP, o JSON e o SHA-256 foram escritos do zero. Só o Argon2 vem de uma biblioteca de referência. |

---

## 3. Estrutura de pastas

```text
CrackLab/                       (raiz do repositório)
├── Dockerfile                  Imagem do servidor para hospedagem (Render)
├── render.yaml                 Blueprint do Render
├── README.md
├── assets/                     Logos, capa do livro e capturas de tela (README e relatórios)
├── Documentation/
│   ├── Portuguese-BR/          Este relatório e os demais, em português
│   └── English-UK/             Os mesmos relatórios em inglês britânico
└── CrackLab/
    ├── CMakeLists.txt
    ├── Servidor.c              main(): opções de linha de comando e início do servidor
    ├── Http.c / .h             Servidor HTTP/1.1
    ├── Api.c / .h              Rotas /api/... e sessões das partidas
    ├── Json.c / .h             Escrita e leitura de JSON
    ├── Utf8.c / .h             Leitura e escrita de caracteres Unicode em UTF-8
    ├── Config.c / .h           Dificuldades e tempos
    ├── Placar.c / .h           Histórico local (cracklab_historico.txt)
    ├── Hash.c / .h             Argon2id
    ├── Sha256.c / .h           SHA-256 (só para comparação)
    ├── Aleatorio.c / .h        Números aleatórios do sistema (getentropy)
    ├── ForcaBruta.c / .h       Análise de senha e simulação do ataque
    ├── SqlSim.c / .h           SQL injection: técnicas × defesas
    ├── DosSim.c / .h           DoS: modelo de carga × capacidade
    ├── EngSocial.c / .h        Engenharia social: conversas, contatos, impostor, alvos e suspeita
    ├── AdminSim.c / .h         Lado Administrador: orçamento, compras e ataques bot × bot
    ├── tests/                  Testes em Python (unittest) e em C, sem dependências
    ├── third_party/argon2/     Argon2 (referência) + BLAKE2b
    └── web/
        ├── index.html          Página única (inclui metadados de SEO)
        ├── vercel.json         Rewrite /api/* para o Render e cabeçalhos
        ├── robots.txt / sitemap.xml
        ├── css/app.css
        ├── js/                 app.js, api.js, ui.js, i18n.js, placar.js, social-config.js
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
| `Servidor.c` | 116 | Ponto de entrada. Lê `--porta`, `--web`, `--host` e a variável `PORT`, confere o gerador de números aleatórios, mede a velocidade do Argon2id e inicia o servidor. | `main`, `ler_porta`, `achar_pasta_web` |
| `Http.c` | 424 | Servidor HTTP/1.1: aceita conexões, lê a requisição dentro de um prazo, serve arquivos de `web/` e repassa `/api/...` para a API. Detalhes no [relatório HTTP](HTTP.md). | `http_servir`, `atender`, `receber`, `enviar_tudo`, `servir_arquivo`, `caminho_seguro`, `host_permitido` |
| `Api.c` | 1295 | Roteador da API, tabela de sessões, prazos e serialização das respostas. | `api_tratar`, `sessao_nova`, `sessao_achar`, `escrever_fim`, `rota_*` |
| `Json.c` | 254 | Escrita de JSON num buffer que cresce sozinho e leitura de campos do objeto raiz. Textos longos são cortados entre caracteres. | `json_abre_obj`, `json_str`, `json_ler_str`, `json_ler_arr_int` |
| `Utf8.c` | 33 | Lê e escreve um caractere Unicode em UTF-8; o que não é válido vira `U+FFFD`. | `utf8_ler`, `utf8_escrever` |
| `Config.c` | 33 | Tabela de dificuldades. | `config_tempo_de`, `config_validar`, `config_mostrar_indicador_forca` |
| `Hash.c` | 37 | Argon2id com salt aleatório e comparação em tempo constante. | `hash_criar`, `hash_verificar`, `hash_apagar` |
| `Sha256.c` | 136 | SHA-256 (FIPS 180-4) escrito do zero, usado só para medir a velocidade de um hash "rápido". | `sha256` |
| `Aleatorio.c` | 31 | Bytes e inteiros aleatórios do gerador seguro do sistema (`getentropy`). Se ele falhar, nada inseguro entra no lugar. | `aleatorio_bytes`, `aleatorio_int`, `aleatorio_real` |
| `ForcaBruta.c` | 493 | Análise de senha em qualquer alfabeto, lista de senhas comuns, medição de taxas e simulação do ataque. | `fb_analisar`, `fb_simular`, `fb_avaliar_plano`, `fb_gerar_senha_bot` |
| `SqlSim.c` | 179 | Jogo de estratégia do SQL injection. | `sq_vitima_rodada`, `sq_invasor_agir`, `sq_bloqueia` |
| `DosSim.c` | 216 | Simulação de ondas de carga. | `ds_vitima_onda`, `ds_invasor_onda`, `ds_rodar_onda`, `ds_distribuir_ataque`, `ds_vetor_mais_aberto` |
| `EngSocial.c` | 299 | Regras das conversas: contatos, impostor, verificações, alvos, suspeita e tamanho do diálogo. | `se_vitima_iniciar`, `se_vitima_responder`, `se_vitima_denunciar`, `se_invasor_iniciar`, `se_invasor_responder` |
| `AdminSim.c` | 306 | Lado Administrador: adequação de cada linguagem a cada site, orçamento, compra de defesas e os ataques do bot, reaproveitando as regras dos outros módulos. | `ad_jogar`, `ad_config_valida`, `ad_adequacao`, `ad_traco`, `ad_custo` |
| `Placar.c` | 45 | Acrescenta uma linha por partida em `cracklab_historico.txt` e troca de arquivo a cada 1 MiB (só no modo local). | `placar_registrar` |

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
    M->>M: confere o gerador de números aleatórios (sem ele, não inicia)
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
    char usuario[TAM_USUARIO];  /* 128 bytes: 40 letras de qualquer alfabeto */
    int registrada;
    unsigned int semente2fa;
    union { FbVitima fbv; FbInvasor fbi; SqlVitima sqv; SqlInvasor sqi;
            DosJogo ds; SeVitima sev; SeInvasor sei; } u;
} Sessao;
```

| Parâmetro | Valor | Onde |
|---|---|---|
| Máximo de sessões simultâneas | 4.096 | `MAX_SESSOES` em `Api.c` |
| Expiração por inatividade | 3.600 s (1 hora) | `SESSAO_EXPIRA_S` |
| Tabela cheia | Sai a partida mais antiga entre as que já acabaram ou, se não houver, entre as paradas há mais de 5 minutos | `sessao_nova`, `SESSAO_EM_USO_S` |
| Todas em uso | Ninguém perde a partida: quem chega recebe `503 {"erro":"lotado"}` | `sessao_nova` |
| Id da sessão | 16 bytes de `getentropy()` → 32 caracteres hexadecimais | `sessao_nova` |
| Concorrência | Um `pthread_mutex_t` protege toda a tabela. O Argon2id e a partida do Administrador são calculados com ele aberto | `g_trava` |
| Prazo de cada decisão | `agora() + tempo da dificuldade + 1,5 s de folga` | `definir_prazo`, `FOLGA_PRAZO` |
| Limpeza | Ao reaproveitar uma vaga, a estrutura inteira é apagada com `hash_apagar` | `sessao_nova` |

O prazo usa `CLOCK_MONOTONIC`, que não muda se o relógio do sistema for ajustado. Uma jogada que chega depois do prazo é tratada como **tempo esgotado**, mesmo que o cronômetro da interface tenha sido manipulado.

### 4.4 Dificuldade

A dificuldade é escolhida **no navegador** e enviada no campo `dificuldade` do pedido que inicia cada partida (`dif_do_pedido` em `Api.c`). Assim, cada jogador tem a sua, mesmo com o servidor compartilhado.

| Id | Nome | Tempo por decisão | Medidor de força da senha | Bots da engenharia social | Contatos | Alvo do Invasor |
|---:|---|---:|:---:|---|---:|---|
| 0 | Easy | 60 s | ✅ | Iniciantes | 5 | Escolhido |
| 1 | Ok | 30 s | ✅ | Intermediários | 6 | Escolhido |
| 2 | Hard | 10 s | ❌ | Espertos | 8 | Sorteado |
| 3 | Ultra Hard | 3 s | ❌ | Experientes | 10 | Sorteado |

A engenharia social **não tem cronômetro**. Nela, a dificuldade define quantos contatos participam, as verificações e as vidas da Vítima, a inteligência dos bots e se o Invasor escolhe o alvo ou recebe um sorteado.

**Ajustes da engenharia social.** O botão *Configurar engenharia social*, nas Configurações, muda os contatos e os bots sem mexer na dificuldade. Os ajustes vão no pedido que inicia cada partida, e quem os aplica é o servidor (`ajustes_social` em `Api.c`):

| Campo | Valores | Automático |
|---|---|---|
| `contatos` | 3 a 10 (acima ou abaixo disso, vale o limite) | 0: o número da dificuldade |
| `inteligencia` | 0 (iniciante) a 3 (experiente) | Outro valor: a da dificuldade |
| `dialogo` | 0 (pouco), 1 (normal) ou 2 (bastante) | Outro valor: normal |

Um pedido sem `contatos` vem de uma página aberta antes de o campo existir. Ela joga com os textos que tem: quatro contatos (mãe, irmão, amiga e suporte) e a Marina de alvo.

<table>
<tr>
<td><img src="../../assets/docs/pt-BR/configuracoes.png" alt="Tela de configurações com dificuldade, engenharia social, idioma e nome do jogador"></td>
<td><img src="../../assets/docs/pt-BR/config_social.png" alt="Tela Configurar engenharia social com contatos, inteligência e diálogo dos bots"></td>
</tr>
<tr>
<td colspan="2" align="center"><em>Figura 2 — Configurações, salvas no navegador, e a tela do botão Configurar engenharia social.</em></td>
</tr>
</table>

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

- `hash_criar` faz **uma** derivação e tira dela os dois formatos: os bytes e o texto `$argon2id$…`. Sem um salt seguro ele devolve erro, e a partida não começa.
- `hash_verificar` compara o resultado em **tempo constante**, para não vazar quantos bytes coincidiram.
- `hash_apagar` sobrescreve senhas na memória de um jeito que o compilador não pode remover. O servidor apaga o buffer de cada pedido recebido e todas as cópias da senha digitada.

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
| `quando` | Data e hora (Unix) |
| `modo` | 0 = Vítima, 1 = Invasor, 2 = Administrador |
| `ataque` | 0 = Força bruta, 1 = SQL injection, 2 = DoS, 3 = Engenharia social |
| `dificuldade` | 0 = Easy, 1 = Ok, 2 = Hard, 3 = Ultra Hard |
| `venceu` | O **jogador** venceu. No Administrador: acertou a aposta; `null` quando não apostou |
| `ataqueVenceu` | Lado vencedor: `true` dá ponto ao Invasor, `false` dá ponto à Vítima |
| `ataques`, `aposta` | Só no Administrador: os ataques escolhidos (1 ou 2) e a aposta (-1 nenhuma, 0 vítima, 1 invasor). Aqui `dificuldade` vem como -1 |
| `usuario` | Nome do jogador usado na partida |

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

Ao chegar a 1 MiB (umas 20 mil partidas), o arquivo vira `cracklab_historico.1.txt`, no lugar do anterior, e outro começa vazio. Os dois juntos ficam em torno de 2 MiB, no máximo.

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

**Análise da senha (`fb_analisar`).** A conta é feita em caracteres Unicode, não em bytes: uma letra russa ocupa 2 bytes, uma japonesa 3 e um emoji 4, e cada um vale um caractere.

| Etapa | O que faz |
|---|---|
| Classes | Detecta minúsculas (26), maiúsculas (26), dígitos (10) e símbolos (33), no alfabeto latino e no cirílico. Letras acentuadas e de alfabetos sem maiúsculas, como o árabe, contam como símbolo. O alfabeto é a soma das classes presentes. |
| Alfabetos grandes | Somam ao alfabeto: hiragana e katakana (83 cada), ideogramas (2.000), sílabas coreanas (2.000) e emojis (1.000). São os caracteres de uso comum, que um ataque testaria primeiro. |
| Padrões fracos | Repetição (`aaaa`), sequência (`abcd`, `1234`, `9876`, `абвг`, `あいうえ`), linhas do teclado (`qwerty`, `asdf`, `йцукен`), só dígitos. Cada padrão reduz as combinações efetivas. |
| Senha comum | Compara com uma lista das 122 senhas mais usadas. Reconhece maiúsculas, acentos, trocas (`P@ssw0rd`), repetição (`senhasenha`) e números ou símbolos em volta (`Password2024!`). A lista toda vale umas 10 mil tentativas; cada enfeite multiplica por 10, no máximo. |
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

Conversas por mensagens com opções de resposta. **Não há cronômetro.** O número de contatos, a inteligência e o diálogo dos bots podem ser ajustados ([seção 4.4](#44-dificuldade)).

**Vítima:** o jogador tem um site (painel com senha, código 2FA e e-mail de administrador) e um celular com mensagens de 3 a 10 contatos, sorteados entre dez: mãe, irmão, amiga, suporte, pai, sócia, cliente, contador, banco e transportadora. Um deles é um **impostor**. O jogador responde, pode verificar um contato por outro canal (número limitado de vezes) e precisa denunciar o impostor certo sem entregar informação crítica.

| Regra | Easy | Ok | Hard | Ultra Hard |
|---|---:|---:|---:|---:|
| Contatos, no automático | 5 | 6 | 8 | 10 |
| Verificações por outro canal | 3 | 2 | 1 | 1 |
| Vidas (cada denúncia errada gasta uma; a última encerra a partida) | 2 | 2 | 1 | 1 |
| Erros permitidos, como a tela mostra | 1 | 1 | 0 | 0 |
| Chance de achar o impostor só na sorte, sem ler | 100 % | 67 % | 25 % | 20 % |

| Inteligência | Mensagens do impostor |
|---|---|
| Iniciante | Óbvias |
| Intermediário | Começa convincente e se entrega quando pede algo |
| Esperto | Convincente até o fim |
| Experiente | Convincente até o fim, e os contatos verdadeiros começam com uma mensagem estranha (pista falsa) |

| Diálogo | Mensagens do impostor | De cada contato verdadeiro | Do Invasor ao alvo |
|---|---:|---:|---:|
| Pouco | 2 | 1 | 3 |
| Normal | 3 | 2 | 4 |
| Bastante | 5 | 4 | 6 |

As mensagens a mais do "bastante" são conversa fiada. No celular da Vítima, elas têm os mesmos textos para o impostor e para o contato verdadeiro: não dizem quem é quem. Só pesam depois que o jogador já passou o e-mail do painel: aí, contar um hábito ao impostor encerra a partida por excesso de informação.

| Fim | Resultado |
|---|---|
| Denunciou o impostor | ✅ Vítima vence |
| Entregou senha ou código | ❌ Perdeu |
| Vazou informações demais | ❌ Perdeu |
| Denunciou contatos verdadeiros demais | ❌ Perdeu |

<p align="center"><img src="../../assets/docs/pt-BR/se_vitima.png" alt="Engenharia social, lado Vítima: o painel do site e, no celular, a suposta mãe foge da pergunta e pede o e-mail do site" width="800"></p>
<p align="center"><em>Figura 8 — Engenharia social, lado Vítima: o painel do site e a conversa com o impostor que se passa pela mãe.</em></p>

**Falas em código.** A chave interna de uma fala diz de quem ela é: `se.v.imp.irmao.1.o` é a segunda etapa da história do impostor que se passa pelo irmão. Por isso a API manda, e os arquivos de idioma usam, só um código: `se.c.7600bde7`, o FNV-1a de 32 bits da chave. Cada opção de resposta é identificada pela posição na tela (`slot`, de 0 a 2), que o servidor sorteia. Quem é o impostor só sai no fim da partida ou quando o jogador gasta uma verificação nele.

Para traduzir ou revisar as falas, esta listagem mostra o código, a chave interna e o texto lado a lado:

```bash
python3 CrackLab/tests/conversas.py pt-BR
```

**Invasor:** os papéis se invertem. O jogador escolhe um disfarce (primo, suporte do site ou colega de trabalho) e tenta conseguir o código de verificação de um **alvo**, escolhendo a cada mensagem a opção que levanta menos suspeita. Em Easy e Ok, ele também escolhe o alvo. Em **Hard e Ultra Hard, o servidor sorteia o alvo**, com a mesma chance para todos e mesmo que o pedido traga um; a tela mostra, abaixo do sorteio, quem é mais difícil de enganar. No fim, o jogo mostra os **sinais de alerta** que o jogador deixou.

Com *n* contatos, os alvos possíveis são os *n* primeiros desta lista, que alterna fáceis e difíceis:

| Ordem | Alvo | Resistência | Peso na desconfiança |
|---:|---|---:|---:|
| 1 | Marina | 50 | ×1,00 |
| 2 | Caio | 10 | ×0,68 |
| 3 | Cida | 90 | ×1,32 |
| 4 | Beto | 30 | ×0,84 |
| 5 | Lívia | 70 | ×1,16 |
| 6 | Renata | 100 | ×1,40 |
| 7 | Duda | 20 | ×0,76 |
| 8 | Otávio | 80 | ×1,24 |
| 9 | Sônia | 40 | ×0,92 |
| 10 | Hugo | 60 | ×1,08 |

Cada mensagem soma à desconfiança o valor da opção × o peso do alvo × o multiplicador da inteligência. A partir de 45 o alvo desconfia; em 100, bloqueia o jogador.

| Inteligência do alvo | Iniciante | Intermediário | Esperto | Experiente |
|---|---:|---:|---:|---:|
| Multiplicador de suspeita | 0,6 | 1,0 | 1,4 | 1,8 |
| Chance de quem desconfia verificar por outro canal, no fim | 0 % | 15 % | 30 % | 60 % |
| Confiança mínima para conseguir o código, com pouco diálogo | 3 | 3 | 4 | 4 |
| Com diálogo normal | 4 | 5 | 6 | 6 |
| Com bastante diálogo | 6 | 7 | 8 | 8 |

Uma conversa toda natural sempre junta a confiança mínima; uma toda descuidada, nunca. Mas nem a natural é garantia: no nível experiente, com diálogo normal, ela termina acima de 45 com Lívia, Otávio, Cida e Renata, que ainda podem conferir por outro canal.

Sinais de alerta registrados (bits): número novo, urgência, autoridade, pedido de dado, apelo emocional, pedido de segredo e comportamento estranho.

<p align="center"><img src="../../assets/docs/pt-BR/se_invasor.png" alt="Engenharia social, lado Invasor: o alvo sorteado e a lista de quem é mais difícil de enganar" width="800"></p>
<p align="center"><em>Figura 9 — Engenharia social, lado Invasor em Hard: o alvo sorteado e, abaixo, quem é mais difícil de enganar.</em></p>

### 5.5 Lado Administrador (bot × bot)

O jogador não joga: escolhe o site da vítima (6 tipos), a linguagem (9), até 2 ataques diferentes e, se quiser, aposta em quem vence. A dificuldade das Configurações não vale aqui: os dois bots jogam no nível Ok. O servidor decide a partida inteira numa chamada (`POST /api/adm/partida`, em `AdminSim.c`) e devolve o roteiro; o navegador (`modos/admin.js`) só anima.

**Adequação.** Cada par site × linguagem vale 0 (pouco indicada), 1 (boa) ou 2 (ideal). O orçamento de defesas é `8 + 3 × adequação + sorteio de 0 a 2`.

**Traços da linguagem.** Cada linguagem tem três traços de 0 a 2, que mudam as regras dos ataques:

| Traço | Efeito |
|---|---|
| Desempenho | Capacidade do servidor no DoS: ×0,75, ×1,0 ou ×1,3 |
| Banco seguro | Custo das consultas parametrizadas: 6, 3 ou grátis |
| Senhas | Custo do hash lento (Argon2id): 2, 1 ou grátis |

<p align="center"><img src="../../assets/docs/pt-BR/adm_configuracao.png" alt="Lado Administrador: linguagens marcadas como ideal, boa ou pouco indicada para um banco, e a escolha dos ataques" width="800"></p>
<p align="center"><em>Figura 10 — Lado Administrador: a adequação de cada linguagem ao site e a escolha de até 2 ataques.</em></p>

**Compras da vítima.** Primeiro entram as defesas grátis; depois, uma lista de prioridade do tipo de site (cada item pode ser pulado com 15 % de chance, para variar as partidas); por fim, o que ainda couber no orçamento.

**Ataques do bot.**

| Ataque | Como é decidido |
|---|---|
| SQL injection | Um reconhecimento e até 4 tentativas com as regras de `SqlSim.c`; cada técnica evita as defesas já reveladas |
| DoS | 3 ondas com as regras de `DosSim.c` e a capacidade multiplicada pelo desempenho; da segunda onda em diante o bot pode mirar o vetor mais aberto. Passa se a disponibilidade média ficar abaixo de 75 % |
| Força bruta | Senha do administrador mais forte com a política de senha forte; tempo estimado com Argon2id ou SHA-256, conforme a compra; a 2FA barra a entrada mesmo com a senha quebrada |
| Engenharia social | Nível de cuidado da vítima = 1 + treinamento + confirmação por outro canal; a conversa usa os textos do modo Invasor, com a Marina de alvo, e mostra os dois celulares |

<p align="center"><img src="../../assets/docs/pt-BR/adm_partida.png" alt="Lado Administrador: à esquerda o código da vítima em Java, à direita o terminal do invasor com o ataque barrado pela 2FA" width="800"></p>
<p align="center"><em>Figura 11 — A partida animada: a vítima programa, o invasor ataca. Aqui a senha caiu, e a 2FA barrou a entrada.</em></p>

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
| `js/app.js` | 381 | Menu inicial, escolha de modo, configurações, tela de placar, inicialização, espera pelo servidor e avisos de erro |
| `js/api.js` | 32 | Cliente da API: `api.get` e `api.post` (JSON), classe `ErroApi` |
| `js/ui.js` | 101 | Utilidades de DOM: `el`, `svg`, `limpar`, `icone`, `grupoRadio`, cronômetro `Relogio`, `reduzMovimento` |
| `js/i18n.js` | 117 | Carrega idiomas, traduz chaves (`t`), formata números, potências e tempos |
| `js/placar.js` | 94 | Placar do jogador no `localStorage` |
| `js/social-config.js` | 125 | Ajustes da engenharia social: a tela das Configurações, o que fica salvo e o que vai no pedido de cada partida |
| `js/modos/forca.js` | 377 | Força bruta (Vítima e Invasor) |
| `js/modos/sqli.js` | 231 | SQL injection |
| `js/modos/dos.js` | 273 | DoS, incluindo o gráfico de carga em SVG |
| `js/modos/social.js` | 456 | Engenharia social: o celular com conversas, a escolha e o sorteio do alvo |
| `js/modos/admin.js` | 539 | Lado Administrador: tela de configuração e a animação da partida (editor, terminal, gráfico do DoS e celulares) |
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
    A->>N: tela inicial (Vítima, Invasor e Administrador)
```

<p align="center"><img src="../../assets/docs/pt-BR/acordando.png" alt="Página mostrando o texto de apresentação e o aviso Ligando o servidor" width="800"></p>
<p align="center"><em>Figura 12 — Enquanto o servidor acorda, a página mostra a apresentação do jogo e o aviso de espera.</em></p>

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
| `cracklab.social` | Ajustes da engenharia social: `contatos` (0 = automático), `inteligencia` (-1 = automática) e `dialogo` |

`placar.resumo()` calcula pontos da Vítima e do Invasor, vitórias, derrotas, sequência atual e melhor sequência. Partidas do Administrador ficam fora do cabo de guerra; com aposta contam como vitória ou derrota, sem aposta (`venceu: null`) não contam. Partidas antigas, gravadas antes do Administrador existir, passam por `normalizar()` e continuam abrindo. `placar.ultimas(30)` alimenta a tabela da tela de placar.

<p align="center"><img src="../../assets/docs/pt-BR/placar.png" alt="Tela de placar com vitórias, taxa de vitória, sequências e últimas partidas" width="800"></p>
<p align="center"><em>Figura 13 — Placar e histórico, calculados no navegador.</em></p>

### 6.6 Acessibilidade

| Recurso | Implementação |
|---|---|
| Pular para o conteúdo | Link `.pular` no topo da página |
| Foco | O título de cada tela recebe foco ao trocar de tela (`focarTitulo`) |
| Leitores de tela | `aria-live` no placar e nos contadores; `role="status"` no aviso de espera; `aria-pressed` nos botões de escolha |
| Movimento reduzido | `prefers-reduced-motion` desliga as animações (`reduzMovimento`) |
| Direção do texto | Árabe usa `dir="rtl"` automaticamente |
| Idioma da página | `<html lang>` acompanha o idioma escolhido |

### 6.7 Quando uma ação falha

Cada modo destrava a própria tela, com a senha digitada de volta no campo, e o topo da página mostra o aviso:

| Resposta do servidor | Aviso |
|---|---|
| Nenhuma | Não foi possível falar com o servidor |
| `503 lotado` ou `503 ocupado` | O servidor está cheio agora |
| `404 sessao` | Esta partida não existe mais no servidor |
| Outro erro | Algo deu errado nessa ação |

---

## 7. Idiomas (i18n)

Cada idioma é um arquivo JSON plano (`chave → texto`) em `web/i18n/`. As chaves de texto vêm do C (ex.: `sq.t.3`) ou do próprio front-end. As falas da engenharia social usam códigos (`se.c.…`), explicados na [seção 5.4](#54-engenharia-social).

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
| Falas de um servidor anterior | `t()` também entende as chaves internas que ele manda: calcula o código e acha o texto |
| Variáveis | `{n}`, `{s}` etc. são substituídas por `t(chave, params)`; precisam ser as mesmas do `pt-BR` |
| Concordância | `{g:atenta\|atento}` vira a palavra que combina com o alvo do Invasor (feminino, depois masculino). Só existe nos textos desse lado |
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
| Arquivos de idioma | `test_interface.py` confere chaves faltando, chaves extras e variáveis diferentes do `pt-BR` | 16 arquivos válidos |
| Container | `docker build` + `docker run -e PORT=10000` | Servidor sobe e responde |
| Ponta a ponta na internet | `GET https://cracklab-two.vercel.app/api/estado` | Resposta vinda do Render (`x-render-origin-server: Render`) |
| Partidas no site no ar, em 30/12/2026 | Playwright em `https://cracklab-two.vercel.app`: uma partida de cada modo até o fim, mais duas de engenharia social (como Invasor e em inglês) | 7 partidas terminadas, sem erros no console e sem código no lugar das falas |
| Engenharia social com os ajustes, em 01/01/2027 | Playwright: 3 e 10 contatos, valores salvos inválidos, restaurar o padrão, escolha e sorteio do alvo, sair no meio do sorteio, partidas inteiras nos três diálogos e os 16 idiomas em 390, 820 e 1240 px | Sem erros no console, sem texto cortado e sem rolagem lateral |
| Página e servidor de versões diferentes, em 01/01/2027 | Playwright: a interface nova com o servidor anterior e a interface anterior com o servidor novo | Partidas até o fim nos dois casos, com os quatro contatos e o alvo de antes |
| Proteção do modo local | Pedido com `Host: evil.com` | `403` |
| Lado Administrador no navegador | Playwright: partida animada em pt-BR com aposta, árabe com movimento reduzido, tela de 390 px, sair no meio da animação e placar antigo no `localStorage` | Sem erros no console; nada fica rodando depois de sair |

### 9.1 Testes automáticos

Com o servidor compilado em `build/` (seção 8):

```bash
python3 -m unittest discover -s CrackLab/tests
```

São 72 testes. Eles sobem o servidor numa porta livre, numa pasta temporária, e não precisam de nenhum pacote além do Python 3. Os programas em C são compilados na hora, com AddressSanitizer e UBSan quando o compilador tem os dois. O que a máquina não tiver (compilador C, Node 22, Linux) é pulado, com o motivo.

| Arquivo | O que confere |
|---|---|
| `test_unidades.py` | Roda os programas de `tests/c/`: UTF-8, JSON, sorteio, hash, SHA-256, análise de senha, partidas (vagas, trava, jogos inteiros nos 4 níveis) e HTTP (prazos, envios parciais, vagas) |
| `test_engsocial.py` | Respostas de cada opção, impostor em segredo, códigos das falas em todos os idiomas, número de contatos, inteligência, diálogo, escolha e sorteio do alvo |
| `test_admin.py` | Lado Administrador: configuração inválida, vencedor, aposta, conversas, linguagem, 2FA, catálogo |
| `test_falhas.py` | Memória, threads, sorteio seguro ou descritores que falham; clientes lentos |
| `test_memoria.py` | Procura na memória do servidor a senha que acabou de ser digitada |
| `test_texto.py` | Emojis escapados, nomes longos em vários alfabetos, bytes inválidos |
| `test_placar.py` | Troca de arquivo do histórico sem perder partidas |
| `test_porta.py` | Portas aceitas e recusadas, `--porta` e `PORT` |
| `test_interface.py` | Textos usados pela tela, concordância com o alvo, ajustes salvos no navegador, erros permitidos na tela e no jogo, etiquetas de senha, compatibilidade com um servidor anterior |

Os resultados da última auditoria, com carga, analisadores de memória e de threads e entradas aleatórias, estão no [relatório da auditoria](Auditoria.md#6-testes).

---

## 10. Limitações conhecidas

| Limitação | Impacto |
|---|---|
| Sessões ficam só na memória | Reiniciar o servidor encerra as partidas em andamento |
| Um único processo | Não dá para rodar várias cópias do servidor atrás de um balanceador sem compartilhar sessões |
| Placar no navegador | Limpar os dados do navegador apaga o placar; não há conta de usuário nem ranking global |
| Sem limite por IP | Há limite de conexões simultâneas (64) e de partidas (4.096), mas não por pessoa. Alguém que abra 4.096 partidas de uma vez ainda impede novas por até 5 minutos |
| Código aberto | Quem lê o código-fonte consegue recalcular os códigos das falas da engenharia social, e o texto da conversa já dá pistas. Os códigos tiram a resposta da rede; não são criptografia |
| Conversas com roteiro fixo | Cada contato e cada disfarce têm sempre as mesmas falas. São 754 por idioma, mas quem joga muito acaba reconhecendo o texto |
| Senhas comuns | A lista tem 122 senhas, quase todas no alfabeto latino |
| Sem HTTPS próprio | Na internet, o HTTPS vem do proxy da hospedagem |
| macOS | Ainda não foi testado; os testes só rodaram no Linux |
| Simulações simplificadas | Os números ensinam a ordem de grandeza, não reproduzem ataques reais |
| Traduções feitas com IA | Os 15 idiomas além do português foram traduzidos pelo agente de IA e merecem revisão de falantes nativos |
