# Correção da engenharia social e modo Administrador: plano

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** respostas da engenharia social coerentes com a opção escolhida e um modo Administrador (roxo) de assistir bot × bot com aposta.

**Architecture:** regras no servidor em C. A engenharia social passa a montar a chave da resposta a partir da chave da opção enviada. O modo Administrador ganha um módulo `AdminSim` que reaproveita as regras de SQL injection, DoS, força bruta e engenharia social e devolve, numa única chamada, o roteiro inteiro da partida; o navegador só anima.

**Tech Stack:** C11 + CMake (servidor), JavaScript ES modules sem dependências (interface), JSON de idiomas, testes em Python 3 (stdlib, `unittest`) contra a API.

**Spec:** `docs/superpowers/specs/2026-12-19-modo-administrador-design.md`

## Global Constraints

- Nenhum ataque real nem payload utilizável; só etapas conceituais (como o resto do jogo).
- Sem dependências novas (C, JS ou Python fora da stdlib).
- CSP: estilos só via `el.style` (CSSOM) ou CSS; nada de `style="..."` em atributo.
- Todo texto visível vem de `web/i18n/*.json`; chaves novas nos 13 idiomas completos (sem `_base`); `pt-PT`, `es` e `en-GB` só sobrescrevem o que muda.
- Modo Administrador ignora a dificuldade das Configurações.
- Vencedor: invasor se pelo menos um ataque passar.
- Placar: modo 2 (Administrador), etiqueta roxa; aposta certa = vitória, errada = derrota, sem aposta não entra em vitórias/derrotas/sequências; o cabo de guerra Vítima × Invasor ignora o modo 2.

## Review Focus

1. Escolha de 0, 3+ ou ataques repetidos, site/linguagem fora da faixa: a API responde 400 e a interface não deixa começar.
2. Sair da tela no meio da animação: nenhum timer continua escrevendo em tela que já não existe (`ctx.definirLimpeza`).
3. `prefers-reduced-motion`: a partida inteira aparece sem animação e sem esperas.
4. Árabe (RTL) e telas estreitas: editor de código e terminal continuam LTR e legíveis; celulares empilham.
5. Placar antigo no `localStorage` (sem `aposta`/`ataques`): continua abrindo sem erro.

---

### Task 1: Respostas da engenharia social por opção

**Files:**
- Modify: `CrackLab/Api.c` (`escrever_contato`, `rota_se_vitima_acao`, `rota_se_invasor_responder`)
- Modify: `CrackLab/web/js/modos/social.js` (opções somem enquanto o contato "digita")
- Modify: `CrackLab/web/i18n/pt-BR.json`, `CrackLab/web/i18n/en-US.json`
- Create: `CrackLab/tests/servidor.py`, `CrackLab/tests/test_engsocial.py`

**Interfaces:**
- Produces (chaves de texto):
  - base da conversa da vítima: `se.v.imp.<c>.<passo>`, `se.v.gen.<c>.<passo>` ou, na pista falsa, `se.v.gen.<c>.0.u`
  - mensagem: base + `.o`/`.s` (impostor) ou a própria base (verdadeiro); opções: base + `.op<slot>`
  - resposta da vítima: chave da opção + `.r` (verdadeiro) ou + `.desvia|.responde|.pressiona|.obrigado` (impostor); `SE_R_NENHUMA` continua sem resposta
  - resposta da Marina: `se.i.<p>.<passo>.op<slot>.calma|desconfia`; no último passo continua `se.i.fim.<motivo>`
  - chaves removidas: `se.v.imp.<c>.r.*`, `se.v.gen.<c>.<passo>.r`, `se.v.gen.<c>.r.pergunta`, `se.i.<p>.<passo>.calma|desconfia`
- Produces (testes): `tests/servidor.py` com `class Servidor` (context manager; sobe o binário `CRACKLAB_BIN` ou `CrackLab/build/cracklab` numa porta livre, cwd temporário) e `post(caminho, corpo) -> dict`, `idiomas_completos() -> dict[str, dict]`

