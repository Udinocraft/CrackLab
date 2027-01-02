<p align="center">
  <img src="assets/cracklab_banner.webp" alt="CrackLab, Cyber Security Toolkit: crocodilo de capuz no computador, com os modos Bruteforce Tool, SQL Injection, Engenharia Social e DoS" width="560">
</p>

<h1 align="center">CrackLab</h1>

<p align="center">
  <strong>Break passwords. Understand security.</strong>
</p>

<p align="center">
  Educational cybersecurity game: C back-end, web interface, Argon2id
</p>

<p align="center">
  <img src="https://img.shields.io/badge/Language-C-blue?style=flat-square&logo=c">
  <img src="https://img.shields.io/badge/Standard-C11-blue?style=flat-square">
  <img src="https://img.shields.io/badge/Platform-Linux%20%7C%20macOS%20%7C%20POSIX-lightgrey?style=flat-square&logo=linux">
  <img src="https://img.shields.io/badge/Hash-Argon2id-green?style=flat-square">
  <img src="https://img.shields.io/badge/Interface-Web-orange?style=flat-square&logo=html5">
  <img src="https://img.shields.io/badge/Languages-16-blueviolet?style=flat-square">
  <img src="https://img.shields.io/badge/Project-Educational-brightgreen?style=flat-square">
</p>

---

# 🇧🇷 Português Brasileiro

## 📑 Índice

1. Sobre o projeto
2. Novidades da versão 3.0
3. Objetivos
4. Lados e modos de jogo
5. Dificuldades
6. Idiomas
7. Capturas de tela
8. Instalação e execução
9. Arquitetura
10. Argon2id
11. Segurança do próprio CrackLab
12. Inspirações: THC-Hydra e *Técnicas para Hackers*
13. Desafios e evolução do desenvolvimento
14. Próximas atualizações
15. Limitações
16. Documentação técnica
17. Inteligência Artificial
18. Créditos

---

## 🔐 Sobre o projeto

O **CrackLab** é um jogo educacional de cibersegurança. O back-end é escrito em C e roda um pequeno servidor local; a interface visual é uma página web aberta no navegador.

Em cada partida você escolhe um lado:

- **Vítima:** você defende seu site, seus dados e suas senhas contra o bot.
- **Invasor:** você ataca o site do bot e descobre onde a defesa falha.
- **Administrador:** você monta o confronto e assiste bot contra bot, com aposta opcional em quem vence.

Vítima e Invasor têm os mesmos quatro modos: **Força bruta**, **SQL injection**, **DoS** e **Engenharia social**.

**Todo ataque no CrackLab é simulado.** Nenhum modo envia tráfego de rede, monta consultas SQL ou tenta quebrar senhas de verdade. Os modos usam modelos e estimativas para mostrar *por que* uma defesa funciona ou falha. Afinal, descobrir que sua senha é fraca dentro de um laboratório é bem melhor do que descobrir isso quando alguém já está dentro da sua conta.

## ✨ Novidades da versão 3.0

| Antes (2.1) | Agora (3.0) |
|---|---|
| Interface de terminal | Interface web, ligada ao back-end em C por uma API JSON local |
| SHA-256 para guardar a senha | **Argon2id** com salt aleatório (SHA-256 fica só como comparação) |
| Um modo (força bruta) | Quatro modos: força bruta, SQL injection, DoS e engenharia social |
| Vítima e Cracker | Vítima e Invasor, com os quatro modos em cada lado, e **Administrador**, que assiste bot contra bot |
| 14 idiomas | 16 idiomas: entraram **árabe** (com layout da direita para a esquerda) e **espanhol latino-americano** |
| Menu numérico | Menu de configurações com dificuldade, idioma e nome do jogador |

A interface de terminal (`Menu.c`, `Perfil.c`, `Bruteforce.c`, `Idioma.c`, `Cores.h`) foi substituída pela interface web. Ela continua disponível no histórico do Git.

## 🎯 Objetivos

**Cibersegurança:**

- Entender por que comprimento e variedade tornam uma senha forte.
- Ver na prática a diferença entre um hash rápido (SHA-256) e um hash lento e caro em memória (Argon2id).
- Conhecer as técnicas de SQL injection e as defesas recomendadas pela OWASP.
- Entender como ataques de negação de serviço derrubam um site e quais defesas ajudam.
- Reconhecer os sinais de golpe em mensagens: número novo, pressa, autoridade, pedido de código.

**Programação:**

- Escrever um servidor HTTP em C com sockets POSIX e threads.
- Separar regras do jogo (C) e apresentação (HTML, CSS e JavaScript).
- Integrar uma biblioteca de criptografia de referência (Argon2).
- Montar um sistema de tradução com 16 idiomas, incluindo um da direita para a esquerda.

## 🎮 Lados e modos de jogo

| Modo | 🛡️ Vítima | 🎯 Invasor |
|---|---|---|
| 🔓 **Força bruta** | Crie uma senha antes do tempo acabar. Ela é guardada com Argon2id e o jogo estima quanto tempo um atacante levaria para encontrá-la. | O bot cria uma senha. Monte o plano de ataque (classes de caracteres e comprimentos): estreito demais pode não cobrir a senha; largo demais demora além da janela de ataque. |
| 💉 **SQL injection** | Antes de cada rodada, compre defesas para o banco de dados (consultas parametrizadas, privilégio mínimo, WAF...). Seus dados precisam sobreviver a todas as rodadas. | O bot protegeu o site com defesas escondidas. Cada tentativa testa uma técnica; o reconhecimento revela uma defesa, mas gasta uma tentativa. |
| 🌊 **DoS** | São 5 ondas de tráfego. Escolha defesas dentro do orçamento (CDN, cache, limite de requisições...) e mantenha a disponibilidade média em 75% ou mais. | Distribua pontos entre três vetores a cada onda. O bot reage ao que você fez na onda anterior. |
| 💬 **Engenharia social** | Você tem o painel do seu site e um celular no canto da tela. De 3 a 10 contatos mandam mensagens (família, amiga, suporte, sócia, cliente, contador, banco, transportadora); um deles é um impostor querendo dados do site. Responda escolhendo opções, ligue para o número que você já tinha salvo para conferir e denuncie quem for o impostor. | Os papéis se invertem: escolha um disfarce (primo, suporte, colega de trabalho) e tente conseguir o código de verificação do alvo sem levantar suspeita. Em Easy e Ok você escolhe o alvo; em Hard e Ultra Hard ele é sorteado. No fim, o jogo mostra os sinais de alerta que você deixou. |

