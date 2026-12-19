# Correção da engenharia social e modo Administrador (design)

Aprovado em 2026-12-19.

## Intenção

1. **Correção:** na engenharia social, a resposta do bot tem que combinar
   com a opção que o jogador escolheu. Hoje a chave do texto da resposta
   depende só da etapa da conversa (e do humor, no lado Invasor), então
   várias opções recebem a resposta escrita para outra.
2. **Modo Administrador (roxo):** um terceiro lado, só de assistir. O
   jogador monta o confronto (tipo de site, linguagem da vítima, 1 ou 2
   ataques), aposta (opcional) em quem vence e acompanha tudo: a vítima
   escrevendo o código, o invasor preparando o ataque e, com engenharia
   social, os celulares dos dois. Serve para ver como a linguagem e o tipo
   de site mudam a defesa, de um jeito divertido.

## Objetivos

- Toda opção da engenharia social (Vítima e Invasor, todos os níveis,
  incluindo a pista falsa do Ultra Hard e a variante sutil do impostor)
  recebe uma resposta própria e coerente.
- Teste automático que joga todas as combinações pela API e confere que a
  resposta depende da opção e que todo texto existe nos idiomas completos.
- Modo Administrador com:
  - tipos de site: Banco, Loja online, Rede social, Hospital, Blog de
    notícias, Jogo online;
  - linguagens: Python, C, C++, Rust, Java, Go, JavaScript, PHP,
    TypeScript, cada uma "ideal", "boa" ou "pouco indicada" para o site;
  - 1 ou 2 ataques entre força bruta, SQL injection, DoS, engenharia
    social;
  - aposta opcional (Vítima ou Invasor);
  - acompanhamento: editor de código da vítima, terminal do invasor,
    celulares (só com engenharia social), resultado de cada ataque;
  - fim: quem venceu, por quê, e se a aposta deu certo.
- Textos em todos os 16 idiomas.

## Não objetivos

- Nenhum ataque real, payload real ou código de ataque executável. O
  terminal do invasor mostra etapas conceituais, como o resto do jogo.
- A dificuldade das Configurações não vale no modo Administrador.
- Nada de apostar pontos ou moeda do jogo: a aposta é só acertar/errar.

## Restrições

- Arquitetura atual: regras e sorteios no servidor em C; o navegador só
  mostra o que o servidor devolve (chaves de texto e números).
- CSP da Vercel: sem estilos inline em atributo (usar `el.style` via
  CSSOM, como o código já faz) e sem scripts externos.
- Sem dependências novas.

## Abordagens

1. **Simulação no servidor em C (escolhida):** um módulo novo `AdminSim`
   decide as defesas do bot vítima e a execução de cada ataque,
   reaproveitando as regras que já existem (bloqueios do SQL injection,
   modelo de carga do DoS, análise de senha da força bruta, tabelas do
   invasor da engenharia social). Devolve um "roteiro" da partida para o
   navegador animar. Mantém a regra do projeto de que as regras ficam no
   servidor.
2. Simulação toda em JavaScript: mais rápida de fazer, mas duplicaria as
   regras em dois lugares e quebraria a divisão atual. Descartada.

## Decisões

- **Vencedor:** o invasor vence se pelo menos um ataque passar; a vítima
  precisa segurar todos.
- **Linguagem:** adequação ao site dá mais orçamento de defesas à vítima.
  Cada linguagem tem traços próprios (desempenho contra DoS; acesso a
  banco seguro por padrão contra SQL injection; bibliotecas de hash de
  senha contra força bruta). Engenharia social ignora a linguagem.
- **Bots:** nível fixo intermediário, com sorte em cada partida.
- **Placar:** a partida entra no histórico com etiqueta roxa
  "Administrador". Aposta certa conta como vitória, errada como derrota,
  sem aposta não conta. O cabo de guerra Vítima × Invasor não se mexe.
- **Cor:** roxo em toda a tela do modo.

## Fica com quem implementa

Tabelas exatas de adequação e traços, textos, tempos das animações,
layout fino.