- [ ] **Step 1: testes que falham** em `test_engsocial.py`:
  - `test_invasor_resposta_e_da_opcao`: todo `resposta` fora do fim == `enviada + ".calma"` ou `+ ".desconfia"`, para todas as personas, níveis 0..3 e caminhos (todas as sequências de slots).
  - `test_vitima_resposta_e_da_opcao`: toda `resposta` começa com `enviada + "."`; todas as opções de uma mensagem começam com a base da mensagem (pista falsa incluída: com `.u.`).
  - `test_chaves_existem_em_todos_os_idiomas`: toda chave vista (mensagem, opções, enviada, resposta) existe em cada idioma completo.
  - `test_sem_chaves_orfas`: toda chave de qualquer arquivo de idioma existe em `pt-BR.json`.
- [ ] **Step 2:** `cmake --build CrackLab/build && python3 -m unittest discover -s CrackLab/tests -p 'test_engsocial.py'` → FAIL nos dois primeiros.
- [ ] **Step 3:** implementar as chaves no `Api.c` (um helper `base_conversa(v, c, passo, buf, tam)`), esconder opções em `social.js` enquanto `ocupado`, escrever os textos pt-BR e en-US (cada resposta conversa com a opção; impostor sutil responde com dados "das redes sociais").
- [ ] **Step 4:** mesmo comando → testes 1, 2 e 4 passam; o 3 ainda falha nos outros idiomas (Task 2).
- [ ] **Step 5:** commit.

### Task 2: Traduções das respostas da engenharia social

**Files:** `CrackLab/web/i18n/{ar,de,es-419,fr,it,ja,ko,nl,ru,sv,zh}.json` (completos) e `{pt-PT,es,en-GB}.json` (sobrescritas: remover chaves antigas, adicionar versões locais onde o arquivo já localizava aquele texto).

- [ ] **Step 1:** script de migração no scratchpad: remove as chaves antigas e insere as novas no lugar delas (mesma ordem do pt-BR).
- [ ] **Step 2:** `python3 -m unittest discover -s CrackLab/tests -p 'test_engsocial.py'` → PASS completo.
- [ ] **Step 3:** commit.

### Task 3: Simulação do modo Administrador no servidor

**Files:**
- Create: `CrackLab/AdminSim.h`, `CrackLab/AdminSim.c`
- Modify: `CrackLab/DosSim.h/.c` (capacidade com multiplicador), `CrackLab/Placar.h` (`MODO_ADMIN`), `CrackLab/Api.c` (rota), `CrackLab/CMakeLists.txt`
- Create: `CrackLab/tests/test_admin.py`

**Interfaces:**
- `typedef enum { AD_S_BANCO, AD_S_LOJA, AD_S_SOCIAL, AD_S_HOSPITAL, AD_S_BLOG, AD_S_JOGO, AD_S_TOTAL } AdSite;`
- `typedef enum { AD_L_PYTHON, AD_L_C, AD_L_CPP, AD_L_RUST, AD_L_JAVA, AD_L_GO, AD_L_JS, AD_L_PHP, AD_L_TS, AD_L_TOTAL } AdLinguagem;`
- `int ad_adequacao(int site, int ling)` → 0 pouco indicada, 1 boa, 2 ideal. Tabela (Py, C, C++, Rust, Java, Go, JS, PHP, TS): Banco 1,0,1,2,2,2,0,0,1; Loja 1,0,0,1,1,1,2,2,2; Rede social 2,0,0,1,1,2,1,1,2; Hospital 1,0,0,2,2,1,0,0,1; Blog 1,0,0,0,0,1,2,2,2; Jogo 0,1,2,2,1,1,1,0,1.
- Traços 0..2 por linguagem (mesma ordem): desempenho 0,2,2,2,1,2,1,0,1; banco seguro 2,0,0,2,2,1,1,1,2; senhas 2,1,1,2,2,2,1,2,1.
- Defesas da vítima: as 8 do SQL injection, as 6 do DoS, força bruta {hash lento, política de senha, 2FA} (custos 2, 2, 3) e engenharia social {treinamento, confirmar por outro canal} (2, 2). Banco seguro 2 → consultas parametrizadas grátis, 1 → custo 3. Senhas 2 → hash lento grátis, 1 → custo 1. Orçamento = 8 + 3·adequação + sorteio 0..2, gasto numa lista de prioridade por site com um pouco de sorte; a vítima não sabe quais ataques vêm.
- `int ad_jogar(const AdConfig *cfg, AdPartida *saida)` → 0 se a configuração for inválida. `AdConfig { int site, ling, ataques[2], qtdAtaques, aposta; }` (aposta -1, 0 vítima, 1 invasor). `AdPartida` traz defesas compradas, resultado de cada ataque com os passos para o terminal, `invasorVenceu`, `acertou` (-1 sem aposta).
- Ataques: SQL injection = bot com 1 reconhecimento + 4 tentativas que aprende quem bloqueou; DoS = 3 ondas no modelo do `DosSim` com capacidade × 0,75/1,0/1,3 pelo desempenho, meta 75%; força bruta = senha do bot (com política: nível Hard/Ultra; sem: Easy/Ok), `fb_simular` no nível Ok, SHA-256 se não houver hash lento, 2FA barra a entrada; engenharia social = disfarce sorteado, opções do invasor com chances 60/30/10, Marina no nível dado por treinamento (+2) e outro canal (+1).
- Rota `POST /api/adm/partida` corpo `{usuario, site, linguagem, ataques:[..], aposta}` → roteiro JSON + `partida {modo:2, ataque, ataques, aposta, venceu, ataqueVenceu, dificuldade:-1}`.