Depois de cada partida dá para jogar de novo, trocar de lado ou escolher outro ataque. O placar no topo funciona como um cabo de guerra entre Vítima e Invasor, e a tela **Placar** mostra vitórias, derrotas, sequências e as últimas partidas.

### 🟣 Lado Administrador

No lado roxo você não joga: monta o confronto e assiste aos dois bots.

1. **Site da vítima:** Banco, Loja online, Rede social, Hospital, Blog de notícias ou Jogo online.
2. **Linguagem:** Python, C, C++, Rust, Java, Go, JavaScript, PHP ou TypeScript. Cada uma aparece como *ideal*, *boa* ou *pouco indicada* para o site escolhido. Quanto melhor a escolha, maior o orçamento de defesas. A linguagem também muda o custo de algumas defesas: consultas parametrizadas e hash lento de senha saem de graça onde a linguagem já traz isso pronto, e o desempenho muda quanto tráfego o servidor aguenta no DoS.
3. **Até 2 ataques:** força bruta, SQL injection, DoS e engenharia social. O invasor vence se pelo menos um passar.
4. **Aposta (opcional):** vítima ou invasor.

Durante a partida aparecem a vítima escrevendo o código de login, as defesas compradas, o terminal do invasor preparando cada ataque, o monitor do servidor no DoS e, na engenharia social, os celulares dos dois lados. No fim, o jogo diz quem venceu, se a aposta acertou e o que a linguagem e o site mudaram.

No placar, as partidas do Administrador ganham etiqueta roxa. Aposta certa conta como vitória e errada como derrota; sem aposta, a partida só entra no histórico. O cabo de guerra Vítima × Invasor não conta essas partidas.

## ⚙️ Dificuldades

| Dificuldade | Tempo por decisão | Engenharia social: bots | Contatos | Alvo do Invasor |
|---|---:|---|---:|---|
| 🟢 Easy | 60 segundos | Iniciantes | 5 | Você escolhe |
| 🟡 Ok | 30 segundos | Intermediários | 6 | Você escolhe |
| 🔴 Hard | 10 segundos | Espertos | 8 | Sorteado |
| 🟣 Ultra Hard | 3 segundos | Experientes | 10 | Sorteado |

- Em força bruta, SQL injection e DoS, a dificuldade define o tempo de cada decisão.
- Em Hard e Ultra Hard, o medidor de força da senha some e as pistas diminuem.
- **A engenharia social não tem cronômetro.** Nela, a dificuldade muda o número de contatos, as suas chances e o nível dos bots: quanto mais alto, mais convincente o impostor (no lado Vítima) e mais desconfiado o alvo (no lado Invasor).
- **O lado Administrador ignora a dificuldade.** Os dois bots jogam em nível intermediário, com um pouco de sorte em cada partida.

### 💬 Configurar engenharia social

Nas Configurações, o botão **Configurar engenharia social** ajusta esse modo sem mexer na dificuldade:

| Ajuste | Opções |
|---|---|
| **Contatos** | De 3 a 10, ou automático (segue a dificuldade). Como Vítima, é quem manda mensagem; como Invasor, são os alvos possíveis. |
| **Inteligência dos bots** | Iniciante, Intermediário, Esperto, Experiente ou automática (segue a dificuldade). |
| **Diálogo dos bots** | Pouco (vão direto ao ponto), Normal ou Bastante (puxam assunto antes de pedir algo). |

Em **Hard** e **Ultra Hard**, o Invasor não escolhe quem atacar: o alvo sai num sorteio, e logo abaixo o jogo mostra quem é mais difícil de enganar.

## 🌍 Idiomas

| Código | Idioma |
|---|---|
| 🇧🇷 pt-BR | Português Brasileiro |
| 🇵🇹 pt-PT | Português Europeu |
| 🇺🇸 en-US | Inglês Americano |
| 🇬🇧 en-GB | Inglês Britânico |
| 🇪🇸 es | Espanhol (Espanha) |
| 🇦🇷🇨🇴🇨🇱🇪🇨🇺🇾🇳🇮🇬🇹🇨🇺🇲🇽🇭🇳🇻🇪 es-419 | Espanhol Latino-Americano **(novo)** |
| 🇸🇦 ar | Árabe **(novo, layout RTL)** |
| 🇨🇳 zh | Chinês |
| 🇫🇷 fr | Francês |
| 🇮🇹 it | Italiano |
| 🇩🇪 de | Alemão |
| 🇯🇵 ja | Japonês |
| 🇰🇷 ko | Coreano |
| 🇷🇺 ru | Russo |
| 🇳🇱 nl | Holandês |
| 🇸🇪 sv | Sueco |

Os textos ficam em `CrackLab/web/i18n/*.json`. Variantes regionais (pt-PT, en-GB, es) guardam só o que muda em relação ao idioma base. Em árabe, a página inteira é espelhada (`dir="rtl"`).

## 📸 Capturas de tela

<p align="center">
  <img src="assets/web_inicio.png" alt="Tela inicial: escolha entre Vítima, Invasor e Administrador" width="800">
</p>
<p align="center"><em>Tela inicial: escolha o lado. O cabo de guerra no topo mostra o placar.</em></p>

<p align="center">
  <img src="assets/web_forca_bruta.png" alt="Força bruta, lado Vítima: resultado com comparação entre Argon2id e SHA-256" width="800">
</p>
<p align="center"><em>Força bruta (Vítima): a senha guardada como Argon2id e a comparação com SHA-256.</em></p>

<p align="center">
  <img src="assets/web_sqli.png" alt="SQL injection, lado Vítima: defesas do banco de dados e registro dos ataques" width="800">
</p>
<p align="center"><em>SQL injection (Vítima): defesas à venda, integridade dos dados e o que cada ataque conseguiu.</em></p>

<p align="center">
  <img src="assets/web_engenharia_social.png" alt="Engenharia social, lado Vítima: painel do site e celular com a lista de contatos" width="800">
</p>
<p align="center"><em>Engenharia social (Vítima) em Ultra Hard: dez contatos no celular, e um deles é o impostor.</em></p>

<p align="center">
  <img src="assets/docs/pt-BR/se_invasor.png" alt="Engenharia social, lado Invasor: alvo sorteado e lista de quem é mais difícil de enganar" width="800">
</p>
<p align="center"><em>Engenharia social (Invasor) em Hard: o alvo sorteado e, abaixo, quem é mais difícil de enganar.</em></p>

<p align="center">
  <img src="assets/docs/pt-BR/config_social.png" alt="Tela Configurar engenharia social: contatos, inteligência e diálogo dos bots" width="800">
