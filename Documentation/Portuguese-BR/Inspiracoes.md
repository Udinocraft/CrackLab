# 💡 CrackLab 3.0 — Relatório de Inspirações

> De onde veio o CrackLab: a ferramenta THC-Hydra, que deu o método do ataque, e o livro *Técnicas para Hackers*, de Wilson Oliveira, que deu o vocabulário e o nome do jogo.
>
> **Versão:** 3.0 · **Idioma:** Português (Brasil) · **Outros relatórios:** [Código](Codigo.md) · [HTTP](HTTP.md) · [Vercel](Vercel.md) · [Claude Code](Claude-Code.md) · [Auditoria](Auditoria.md)

---

## 📑 Índice

1. [Resumo](#1-resumo)
2. [A ferramenta: THC-Hydra](#2-a-ferramenta-thc-hydra)
3. [O que o CrackLab herdou do Hydra](#3-o-que-o-cracklab-herdou-do-hydra)
4. [Como se defender desse ataque](#4-como-se-defender-desse-ataque)
5. [O livro: Técnicas para Hackers](#5-o-livro-técnicas-para-hackers)
6. [Do livro para o jogo](#6-do-livro-para-o-jogo)
7. [A brincadeira de esconde-esconde](#7-a-brincadeira-de-esconde-esconde)
8. [Das inspirações à versão 3.0](#8-das-inspirações-à-versão-30)
9. [Uso responsável](#9-uso-responsável)
10. [Glossário](#10-glossário)
11. [Fontes](#11-fontes)
12. [Créditos das imagens](#12-créditos-das-imagens)

---

## 1. Resumo

O CrackLab nasceu de duas referências que se completam. O **THC-Hydra**, uma ferramenta de teste de senhas, mostrou **como** um ataque de força bruta percorre as combinações até achar a senha. O livro **Técnicas para Hackers – Soluções para Segurança**, de Wilson Oliveira, explicou **quem** ataca, **por que** ataca e **como** se proteger. É dele que vem a diferença entre hacker e cracker, que deu nome ao projeto.

<p align="center"><img src="../../assets/docs/pt-BR/inspiracoes.webp" alt="De onde veio o CrackLab: à esquerda a hidra do THC-Hydra, no centro a tela inicial do jogo e à direita a capa vermelha do livro Técnicas para Hackers" width="800"></p>
<p align="center"><em>Figura 1 — As duas inspirações e o jogo: o método veio do Hydra, o vocabulário veio do livro.</em></p>

| | THC-Hydra | Técnicas para Hackers |
|---|---|---|
| O que é | Programa de linha de comando que testa logins de serviços de rede | Livro de segurança informática em português |
| Quem fez | The Hacker's Choice (THC) | Wilson Oliveira, editora Centro Atlântico |
| Quando | 2000, ainda em desenvolvimento | Janeiro de 2003 (versão 2) |
| O que deixou no CrackLab | A ideia de percorrer as combinações em ordem até achar a senha | Os conceitos: hacker e cracker, tipos de ataque e defesas |
| Onde aparece hoje | Modo Força bruta | No nome do jogo e nos temas dos modos |

Uma terceira referência, o esconde-esconde, deu o formato das partidas ([seção 7](#7-a-brincadeira-de-esconde-esconde)).

As palavras do autor do CrackLab citadas aqui vêm dos relatórios das versões 2.0 e 2.1, que continuam no histórico do Git. Os dados da ferramenta e do livro foram conferidos em 30/12/2026 nas fontes da [seção 11](#11-fontes).

---

## 2. A ferramenta: THC-Hydra

<p align="center"><img src="../../assets/hydra_logo.png" alt="Logo do THC-Hydra: uma hidra verde de três cabeças" width="220"></p>
<p align="center"><em>Figura 2 — Logo do THC-Hydra.</em></p>

### 2.1 O que é

O **THC-Hydra**, ou só Hydra, testa **logins de serviços de rede**. Ele recebe um endereço, nomes de usuário e senhas candidatas, tenta entrar e informa quais combinações o serviço aceitou. Equipes de segurança usam o Hydra, com autorização do dono do sistema, para achar contas com senha fraca antes de um invasor.

O manual do programa diz para que ele serve: dar a pesquisadores e consultores de segurança a possibilidade de mostrar como seria fácil obter acesso não autorizado a um sistema à distância.

| Item | Detalhe |
|---|---|
| Criação | 2000, pelo The Hacker's Choice |
| Autores | van Hauser (THC) e David Maciejak |
| Linguagem | C, a mesma do servidor do CrackLab |
| Licença | AGPL 3.0, segundo o aviso do próprio programa |
| Versão estável mais recente | 9.9, de 27/11/2026, segundo a Wikipédia |
| Serviços que testa | SSH, FTP, Telnet, HTTP e HTTPS, SMB, RDP, MySQL, PostgreSQL, SMTP, IMAP, LDAP, VNC e outros |
| Pedido dos autores | Não usar em organizações militares ou de serviço secreto, nem para fins ilegais |
| Endereço oficial | [github.com/vanhauser-thc/thc-hydra](https://github.com/vanhauser-thc/thc-hydra) |

### 2.2 Quem fez

O **The Hacker's Choice** (THC) é um grupo internacional fundado em 1995, que publica pesquisas e ferramentas de segurança. Na história contada no site do grupo, o Hydra aparece em 2000 como o primeiro programa do mundo a quebrar logins de rede em paralelo. É isso que o nome lembra: na mitologia grega, a hidra é a serpente de várias cabeças.

### 2.3 Como funciona, em conceito

```mermaid
flowchart LR
    C["Candidatos<br/>(lista ou regra)"] --> H["Cérebro<br/>divide o trabalho"]
    H --> T1["Cabeça 1"]
    H --> T2["Cabeça 2"]
    H --> TN["Cabeça 16"]
    T1 --> S["Serviço de rede<br/>testado"]
    T2 --> S
    TN --> S
    S -- "recusou" --> H
    S -- "aceitou" --> R["Aviso: conta<br/>com senha fraca"]
```

| Peça | Papel |
|---|---|
| Candidatos | Vêm de uma lista de senhas prováveis (ataque de dicionário) ou são gerados por uma regra (força bruta) |
| Cabeças | Tarefas em paralelo, cada uma com a própria conexão. São 16 por alvo, se ninguém mudar |
| Cérebro | Coordena as cabeças e junta os resultados |
| Módulos | Um para cada tipo de serviço. O projeto foi feito para receber módulos novos |

Este relatório explica a ideia e não traz comandos do Hydra: o objetivo do CrackLab é ensinar defesa.

---

## 3. O que o CrackLab herdou do Hydra

### 3.1 A ideia central

> Do Hydra, o CrackLab continua herdando a ideia central do ataque: percorrer sistematicamente o espaço de possibilidades de um conjunto de caracteres, em tamanhos crescentes, comparando cada candidato com o alvo.
>
> — Relatório do CrackLab 2.1, seção 4.1

Na primeira versão do jogo, de 11/11/2026, isso era literal. O programa testava todas as combinações de 1 caractere, depois as de 2, depois as de 3, até achar a senha ou calcular que demoraria demais:

<table>
<tr>
<td><img src="../../assets/term_ataque_quebrado.png" alt="Terminal da primeira versão: tamanhos 1, 2 e 3 testados em ordem e a senha abc encontrada na tentativa 729"></td>
<td><img src="../../assets/term_vitoria.png" alt="Terminal da primeira versão: o ataque é abortado porque o tamanho 5 levaria tempo demais"></td>
</tr>
<tr>
<td align="center"><em>Figura 3 — Primeira versão: a senha <code>abc</code> cai na tentativa 729.</em></td>
<td align="center"><em>Figura 4 — Uma senha maior faz o programa desistir, e a Vítima vence.</em></td>
</tr>
</table>

Na versão 3.0 a ideia virou o **plano de ataque** do lado Invasor. O jogador escolhe quais caracteres e quais tamanhos cobrir, e o servidor calcula quantas combinações isso dá e quanto tempo levaria. Nenhuma senha é testada de verdade.

<p align="center"><img src="../../assets/docs/pt-BR/fb_invasor_plano.png" alt="Plano de ataque do lado Invasor: minúsculas e números, 9 caracteres, cerca de 10 elevado a 14 combinações" width="800"></p>
<p align="center"><em>Figura 5 — Versão 3.0: minúsculas e números em 9 caracteres são 36⁹ combinações, cerca de 10¹⁴.</em></p>

### 3.2 Hydra e CrackLab, lado a lado

| Aspecto | THC-Hydra | CrackLab 3.0 |
|---|---|---|
| Finalidade | Teste de segurança profissional | Jogo educativo |
| Alvo | Serviços reais, acessíveis pela rede | A senha criada na partida, pelo jogador ou pelo bot |
| Tipo de ataque | Online: cada tentativa vai para o serviço | Offline e simulado: supõe que o hash da senha já foi copiado |
| Como testa | Envia cada candidato ao serviço | Calcula o número de combinações e estima o tempo |
| Estratégias | Dicionário, listas de usuários e força bruta | Plano por tipo de caractere e tamanho; uma lista de 122 senhas comuns pesa na avaliação da senha |
| Velocidade | Depende da rede e do serviço | Velocidade do Argon2id medida no servidor, multiplicada pelo poder do atacante simulado |
| Interface | Linha de comando | Navegador, em 16 idiomas |
| Risco | Só pode ser usado com autorização | Nenhum: o jogo não acessa sistemas de ninguém |

O CrackLab não usa código do Hydra e não executa o programa. O que veio dele foi a ideia.

### 3.3 Ataque online e ataque offline

Esta é a maior diferença entre os dois, e muda até a defesa que funciona:

| | Online, como no Hydra | Offline, como no CrackLab |
|---|---|---|
| Onde a senha é testada | No serviço, um login por vez | No computador do atacante, contra uma cópia do hash |
| O que limita a velocidade | A rede e as regras do serviço | Só o poder de cálculo do atacante |
| Defesa que mais ajuda | Limite de tentativas e 2FA | Senha longa e hash lento com salt (Argon2id) |
| Testar todas as senhas de 8 letras minúsculas | A 100 por segundo, cerca de 66 anos | A 10 bilhões por segundo, cerca de 21 segundos |

As velocidades da última linha são valores redondos, escolhidos só para a conta. A de 10 bilhões por segundo supõe um hash rápido, que não foi feito para senhas.

### 3.4 O espaço de busca

A força bruta é uma conta: com **N** caracteres possíveis e senhas de tamanho **L**, existem **N^L** combinações. O CrackLab usa essa fórmula em `fb_analisar` e `fb_avaliar_plano` ([relatório do código](Codigo.md#51-força-bruta)).

| Caracteres usados | N | 4 caracteres | 8 caracteres | 12 caracteres |
|---|---:|---:|---:|---:|
| Só números | 10 | 10⁴ | 10⁸ | 10¹² |
| Só minúsculas | 26 | 4,6 × 10⁵ | 2,1 × 10¹¹ | 9,5 × 10¹⁶ |
| Letras e números | 62 | 1,5 × 10⁷ | 2,2 × 10¹⁴ | 3,2 × 10²¹ |
| Letras, números e símbolos | 95 | 8,1 × 10⁷ | 6,6 × 10¹⁵ | 5,4 × 10²³ |

Doze letras minúsculas sorteadas dão 14 vezes mais combinações do que oito caracteres de todos os tipos. **Tamanho vence complicação.** A conta só vale para senhas imprevisíveis: palavras e sequências conhecidas são testadas primeiro, e por isso o jogo desconta padrões e senhas comuns.

---

## 4. Como se defender desse ataque

O Hydra existe para mostrar onde a defesa falha. O CrackLab usa a mesma ideia para ensinar o que funciona:

| Defesa | O que faz contra a força bruta | Onde aparece no CrackLab |
|---|---|---|
| Senha longa e única | Aumenta o espaço de busca e impede que um vazamento abra outras contas | Força bruta, lado Vítima: medidor de força |
| Recusar senhas comuns | Tira do caminho o que um dicionário testa primeiro | Força bruta: etiqueta "senha comum" |
| Limite de tentativas | Com 5 tentativas a cada 15 minutos, testar todas as senhas de 8 minúsculas levaria mais de 1 milhão de anos | SQL injection: defesa "Limite de tentativas". No Administrador, a linha entra no código da vítima quando ela compra a defesa |
| Verificação em duas etapas (2FA) | A senha sozinha não abre a conta | Administrador: barra a entrada mesmo com a senha descoberta (figura 6) |
| Hash lento com salt (Argon2id) | Encarece cada tentativa offline | Força bruta: o resultado compara Argon2id e SHA-256 |
| Política de senha forte | Obriga toda a equipe a ter senhas melhores | Administrador: defesa comprada com o orçamento |
| Treinamento | Evita que alguém entregue a senha ou o código, sem força bruta nenhuma | Engenharia social. No Administrador, "Treinamento contra golpes" |

<p align="center"><img src="../../assets/docs/pt-BR/adm_partida.png" alt="Lado Administrador: o terminal do invasor mostra a senha descoberta e a entrada barrada pelo código de 2FA" width="800"></p>
<p align="center"><em>Figura 6 — Lado Administrador: a senha caiu em cerca de 1,2 hora simulada, mas o login pediu o código de 2FA e o ataque falhou.</em></p>

---

## 5. O livro: Técnicas para Hackers

### 5.1 A obra

<p align="center"><img src="../../assets/livro_tecnicas_para_hackers.png" alt="Capa vermelha do livro Técnicas para Hackers, Soluções para Segurança, versão 2, de Wilson Oliveira, editora Centro Atlântico" width="260"></p>
<p align="center"><em>Figura 7 — Capa da versão 2, de Paulo Buchinho. © Centro Atlântico, Lda., 2003.</em></p>

| Item | Detalhe |
|---|---|
| Título | Técnicas para Hackers – Soluções para Segurança – versão 2 |
| Autor | Wilson Oliveira |
| Editora | Centro Atlântico, Vila Nova de Famalicão (Portugal), Colecção Tecnologias |
| Publicação | Janeiro de 2003. A edição anterior, sem a marca "versão 2", é de abril de 2000 |
| ISBN | 972-8426-63-1 |
| Tamanho | 602 páginas, com 30 capítulos e 13 anexos |
| Faixa da capa | "O livro de segurança informática mais vendido em Portugal" |

Os relatórios antigos do CrackLab chamavam o livro de "Técnicas de Hackers". O título certo, conferido na capa e na ficha da editora, é "Técnicas **para** Hackers".

### 5.2 O que o autor do CrackLab tirou do livro

> Os conceitos de segurança da informação que sustentam o projeto foram estudados principalmente no livro em português "Técnicas de Hackers", de Wilson Oliveira. A obra foi muito importante para reunir o conhecimento técnico necessário e para entender o vocabulário da área, em especial a diferença entre hacker e cracker (que deu origem ao nome do projeto), o papel do invasor, as motivações e os métodos de ataque, entre eles a quebra de senhas por força bruta.
>
> — Relatório do CrackLab 2.0, seção 5.1

### 5.3 Hacker, cracker e o nome do jogo

O capítulo 2 do livro explica que não existe invasão sem invasor, e que ele costuma ser chamado de hacker ou de cracker. Os dois estudam os limites de um sistema. O que muda é o que fazem com o que descobrem:

| Palavra | No livro (p. 37) | No CrackLab |
|---|---|---|
| Hacker | Testa os limites de um sistema por estudo, curiosidade ou prazer | O papel que o jogo propõe: entender o ataque para saber se defender |
| Cracker | "utiliza as suas descobertas para prejudicar financeiramente alguém, em benefício próprio" | A primeira metade do nome. Na versão 2.0, o menu abria com "VÍTIMA vs CRACKER" |
| Invasor | Quem entra sem autorização, seja hacker ou cracker | O lado que ataca, na versão 1.0 e de novo na 3.0 |

O nome junta duas palavras: **Crack**, de *cracker*, e **Lab**, de laboratório. Nas palavras do autor, "como o projeto simula justamente o ataque de quebra de senhas, o termo escolhido é o do lado criminoso da história", e o laboratório é "um ambiente controlado de experimentação", que não toca em nenhum sistema real.

---

## 6. Do livro para o jogo

O paralelo abaixo foi montado para este relatório a partir do índice e do excerto que a editora publicou. Ele mostra onde os temas do jogo aparecem no livro.

| No livro | No CrackLab | Código |
|---|---|---|
| Quebra de passwords (cap. 2, p. 40), a ferramenta Crack (cap. 3, p. 50), Regras para Utilizadores e Palavras-chave (cap. 4, p. 58) | Força bruta | `ForcaBruta.c` |
| Criptografia (cap. 2, p. 33, e cap. 26, p. 479) | Hash da senha com Argon2id e comparação com SHA-256 | `Hash.c`, `Sha256.c` |
| Ataques DoS (cap. 2, p. 38, e cap. 10, p. 223) | DoS | `DosSim.c` |
| Firewalls (cap. 13, p. 273) e IDS (cap. 14, p. 329) | Defesas: regras de firewall, WAF e limite de tentativas com aviso à equipe | `DosSim.c`, `SqlSim.c` |
| Spoofing (cap. 2, p. 37) e ICQ: pedidos de desconhecidos e mensagens falsas (cap. 21, p. 398 e 401) | Engenharia social | `EngSocial.c` |
| Brechas de segurança (cap. 25, p. 477) | SQL injection | `SqlSim.c` |
| Prevenindo-se das invasões (cap. 24, p. 453): controlo de acessos, política de segurança e formação | Lado Administrador: a vítima reparte o orçamento entre as defesas | `AdminSim.c` |
| Legislação (cap. 2, p. 43) | Tudo simulado, e a [seção 9](#9-uso-responsável) deste relatório | — |

<table>
<tr>
<td><img src="../../assets/docs/pt-BR/se_vitima.png" alt="Celular da Vítima com uma conversa em que a suposta mãe foge da pergunta e pede o e-mail de administrador"></td>
<td><img src="../../assets/docs/pt-BR/dos_invasor.png" alt="Modo DoS, lado Invasor, com a distribuição de pontos entre os vetores"></td>
</tr>
<tr>
<td align="center"><em>Figura 8 — Engenharia social: a "mãe" de número novo foge da pergunta e pede um dado. No livro, sobre spoofing: "o invasor convence alguém de que ele é algo ou alguém que não é" (p. 37).</em></td>
<td align="center"><em>Figura 9 — DoS: carga contra capacidade. No livro: "É baseado na sobrecarga de capacidade ou numa falha não esperada" (p. 38).</em></td>
</tr>
</table>

O livro é de 2003, e a segurança mudou. O índice não traz os termos "SQL injection" nem "engenharia social": esses dois modos seguem referências atuais, como as recomendações da OWASP, e só o assunto tem parentesco com os capítulos citados.

| Em 2003, no livro | Em 2026, no CrackLab |
|---|---|
| Conversas no ICQ (cap. 21) | Mensagens no celular |
| Windows 95/98, NT, 2000 e Unix (caps. 6, 7 e 28) | Servidor num container Linux, na nuvem |
| SSL (cap. 17) | HTTPS com TLS, o sucessor do SSL, entregue pela Vercel e pelo Render |
| Regras para palavras-chave (cap. 4) | Medidor de força e política de senha, mais Argon2id e 2FA |

---

## 7. A brincadeira de esconde-esconde

Os relatórios das versões 2.x citam mais uma inspiração: o esconde-esconde. Ele explica por que a partida tem duas fases, uma de preparação, com o tempo contado, e outra de caça.

| Esconde-esconde | CrackLab |
|---|---|
| Quem se esconde | A Vítima (ou o bot), que cria a senha |
| O esconderijo | A senha: quanto mais longa e variada, mais difícil de achar |
| O tempo para se esconder | O cronômetro: 60, 30, 10 ou 3 segundos, conforme a dificuldade |
| Quem conta de olhos fechados | O Invasor, que não vê a senha: recebe só o hash e algumas pistas |
| "Lá vou eu!" | O ataque começa |
| Encontrar | A senha é descoberta, e o Invasor marca o ponto |
| Não encontrar | A janela de ataque acaba, e a Vítima marca o ponto |

<p align="center"><img src="../../assets/docs/pt-BR/fb_vitima_medidor.png" alt="Lado Vítima criando uma senha com o cronômetro e o medidor de força" width="800"></p>
<p align="center"><em>Figura 10 — Hora de se esconder: a Vítima cria a senha com o cronômetro correndo.</em></p>

---

## 8. Das inspirações à versão 3.0

```mermaid
flowchart LR
    H["THC-Hydra<br/>2000"] -- "método" --> V1
    L["Técnicas para Hackers<br/>2000 e 2003"] -- "vocabulário" --> V1
    V1["1.0<br/>terminal<br/>11/11/2026"] --> V2["2.0<br/>Vítima vs Cracker<br/>26/11/2026"]
    V2 --> V21["2.1<br/>SHA-256<br/>01/12/2026"]
    V21 --> V3["3.0<br/>navegador<br/>11/12/2026"]
    V3 --> AD["Administrador<br/>bot contra bot<br/>19/12/2026"]
```

A herança do Hydra mudou de forma a cada versão:

| Versão | Data | Como o ataque funciona | Hash da senha |
|---|---|---|---|
| 1.0 | 11/11/2026 | Testa de verdade cada combinação, em tamanhos crescentes, só contra a senha do próprio jogo | djb2, que não é criptográfico |
| 2.0 | 26/11/2026 | Igual, agora com 3 dificuldades, 7 idiomas e placar | djb2 |
| 2.1 | 01/12/2026 | Igual, com 4 dificuldades, 14 idiomas e cores no terminal | SHA-256 |
| 3.0 | 11/12/2026 | Simulado: o servidor calcula combinações e tempo, sem testar senhas. Entram SQL injection, DoS e engenharia social | Argon2id com salt |
| 3.0, com Administrador | 19/12/2026 | O jogador escolhe até 2 ataques e assiste bot contra bot | Argon2id ou SHA-256, conforme a compra da vítima |

Os modos novos deixaram o jogo mais perto do livro. As versões de terminal tratavam só de senhas, o assunto do Hydra. A 3.0 passou a tratar também de sobrecarga de serviço, bancos de dados, mensagens falsas e orçamento de defesa.

---

## 9. Uso responsável

O Hydra e o livro tratam de técnicas que servem tanto para atacar quanto para defender. O que separa um uso do outro é a **autorização**.

| Situação | Pode? |
|---|---|
| Testar o próprio computador, a própria rede ou um laboratório montado para isso | Sim |
| Testar o sistema de outra pessoa ou empresa com autorização por escrito, dentro do que foi combinado | Sim |
| Testar qualquer outro sistema, mesmo "só para ver se funciona" | Não |
| Jogar CrackLab | Sim: os ataques são simulados e nada sai do jogo |

Invadir sistemas é crime em boa parte do mundo. No Brasil, o art. 154-A do Código Penal, criado pela [Lei 12.737/2012](https://planalto.gov.br/ccivil_03/_Ato2011-2014/2012/Lei/L12737.htm) e alterado pela [Lei 14.155/2021](https://planalto.gov.br/ccivil_03/_ato2019-2022/2021/lei/l14155.htm), prevê reclusão de 1 a 4 anos e multa para quem invade dispositivo de uso alheio para obter, adulterar ou destruir dados sem autorização. No Reino Unido, o acesso não autorizado é crime pela seção 1 do [Computer Misuse Act 1990](https://www.legislation.gov.uk/ukpga/1990/18/section/1). Este parágrafo é um resumo, não orientação jurídica.

---

## 10. Glossário

| Termo | Significado |
|---|---|
| Hacker | Especialista com conhecimento técnico profundo, movido por curiosidade. Pode atuar de forma ética, em testes autorizados |
| Cracker | Quem quebra proteções, como senhas e sistemas, com intenção ilícita |
| Invasor | Quem entra sem autorização. No jogo, o lado que ataca |
| Força bruta | Testar as combinações possíveis até acertar |
| Ataque de dicionário | Testar uma lista de senhas prováveis, como palavras e senhas que já vazaram |
| Ataque online | Cada tentativa passa pelo serviço atacado |
| Ataque offline | As tentativas acontecem no computador do atacante, contra uma cópia dos hashes |
| Espaço de busca | Quantidade de combinações possíveis: N^L |
| Hash | Resultado de uma conta fácil de fazer e inviável de desfazer. É o que se guarda no lugar da senha |
| Salt | Valor aleatório misturado à senha antes do hash. Faz senhas iguais gerarem hashes diferentes |
| Argon2id | Função de hash para senhas, lenta de propósito e que ocupa memória |
| 2FA | Segunda prova de identidade além da senha, como um código no celular |
| Spoofing | Fingir ser outro endereço, sistema ou pessoa |
| DoS | Sobrecarregar um serviço até ele parar de responder |

---

## 11. Fontes

| Assunto | Fonte |
|---|---|
| THC: fundação e data do Hydra | [thc.org](https://www.thc.org/) |
| Hydra: autores, licença, tarefas em paralelo e serviços | [Kali Linux Tools](https://www.kali.org/tools/hydra/) |
| Hydra: para que serve | [Manual no Debian](https://manpages.debian.org/hydra/hydra.1) |
| Hydra: linguagem, cabeças, cérebro e versão mais recente | [Wikipédia, em inglês](https://en.wikipedia.org/wiki/Hydra_%28software%29) |
| Livro: ficha, índice, páginas e trechos citados | [Excerto publicado pela editora](http://www.centroatl.pt/titulos/tecnologias/imagens/excerto-ca-hackerseseguranca-v2.pdf) (PDF) |
| Livro: número de páginas | [Biblioteca Nacional de Portugal](https://bibliografia.bnportugal.gov.pt/bnp/bnp.exe/registo?mfn=62231&cl=en) |
| Livro: edição de abril de 2000 | [WOOK](https://www.wook.pt/livro/tecnicas-para-hackers-solucoes-para-seguranca-wilson-oliveira/108891) |
| Palavras do autor do CrackLab | Relatórios das versões 2.0 e 2.1, nos commits `32ca238` e `4e4b464` |
| Versões antigas do jogo | Código nos commits `0a96a78` (1.0), `af95d06` (2.0) e `660593e` (2.1) |

---

## 12. Créditos das imagens

| Figura | Crédito |
|---|---|
| 1 | Montagem feita para este relatório com o logo do Hydra, a tela inicial do CrackLab e a capa do livro |
| 2 | Logo do THC-Hydra, projeto do The Hacker's Choice |
| 3 e 4 | CrackLab 1.0, no terminal |
| 5, 6, 8, 9 e 10 | CrackLab 3.0, no navegador |
| 7 | Capa de Paulo Buchinho, © Centro Atlântico, Lda., 2003. Reproduzida só para identificar a obra |

Os direitos do logo do Hydra e da capa do livro continuam com os seus donos.