- [ ] **Step 1: testes que falham** em `test_admin.py`: `test_rejeita_configuracao_invalida` (400 para site 6, linguagem 9, 0 ou 3 ataques, ataque repetido); `test_vencedor_e_aposta` (invasor vence ⇔ algum ataque com `sucesso`; `acertou` coerente; `null` sem aposta); `test_conversa_social_coerente` (respostas = chave enviada + humor); `test_chaves_existem` (toda chave do roteiro existe nos idiomas completos); `test_linguagem_ideal_ajuda` (Banco + SQL injection, 300 partidas: vitória da vítima com Rust ≥ JavaScript + 0,10).
- [ ] **Step 2:** rodar → FAIL (rota 404).
- [ ] **Step 3:** implementar `AdminSim` + rota; ajustar números até `test_linguagem_ideal_ajuda` passar com folga.
- [ ] **Step 4:** rodar → PASS (exceto chaves de idioma, Task 5).
- [ ] **Step 5:** commit.

### Task 4: Interface do modo Administrador

**Files:**
- Create: `CrackLab/web/js/modos/admin.js`, `CrackLab/web/js/modos/admin-codigo.js` (trechos de código por linguagem: base, consulta parametrizada / concatenada, hash lento / SHA-256, 2FA, limite de requisições)
- Modify: `CrackLab/web/js/app.js` (terceiro lado), `CrackLab/web/js/placar.js` (modo 2), `CrackLab/web/js/ui.js` (ícone), `CrackLab/web/css/app.css` (roxo), `CrackLab/web/index.html` (texto de apresentação), `pt-BR.json`, `en-US.json`

- [ ] **Step 1:** configuração (site, linguagem com etiqueta de adequação, 1–2 ataques, aposta opcional) → `POST /api/adm/partida`.
- [ ] **Step 2:** acompanhamento: editor da vítima (digitação), lista de defesas de infraestrutura, terminal do invasor, celulares (só com engenharia social), ataques em sequência, botão "Pular animação"; resultado com vencedor, motivo por ataque, lição da linguagem e aposta.
- [ ] **Step 3:** placar: etiqueta roxa, ataques juntos, dificuldade "—", "Sem aposta".
- [ ] **Step 4:** verificação com Playwright (script no scratchpad): joga uma partida com e sem engenharia social, com movimento reduzido, em pt-BR e ar; sem erros no console; capturas de tela.
- [ ] **Step 5:** commit.

### Task 5: Traduções do modo Administrador

- [ ] **Step 1:** chaves `adm.*`, `lado.admin*` e do placar nos 11 idiomas completos restantes; sobrescritas em pt-PT/es/en-GB onde o vocabulário muda (telemóvel, móvil...).
- [ ] **Step 2:** `python3 -m unittest discover -s CrackLab/tests` → PASS completo.
- [ ] **Step 3:** commit.

### Task 6: Documentação e verificação final

- [ ] **Step 1:** README (pt-BR e en-GB): lado Administrador e rota nova; `Documentation/*/Codigo.md|Code.md`: `AdminSim`.
- [ ] **Step 2:** build limpo sem warnings, todos os testes, Playwright de novo.
- [ ] **Step 3:** commit e push para `claude/gallant-turing-k1affz`.