</p>
<p align="center"><em>Configurar engenharia social: contatos, inteligência e diálogo dos bots.</em></p>

<p align="center">
  <img src="assets/web_dos.png" alt="DoS, lado Vítima: ondas, orçamento e defesas" width="800">
</p>
<p align="center"><em>DoS (Vítima): ataque previsto, orçamento e histórico das ondas.</em></p>

<p align="center">
  <img src="assets/web_administrador.png" alt="Lado Administrador: código da vítima, terminal do invasor e defesas compradas" width="800">
</p>
<p align="center"><em>Administrador: bot contra bot, com o código da vítima, o terminal do invasor e as defesas compradas.</em></p>

## 💻 Instalação e execução

### Requisitos

- Compilador C11 (GCC ou Clang).
- CMake 3.10 ou mais recente (opcional, mas recomendado).
- Linux, macOS ou outro sistema POSIX. No Windows, use o WSL.
- Um navegador moderno.

Não é preciso instalar nenhuma biblioteca: o Argon2 de referência já vem em `CrackLab/third_party/argon2`.

### Clonando o repositório

```bash
git clone https://github.com/Udinocraft/CrackLab.git
```

```bash
cd CrackLab
```

### Compilando com CMake

```bash
cmake -S CrackLab -B build
```

```bash
cmake --build build
```

### Compilando só com GCC

Na raiz do repositório:

```bash
gcc -std=c11 -O2 -pthread -ICrackLab/third_party/argon2/include -ICrackLab/third_party/argon2/src CrackLab/*.c CrackLab/third_party/argon2/src/{argon2,core,encoding,ref,thread}.c CrackLab/third_party/argon2/src/blake2/blake2b.c -lm -o cracklab
```

### Executando

```bash
./build/cracklab
```

(ou `./cracklab`, se compilou com GCC.) Depois abra **http://localhost:8080** no navegador.

| Opção | Efeito |
|---|---|
| `--porta N` | Usa outra porta, de 1 a 65535 (padrão: 8080) |
| `--web PASTA` | Indica onde está a pasta `web/`, se o programa não a encontrar sozinho |
| `--host ENDEREÇO` | Endereço de escuta (padrão: `127.0.0.1`, só este computador) |

O placar, as últimas partidas, o nome do jogador, o idioma, a dificuldade e os ajustes da engenharia social ficam guardados no navegador. Rodando no próprio computador, o servidor também grava um histórico em `cracklab_historico.txt`, na pasta onde o programa foi executado. Ao chegar a 1 MiB, esse arquivo vira `cracklab_historico.1.txt` e outro começa.

### Testando

Com o servidor compilado em `build/`:

```bash
python3 -m unittest discover -s CrackLab/tests
```

São 72 testes das regras, da API, do servidor HTTP e dos textos, sem nada para instalar além do Python 3. O que cada arquivo confere está no [relatório do código](Documentation/Portuguese-BR/Codigo.md#91-testes-automáticos).

### Publicando na internet (Vercel + Render)

O CrackLab está no ar em **https://cracklab-two.vercel.app**, com a interface na **Vercel** e o servidor em C no **Render**:

```text
Navegador ──► Vercel (pasta CrackLab/web, arquivos estáticos)
                 │  /api/*  (rewrite, mesmo domínio)
                 ▼
              Render (Docker: servidor em C, modo público)
```

O servidor em C guarda as partidas em andamento na memória, então ele precisa de um processo que fique ligado. Por isso ele vai para o Render, e não para as funções da Vercel, que desligam entre um pedido e outro.

Para publicar a sua própria cópia:

1. **Servidor no Render.** No painel do Render, escolha *New → Blueprint* e aponte para este repositório. O arquivo `render.yaml` cria o serviço `cracklab-api` a partir do `Dockerfile` da raiz (plano gratuito).
2. **Endereço do servidor.** Copie a URL que o Render der ao serviço (algo como `https://cracklab-api.onrender.com`) e coloque no `destination` do arquivo `CrackLab/web/vercel.json`.
3. **Interface na Vercel.** Importe o repositório na Vercel com **Root Directory** `CrackLab/web`, sem framework e sem comando de build. Cada push na `main` publica de novo.

No modo público (`--host 0.0.0.0`, usado pelo Dockerfile) o servidor lê a porta da variável `PORT`, aceita qualquer domínio no cabeçalho `Host` e não grava nada em disco: cada jogador tem o próprio placar no navegador, e a dificuldade escolhida vai junto com cada partida. No plano gratuito do Render o servidor dorme depois de uns 15 minutos sem uso; na primeira visita a página mostra "Ligando o servidor…" e espera até ele acordar, o que pode levar perto de um minuto.

Para testar o container no próprio computador:

```bash
docker build -t cracklab .
docker run -p 8080:8080 cracklab
```

## 🗂️ Arquitetura

```text
Navegador (HTML + CSS + JavaScript)
        │  fetch() com JSON
        ▼
Servidor HTTP em C  ──►  regras e simulações  ──►  Argon2id
```

O navegador só mostra as telas. Toda a lógica (senhas, hashes, sorteios, quem venceu) fica no back-end em C. Os segredos de cada partida, como a senha do bot, o impostor e as defesas escondidas, ficam no servidor e só são revelados quando a partida termina.

```text
CrackLab/
├── assets/                 Logos, capa do livro e capturas de tela (as dos relatórios em assets/docs/)
├── Documentation/          Relatórios técnicos em Markdown
│   ├── Portuguese-BR/      Auditoria.md, Claude-Code.md, Codigo.md, HTTP.md, Inspiracoes.md, Vercel.md
│   └── English-UK/         Audit.md, Claude-Code.md, Code.md, HTTP.md, Inspirations.md, Vercel.md
├── Dockerfile              Imagem do servidor para hospedagem
├── render.yaml             Blueprint do Render (servidor em C via Docker)
└── CrackLab/
    ├── CMakeLists.txt
    ├── Servidor.c          main(): opções de linha de comando e início do servidor
    ├── Http.c / .h         Servidor HTTP: sockets, threads, arquivos estáticos
    ├── Api.c / .h          Rotas /api/... e sessões das partidas
    ├── Json.c / .h         Leitura e escrita de JSON
    ├── Utf8.c / .h         Caracteres Unicode em UTF-8
    ├── Config.c / .h       Dificuldades e tempos
    ├── Placar.c / .h       Histórico local (cracklab_historico.txt)
    ├── Hash.c / .h         Argon2id (e SHA-256 para comparação)
    ├── Sha256.c / .h       Implementação própria do SHA-256
    ├── Aleatorio.c / .h    Números aleatórios do sistema
    ├── ForcaBruta.c / .h   Análise de senha e estimativa do ataque
    ├── SqlSim.c / .h       Simulação de SQL injection (técnicas x defesas)
    ├── DosSim.c / .h       Modelo de carga e capacidade do DoS
    ├── EngSocial.c / .h    Conversas, contatos, impostor, alvos, disfarces e suspeita
    ├── AdminSim.c / .h     Modo Administrador: orçamento, compras e os ataques bot x bot
    ├── tests/              Testes em Python e em C
    ├── third_party/argon2/ Implementação de referência do Argon2 (CC0 / Apache 2.0)
    └── web/
        ├── index.html
        ├── vercel.json     Rewrite /api/* para o Render e cabeçalhos de segurança
        ├── css/app.css
        ├── js/             app.js, api.js, ui.js, i18n.js, placar.js, social-config.js e modos/
        ├── i18n/           Um arquivo JSON por idioma
        ├── fonts/          Chakra Petch (licença OFL)
        └── img/
```

### Principais rotas da API

| Rota | Função |
|---|---|
| `GET /api/estado` | Dificuldades, alvos da engenharia social e parâmetros do Argon2id |
| `POST /api/fb/...` | Força bruta (vítima e invasor) |
| `POST /api/sqli/...` | SQL injection (vítima e invasor) |
| `POST /api/dos/...` | DoS (vítima e invasor) |
| `POST /api/se/...` | Engenharia social (vítima e invasor) |
| `GET /api/adm/catalogo` | Administrador: quanto cada linguagem combina com cada site e seus traços |
| `POST /api/adm/partida` | Administrador: joga a partida bot x bot inteira e devolve o roteiro para a animação |

O início de cada partida recebe a dificuldade escolhida no navegador. Quando a partida termina, a resposta traz o objeto `partida` (lado, ataque, dificuldade, resultado), que o navegador soma ao placar.

## 🔑 Argon2id

O CrackLab guarda as senhas com **Argon2id**, vencedor da Password Hashing Competition e recomendado pela OWASP para armazenar senhas.

- Cada senha recebe um **salt aleatório** de 16 bytes.
- Parâmetros do jogo: `m = 1024 KiB`, `t = 2`, `p = 1`. São mais leves que o mínimo de produção para a partida responder rápido.
- O jogo também mostra a referência de produção da OWASP: `m = 19456 KiB` (19 MiB), `t = 2`, `p = 1`.
- O resultado aparece no formato padrão: `$argon2id$v=19$m=1024,t=2,p=1$<salt>$<hash>`.

### Como o ataque é simulado

O jogo **não** testa combinações de verdade. Ele:

1. Mede quanto tempo este computador leva para calcular um Argon2id (e um SHA-256).
2. Calcula o espaço de busca da senha (tamanho do alfabeto elevado ao comprimento), descontando padrões fracos como sequências, repetições, linhas do teclado e senhas comuns (`P@ssw0rd`, `Senha123`). A conta é por caractere, então vale também para senhas em russo, japonês, árabe e outros alfabetos.
3. Supõe um atacante com muitas máquinas e estima quanto tempo ele levaria.
4. Compara o resultado com uma janela de ataque de 30 dias simulados.

A comparação **"E se fosse outro hash?"** mostra que a mesma senha cairia muito mais rápido se estivesse guardada com SHA-256 sem salt. É por isso que senhas usam hashes lentos e caros em memória.

## 🛡️ Segurança do próprio CrackLab

Mesmo sendo local, o servidor foi escrito com cuidado:

- Escuta só em `127.0.0.1` por padrão.
- Confere o cabeçalho `Host` (proteção contra DNS rebinding) quando roda só neste computador.
- Exige `Content-Type: application/json` nos POSTs, o que força o navegador a pedir permissão antes de outro site conseguir chamar a API.
- Serve só arquivos da pasta `web/` e recusa caminhos com `..`, `//` ou arquivos ocultos.
- Envia `Content-Security-Policy` e outros cabeçalhos de segurança.
- A interface monta o texto com `textContent`, sem injetar HTML.
- Limita o tamanho das requisições, as conexões simultâneas (64) e as partidas abertas (4.096). Uma partida em uso nunca é apagada para dar lugar a outra.
- Dá prazos totais para receber (10 s) e enviar (30 s): um cliente lento não prende a conexão.
- Não diz ao navegador, antes da hora, quem é o impostor, qual é a senha do bot nem quais são as defesas escondidas.
- Apaga da memória a senha digitada assim que ela é usada.
- Sorteia salts e ids só com o gerador seguro do sistema. Se ele falhar, recusa a partida.

Essas proteções foram revistas numa auditoria com 16 problemas reproduzidos, corrigidos e medidos de novo: veja o [relatório da auditoria](Documentation/Portuguese-BR/Auditoria.md).

## 🐉 Inspirações: THC-Hydra e *Técnicas para Hackers*

<p align="center">
  <img src="assets/hydra_logo.png" alt="Logo do THC-Hydra: uma hidra verde de três cabeças" height="200">
  &nbsp;&nbsp;&nbsp;&nbsp;
  <img src="assets/livro_tecnicas_para_hackers.png" alt="Capa do livro Técnicas para Hackers, Soluções para Segurança, de Wilson Oliveira" height="200">
</p>

O CrackLab nasceu de duas referências:

- **THC-Hydra**, ferramenta conhecida no universo de testes de invasão e auditoria de segurança. O Hydra é usado em avaliações autorizadas de autenticação em serviços de rede como SSH, FTP e HTTP. Dele veio a ideia central da força bruta: percorrer as combinações em ordem até achar a senha.
- ***Técnicas para Hackers – Soluções para Segurança***, livro de Wilson Oliveira. Dele vieram os conceitos de ataque e defesa e a diferença entre hacker e cracker, que deu nome ao projeto.

| THC-Hydra | CrackLab |
|---|---|
| Ferramenta de auditoria de autenticação | Jogo educacional |
| Interage com serviços de rede | Não acessa sistemas de ninguém |
| Usado em testes autorizados | Simula ataques com modelos e estimativas |
| Suporta vários protocolos | Ensina os conceitos por trás de quatro tipos de ataque |

O objetivo do CrackLab não é substituir ferramentas profissionais, mas oferecer um ambiente seguro para entender como ataques funcionam e como se defender.

A história completa, com imagens e fontes, está no [relatório de Inspirações](Documentation/Portuguese-BR/Inspiracoes.md).

## 🧩 Desafios e evolução do desenvolvimento

**Versão 2.1 (terminal)**

1. **Comunicação entre módulos:** a estrutura inicial usava programas separados e chamadas `system()`. Foi reorganizada em um único executável.
2. **Modularização:** separação em arquivos para configurações, idiomas, perfis, força bruta e placar.
3. **Internacionalização:** o sistema de idiomas chegou a 14 opções.
4. **Cores ANSI:** identidade visual no terminal.
5. **Hash:** troca do DJB2 por uma implementação própria do SHA-256.

<details>
<summary>Capturas da versão de terminal</summary>

<p align="center">
  <img src="assets/term_menu.png" alt="Código da versão de terminal: a função jogar_vitima" width="560">
  <img src="assets/term_ataque_quebrado.png" alt="Senha descoberta na versão de terminal" width="560">
  <img src="assets/term_vitoria.png" alt="Senha resistente na versão de terminal" width="560">
</p>

</details>

**Versão 3.0 (web)**

1. **Ligar C e navegador:** um servidor HTTP próprio em C, com uma thread por conexão e uma API JSON, sem dependências externas.
2. **Argon2id:** integração da implementação de referência e um modelo de ataque baseado na velocidade medida do hash.
3. **Quatro modos, dois lados:** cada modo tem regras e um bot próprios, com os segredos guardados no servidor.
4. **Engenharia social:** conversas com ramificações, dez contatos e dez alvos, impostor sorteado e um nível de suspeita que muda conforme o bot e o alvo.
5. **16 idiomas e RTL:** textos em JSON com variantes regionais, e um layout que se espelha em árabe.

## 🚀 Próximas atualizações

- [ ] Mais disfarces na engenharia social.
- [ ] Modo de dois jogadores (Vítima contra Invasor).
- [ ] Suporte nativo ao Windows (hoje, via WSL).
- [ ] Novos modos, como phishing por e-mail e reutilização de senhas.

Esses itens são possibilidades, não funcionalidades já disponíveis.

## ⚠️ Limitações

- O CrackLab é um projeto educacional. Ele não ataca contas, servidores ou serviços de ninguém.
- Força bruta, SQL injection e DoS usam modelos simplificados; os números servem para comparar, não para auditar sistemas reais.
- Os parâmetros do Argon2id no jogo são mais leves que os de produção, para a partida responder rápido.
- As conversas da engenharia social são roteiros fixos, não um modelo de linguagem.
- Na internet, o servidor depende do HTTPS da hospedagem e limita o uso por conexões e partidas abertas, não por pessoa. Os detalhes estão no [relatório de publicação](Documentation/Portuguese-BR/Vercel.md#11-limitações-e-custos).

**O objetivo do CrackLab é aprender, experimentar e compreender. Não comprometer sistemas.**

## 📚 Documentação técnica

Além deste README, a versão 3.0 tem seis relatórios técnicos, com tabelas, diagramas e capturas de tela, em dois idiomas:

| Relatório | Assunto | 🇧🇷 Português Brasileiro | 🇬🇧 Inglês Britânico |
|---|---|---|---|
| Código | Back-end em C, front-end, os quatro modos e suas regras, idiomas e testes | [`Codigo.md`](Documentation/Portuguese-BR/Codigo.md) | [`Code.md`](Documentation/English-UK/Code.md) |
| HTTP | O servidor HTTP em C, segurança e a referência completa da API | [`HTTP.md`](Documentation/Portuguese-BR/HTTP.md) | [`HTTP.md`](Documentation/English-UK/HTTP.md) |
| Vercel | Publicação: Vercel, Render, Docker e Google | [`Vercel.md`](Documentation/Portuguese-BR/Vercel.md) | [`Vercel.md`](Documentation/English-UK/Vercel.md) |
| Claude Code | A contribuição do agente de IA no projeto | [`Claude-Code.md`](Documentation/Portuguese-BR/Claude-Code.md) | [`Claude-Code.md`](Documentation/English-UK/Claude-Code.md) |
| Auditoria | 16 problemas do servidor: causa, correção, medidas antes e depois, testes e limites | [`Auditoria.md`](Documentation/Portuguese-BR/Auditoria.md) | [`Audit.md`](Documentation/English-UK/Audit.md) |
| Inspirações | O THC-Hydra e o livro *Técnicas para Hackers*: o que são, o que o CrackLab herdou de cada um e as fontes | [`Inspiracoes.md`](Documentation/Portuguese-BR/Inspiracoes.md) | [`Inspirations.md`](Documentation/English-UK/Inspirations.md) |

## 🤖 Inteligência Artificial

A Inteligência Artificial foi usada como ferramenta de apoio no desenvolvimento do CrackLab: na construção e revisão do código, na investigação de problemas, nas traduções e na documentação.

O processo também envolveu estudo, análise, correções, testes e aprimoramento manual do código. O uso de IA é documentado de forma transparente como parte do desenvolvimento.

## 👨‍💻 Créditos

Projeto desenvolvido para o repositório **Cybermota**, com foco no aprendizado de programação em C e conceitos de cibersegurança.

**Desenvolvimento:** Udinocraft / Cybermota

**Terceiros:** Argon2 (implementação de referência, CC0 / Apache 2.0) e fonte Chakra Petch (SIL Open Font License). O logo do THC-Hydra é do projeto do The Hacker's Choice, e a capa de *Técnicas para Hackers* é de Paulo Buchinho, © Centro Atlântico, Lda., 2003. As duas imagens aparecem só para identificar as obras.

---

# 🇬🇧 English (UK)

## 📑 Table of Contents

1. About the project
2. What's new in version 3.0
3. Objectives
4. Sides and game modes
5. Difficulty levels
6. Languages
7. Screenshots
8. Installation and running
9. Architecture
10. Argon2id
11. CrackLab's own security
12. Inspirations: THC-Hydra and *Técnicas para Hackers*
13. Development challenges and evolution
14. Future updates
15. Limitations
16. Technical documentation
17. Artificial Intelligence
18. Credits

---

## 🔐 About the project

**CrackLab** is an educational cybersecurity game. The back-end is written in C and runs a small local server; the visual interface is a web page you open in your browser.

In each match you pick a side:

- **Victim:** you defend your site, your data and your passwords against the bot.
- **Invader:** you attack the bot's site and find where its defence fails.
- **Administrator:** you set up the match-up and watch bot versus bot, with an optional bet on who wins.

Victim and Invader have the same four modes: **Brute force**, **SQL injection**, **DoS** and **Social engineering**.

**Every attack in CrackLab is simulated.** No mode sends network traffic, builds SQL queries or really tries to crack passwords. The modes use models and estimates to show *why* a defence works or fails. After all, finding out your password is weak in a lab is much better than finding out when someone is already inside your account.

## ✨ What's new in version 3.0

| Before (2.1) | Now (3.0) |
|---|---|
| Terminal interface | Web interface, connected to the C back-end through a local JSON API |
| SHA-256 to store the password | **Argon2id** with a random salt (SHA-256 stays only for comparison) |
| One mode (brute force) | Four modes: brute force, SQL injection, DoS and social engineering |
| Victim and Cracker | Victim and Invader, with all four modes on each side, and **Administrator**, who watches bot versus bot |
| 14 languages | 16 languages: **Arabic** (with a right-to-left layout) and **Latin American Spanish** were added |
| Numbered menu | Settings menu with difficulty, language and player name |

The terminal interface (`Menu.c`, `Perfil.c`, `Bruteforce.c`, `Idioma.c`, `Cores.h`) was replaced by the web interface. It is still available in the Git history.

## 🎯 Objectives

**Cybersecurity:**

- Understand why length and variety make a password strong.
- See the difference between a fast hash (SHA-256) and a slow, memory-hard hash (Argon2id).
- Learn SQL injection techniques and the defences OWASP recommends.
- Understand how denial-of-service attacks take a site down and which defences help.
- Recognise the signs of a scam in messages: a new number, urgency, authority, a request for a code.

**Programming:**

- Write an HTTP server in C with POSIX sockets and threads.
- Separate game rules (C) from presentation (HTML, CSS and JavaScript).
- Integrate a reference cryptography library (Argon2).
- Build a translation system with 16 languages, including a right-to-left one.

## 🎮 Sides and game modes

| Mode | 🛡️ Victim | 🎯 Invader |
|---|---|---|
| 🔓 **Brute force** | Create a password before time runs out. It is stored with Argon2id and the game estimates how long an attacker would need to find it. | The bot creates a password. Build the attack plan (character classes and lengths): too narrow may miss the password; too wide takes longer than the attack window. |
| 💉 **SQL injection** | Before each round, buy defences for the database (parameterised queries, least privilege, WAF...). Your data must survive every round. | The bot protected its site with hidden defences. Each attempt tests one technique; reconnaissance reveals a defence but uses up an attempt. |
| 🌊 **DoS** | There are 5 traffic waves. Choose defences within the budget (CDN, cache, rate limiting...) and keep average availability at 75% or more. | Spread points across three vectors in each wave. The bot reacts to what you did in the previous wave. |
| 💬 **Social engineering** | You have your site's dashboard and a phone in the corner of the screen. From 3 to 10 contacts send messages (family, a friend, support, your business partner, a customer, your accountant, the bank, a delivery company); one of them is an impostor after your site's details. Reply by choosing options, call the number you already had saved to check, and report the impostor. | The roles swap: choose a disguise (cousin, support agent, coworker) and try to get the target's verification code without raising suspicion. On Easy and Ok you choose the target; on Hard and Ultra Hard it is drawn at random. At the end, the game shows the warning signs you left. |

After each match you can play again, switch sides or pick another attack. The scoreboard at the top works as a tug of war between Victim and Invader, and the **Scoreboard** screen shows wins, losses, streaks and recent matches.

### 🟣 Administrator side

On the purple side you don't play: you set up the match-up and watch the two bots.

1. **The victim's site:** Bank, Online store, Social network, Hospital, News blog or Online game.
2. **Language:** Python, C, C++, Rust, Java, Go, JavaScript, PHP or TypeScript. Each one is shown as *ideal*, *good* or *a poor fit* for the chosen site. The better the choice, the bigger the defence budget. The language also changes what some defences cost: parameterised queries and slow password hashing come free where the language already has them, and performance changes how much traffic the server can take during DoS.
3. **Up to 2 attacks:** brute force, SQL injection, DoS and social engineering. The invader wins if at least one gets through.
4. **Bet (optional):** victim or invader.

During the match you see the victim writing the login code, the defences bought, the invader's terminal preparing each attack, the server monitor during DoS and, for social engineering, both sides' phones. At the end, the game says who won, whether your bet was right and what the language and the site changed.

On the scoreboard, Administrator matches get a purple tag. A right bet counts as a win and a wrong one as a loss; with no bet, the match only goes into the history. The Victim × Invader tug of war ignores these matches.

## ⚙️ Difficulty levels

| Difficulty | Time per decision | Social engineering: bots | Contacts | Invader's target |
|---|---:|---|---:|---|
| 🟢 Easy | 60 seconds | Beginner | 5 | You choose |
| 🟡 Ok | 30 seconds | Intermediate | 6 | You choose |
| 🔴 Hard | 10 seconds | Clever | 8 | Drawn at random |
| 🟣 Ultra Hard | 3 seconds | Expert | 10 | Drawn at random |

- In brute force, SQL injection and DoS, the difficulty sets the time for each decision.
- On Hard and Ultra Hard, the password strength meter disappears and there are fewer hints.
- **Social engineering has no timer.** There, the difficulty changes the number of contacts, your chances and the bots' level: the higher it is, the more convincing the impostor (Victim side) and the more suspicious the target (Invader side).
- **The Administrator side ignores the difficulty.** Both bots play at an intermediate level, with a bit of luck in every match.

### 💬 Setting up social engineering

In Settings, the **Set up social engineering** button adjusts this mode without changing the difficulty:

| Setting | Options |
|---|---|
| **Contacts** | From 3 to 10, or automatic (follows the difficulty). As the Victim, these are who messages you; as the Invader, the possible targets. |
| **Bot intelligence** | Beginner, Intermediate, Clever, Expert or automatic (follows the difficulty). |
| **Bot dialogue** | Short (straight to the point), Normal or Long (small talk before asking for anything). |

On **Hard** and **Ultra Hard**, the Invader does not choose who to attack: the target comes out of a draw, and right below it the game shows who is hardest to fool.

## 🌍 Languages

| Code | Language |
|---|---|
| 🇧🇷 pt-BR | Brazilian Portuguese |
| 🇵🇹 pt-PT | European Portuguese |
| 🇺🇸 en-US | American English |
| 🇬🇧 en-GB | British English |
| 🇪🇸 es | Spanish (Spain) |
| 🇦🇷🇨🇴🇨🇱🇪🇨🇺🇾🇳🇮🇬🇹🇨🇺🇲🇽🇭🇳🇻🇪 es-419 | Latin American Spanish **(new)** |
| 🇸🇦 ar | Arabic **(new, RTL layout)** |
| 🇨🇳 zh | Chinese |
| 🇫🇷 fr | French |
| 🇮🇹 it | Italian |
| 🇩🇪 de | German |
| 🇯🇵 ja | Japanese |
| 🇰🇷 ko | Korean |
| 🇷🇺 ru | Russian |
| 🇳🇱 nl | Dutch |
| 🇸🇪 sv | Swedish |

The texts live in `CrackLab/web/i18n/*.json`. Regional variants (pt-PT, en-GB, es) only store what differs from their base language. In Arabic the whole page is mirrored (`dir="rtl"`).

## 📸 Screenshots

The screenshots in the Portuguese section above show the home screen, brute force (Victim), SQL injection (Victim), social engineering (Victim, Invader and its settings), DoS (Victim) and the Administrator side. The interface follows the language chosen in Settings.

## 💻 Installation and running

### Requirements

- A C11 compiler (GCC or Clang).
- CMake 3.10 or newer (optional, but recommended).
- Linux, macOS or another POSIX system. On Windows, use WSL.
- A modern browser.

No library needs to be installed: the Argon2 reference implementation is bundled in `CrackLab/third_party/argon2`.

### Clone the repository

```bash
git clone https://github.com/Udinocraft/CrackLab.git
```

```bash
cd CrackLab
```

### Build with CMake

```bash
cmake -S CrackLab -B build
```

```bash
cmake --build build
```

### Build with GCC only

From the repository root:

```bash
gcc -std=c11 -O2 -pthread -ICrackLab/third_party/argon2/include -ICrackLab/third_party/argon2/src CrackLab/*.c CrackLab/third_party/argon2/src/{argon2,core,encoding,ref,thread}.c CrackLab/third_party/argon2/src/blake2/blake2b.c -lm -o cracklab
```

### Run

```bash
./build/cracklab
```

(or `./cracklab` if you built with GCC.) Then open **http://localhost:8080** in your browser.

| Option | Effect |
|---|---|
| `--porta N` | Uses another port, from 1 to 65535 (default: 8080) |
| `--web FOLDER` | Points to the `web/` folder if the program cannot find it by itself |
| `--host ADDRESS` | Listening address (default: `127.0.0.1`, this computer only) |

The scoreboard, recent matches, player name, language, difficulty and social engineering settings are kept in the browser. When it runs on your own computer, the server also writes a history file, `cracklab_historico.txt`, in the folder the program runs from. When it reaches 1 MiB, it becomes `cracklab_historico.1.txt` and a new one starts.

### Testing

With the server built in `build/`:

```bash
python3 -m unittest discover -s CrackLab/tests
```

There are 72 tests covering the rules, the API, the HTTP server and the texts, with nothing to install besides Python 3. The [code report](Documentation/English-UK/Code.md#91-automated-tests) says what each file checks.

### Publishing online (Vercel + Render)

CrackLab is live at **https://cracklab-two.vercel.app**, with the interface on **Vercel** and the C server on **Render**:

```text
Browser ──► Vercel (CrackLab/web folder, static files)
               │  /api/*  (rewrite, same domain)
               ▼
            Render (Docker: C server, public mode)
```

The C server keeps matches in progress in memory, so it needs a process that stays running. That is why it goes to Render rather than to Vercel Functions, which shut down between requests.

To publish your own copy:

1. **Server on Render.** In the Render dashboard, choose *New → Blueprint* and point it at this repository. The `render.yaml` file creates the `cracklab-api` service from the root `Dockerfile` (free plan).
2. **Server address.** Copy the URL Render gives the service (something like `https://cracklab-api.onrender.com`) into the `destination` of `CrackLab/web/vercel.json`.
3. **Interface on Vercel.** Import the repository into Vercel with **Root Directory** `CrackLab/web`, no framework and no build command. Every push to `main` publishes again.

In public mode (`--host 0.0.0.0`, used by the Dockerfile) the server reads its port from the `PORT` variable, accepts any domain in the `Host` header and writes nothing to disk: each player has their own scoreboard in the browser, and the chosen difficulty travels with each match. On Render's free plan the server sleeps after about 15 minutes without use; on the first visit the page shows "Waking up the server…" and waits for it, which can take close to a minute.

To try the container on your own computer:

```bash
docker build -t cracklab .
docker run -p 8080:8080 cracklab
```

## 🗂️ Architecture

```text
Browser (HTML + CSS + JavaScript)
        │  fetch() with JSON
        ▼
HTTP server in C  ──►  rules and simulations  ──►  Argon2id
```

The browser only draws the screens. All the logic (passwords, hashes, random draws, who won) lives in the C back-end. Each match's secrets, such as the bot's password, the impostor and the hidden defences, stay on the server and are only revealed when the match ends.

The file layout and the API routes are listed in the Portuguese section above; file and folder names are the same. The Administrator side lives in `AdminSim.c` and uses two routes: `GET /api/adm/catalogo` (how well each language fits each site) and `POST /api/adm/partida` (plays the whole bot-versus-bot match and returns the script the browser animates).

## 🔑 Argon2id

CrackLab stores passwords with **Argon2id**, winner of the Password Hashing Competition and recommended by OWASP for password storage.

- Each password gets a 16-byte **random salt**.
- Game parameters: `m = 1024 KiB`, `t = 2`, `p = 1`. They are lighter than the production minimum so a match responds quickly.
- The game also shows OWASP's production baseline: `m = 19456 KiB` (19 MiB), `t = 2`, `p = 1`.
- The result uses the standard format: `$argon2id$v=19$m=1024,t=2,p=1$<salt>$<hash>`.

### How the attack is simulated

The game does **not** test real combinations. It:

1. Measures how long this computer takes to compute one Argon2id hash (and one SHA-256).
2. Works out the password's search space (alphabet size to the power of the length), discounting weak patterns such as sequences, repeats, keyboard rows and common passwords (`P@ssw0rd`, `Senha123`). It counts characters, so it also works for passwords in Russian, Japanese, Arabic and other alphabets.
3. Assumes an attacker with many machines and estimates how long they would need.
4. Compares the result with a simulated 30-day attack window.

The **"What if it were another hash?"** comparison shows that the same password would fall far faster if it were stored with unsalted SHA-256. That is why passwords use slow, memory-hard hashes.

## 🛡️ CrackLab's own security

Even though it runs locally, the server was written with care:

- Listens on `127.0.0.1` only by default.
- Checks the `Host` header (protection against DNS rebinding) when running on this computer only.
- Requires `Content-Type: application/json` on POSTs, which makes the browser ask for permission before another site can call the API.
- Serves only files from the `web/` folder and refuses paths with `..`, `//` or hidden files.
- Sends `Content-Security-Policy` and other security headers.
- The interface builds text with `textContent`, never by injecting HTML.
- Limits request size, simultaneous connections (64) and open matches (4,096). A match in use is never wiped to make room for another.
- Sets total deadlines for receiving (10 s) and sending (30 s): a slow client cannot hold a connection.
- Does not tell the browser, ahead of time, who the impostor is, what the bot's password is or which defences are hidden.
- Wipes the typed password from memory as soon as it has been used.
- Draws salts and ids only from the system's secure generator. If it fails, the match is refused.

These protections were reviewed in an audit with 16 problems reproduced, fixed and measured again: see the [audit report](Documentation/English-UK/Audit.md).

## 🐉 Inspirations: THC-Hydra and *Técnicas para Hackers*

<p align="center">
  <img src="assets/hydra_logo.png" alt="THC-Hydra logo: a green three-headed hydra" height="200">
  &nbsp;&nbsp;&nbsp;&nbsp;
  <img src="assets/livro_tecnicas_para_hackers.png" alt="Cover of the book Técnicas para Hackers, Soluções para Segurança, by Wilson Oliveira" height="200">
</p>

CrackLab grew out of two references:

- **THC-Hydra**, a well-known tool in penetration testing and security auditing. Hydra is used in authorised authentication assessments against network services such as SSH, FTP and HTTP. It gave CrackLab the central idea of brute force: walking through the combinations in order until the password turns up.
- ***Técnicas para Hackers – Soluções para Segurança*** ("Techniques for Hackers – Security Solutions"), a book by Wilson Oliveira. It gave CrackLab the concepts of attack and defence, and the difference between hacker and cracker that gave the project its name.

| THC-Hydra | CrackLab |
|---|---|
| Authentication auditing tool | Educational game |
| Interacts with network services | Does not access anyone's systems |
| Used in authorised testing | Simulates attacks with models and estimates |
| Supports many protocols | Teaches the concepts behind four kinds of attack |

CrackLab is not meant to replace professional tools, but to offer a safe environment to understand how attacks work and how to defend against them.

The full story, with images and sources, is in the [Inspirations report](Documentation/English-UK/Inspirations.md).

## 🧩 Development challenges and evolution

**Version 2.1 (terminal)**

1. **Communication between modules:** the first structure used separate programs and `system()` calls. It was reorganised into a single executable.
2. **Modularisation:** separate files for settings, languages, profiles, brute force and scoreboard.
3. **Internationalisation:** the language system grew to 14 options.
4. **ANSI colours:** a visual identity in the terminal.
5. **Hashing:** DJB2 was replaced by a hand-written SHA-256 implementation.

Screenshots of the terminal version are in the Portuguese section above.

**Version 3.0 (web)**

1. **Connecting C and the browser:** a hand-written HTTP server in C, with one thread per connection and a JSON API, without external dependencies.
2. **Argon2id:** integration of the reference implementation and an attack model based on the measured hash speed.
3. **Four modes, two sides:** each mode has its own rules and bot, with the secrets kept on the server.
4. **Social engineering:** branching conversations, ten contacts and ten targets, a randomly chosen impostor and a suspicion level that depends on the bot and the target.
5. **16 languages and RTL:** texts in JSON with regional variants, and a layout that mirrors in Arabic.

## 🚀 Future updates

- [ ] More disguises in social engineering.
- [ ] Two-player mode (Victim against Invader).
- [ ] Native Windows support (today, through WSL).
- [ ] New modes, such as email phishing and password reuse.

These items are possibilities, not features available today.

## ⚠️ Limitations

- CrackLab is an educational project. It does not attack anyone's accounts, servers or services.
- Brute force, SQL injection and DoS use simplified models; the numbers are for comparison, not for auditing real systems.
- The game's Argon2id parameters are lighter than production ones so a match responds quickly.
- The social engineering conversations are fixed scripts, not a language model.
- On the internet, the server depends on the hosting's HTTPS and limits use by connections and open matches, not per person. The details are in the [deployment report](Documentation/English-UK/Vercel.md#11-limitations-and-costs).

**CrackLab's goal is to learn, experiment and understand. Not to compromise systems.**

## 📚 Technical documentation

Besides this README, version 3.0 has six technical reports, with tables, diagrams and screenshots, in two languages:

| Report | Subject | 🇬🇧 British English | 🇧🇷 Brazilian Portuguese |
|---|---|---|---|
| Code | C back end, front end, the four modes and their rules, languages and testing | [`Code.md`](Documentation/English-UK/Code.md) | [`Codigo.md`](Documentation/Portuguese-BR/Codigo.md) |
| HTTP | The C HTTP server, security and the full API reference | [`HTTP.md`](Documentation/English-UK/HTTP.md) | [`HTTP.md`](Documentation/Portuguese-BR/HTTP.md) |
| Vercel | Deployment: Vercel, Render, Docker and Google | [`Vercel.md`](Documentation/English-UK/Vercel.md) | [`Vercel.md`](Documentation/Portuguese-BR/Vercel.md) |
| Claude Code | The AI agent's contribution to the project | [`Claude-Code.md`](Documentation/English-UK/Claude-Code.md) | [`Claude-Code.md`](Documentation/Portuguese-BR/Claude-Code.md) |
| Audit | 16 server problems: cause, fix, measurements before and after, tests and limits | [`Audit.md`](Documentation/English-UK/Audit.md) | [`Auditoria.md`](Documentation/Portuguese-BR/Auditoria.md) |
| Inspirations | THC-Hydra and the book *Técnicas para Hackers*: what they are, what CrackLab inherited from each, and the sources | [`Inspirations.md`](Documentation/English-UK/Inspirations.md) | [`Inspiracoes.md`](Documentation/Portuguese-BR/Inspiracoes.md) |

## 🤖 Artificial Intelligence

Artificial Intelligence was used as a support tool while developing CrackLab: building and reviewing code, investigating problems, translations and documentation.

The process also involved study, analysis, fixes, testing and manual improvement of the code. The use of AI is documented transparently as part of development.

## 👨‍💻 Credits

Project developed for the **Cybermota** repository, focused on learning C programming and cybersecurity concepts.

**Development:** Udinocraft / Cybermota

**Third parties:** Argon2 (reference implementation, CC0 / Apache 2.0) and the Chakra Petch font (SIL Open Font License). The THC-Hydra logo belongs to The Hacker's Choice project, and the cover of *Técnicas para Hackers* is by Paulo Buchinho, © Centro Atlântico, Lda., 2003. Both images appear only to identify the works.
