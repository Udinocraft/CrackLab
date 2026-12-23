// Modo Forca Bruta (simulado). A senha vai para o back-end em C, que gera o
// hash Argon2id, analisa a forca e calcula o tempo estimado de um ataque.
// Nenhum ataque real acontece: a animacao so ilustra o resultado calculado.

import { api } from '../api.js';
import { t, fmtTempo, fmtPotencia, fmtNum } from '../i18n.js';
import { el, limpar, esperar, Relogio, reduzMovimento } from '../ui.js';

const CL = { min: 1, mai: 2, dig: 4, sim: 8 };
const ALFABETO = { 1: 26, 2: 26, 4: 10, 8: 33 };

export function iniciar(ctx) {
  return ctx.lado === 'vitima' ? vitima(ctx) : invasor(ctx);
}

function cabecalho(ctx, titulo, sub) {
  return el('div', { class: 'cab-tela' },
    el('div', {},
      el('span', { class: 'selo-lado' }, `${t(`lado.${ctx.lado}`)} | ${t('modo.fb')}`),
      el('h1', {}, titulo),
      el('p', {}, sub)),
    el('button', { class: 'btn', type: 'button', onclick: ctx.voltar }, t('nav.voltar')));
}

function nomesClasses(bits) {
  const n = [];
  if (bits & CL.min) n.push(t('fb.cl.min'));
  if (bits & CL.mai) n.push(t('fb.cl.mai'));
  if (bits & CL.dig) n.push(t('fb.cl.dig'));
  if (bits & CL.sim) n.push(t('fb.cl.sim'));
  return n;
}

function tagsAnalise(a) {
  const tags = el('ul', { class: 'tags' });
  tags.append(el('li', {}, t('fb.an.comprimento', { n: a.comprimento })));
  for (const nome of nomesClasses(a.classes)) tags.append(el('li', { class: 'bom' }, nome));
  const pd = [[16, 'fb.pd.comum'], [1, 'fb.pd.repeticao'], [2, 'fb.pd.sequencia'], [4, 'fb.pd.teclado'], [8, 'fb.pd.digitos']];
  for (const [bit, chave] of pd) if (a.padroes & bit) tags.append(el('li', { class: 'ruim' }, t(chave)));
  return tags;
}

function hashBloco(estado, hash) {
  const a = estado.argon2;
  // Destaca o prefixo $argon2id$ para mostrar o algoritmo
  const partes = hash.split('$');
  const pre = el('div', { class: 'hash' });
  if (partes.length > 2) {
    pre.append(el('b', {}, `$${partes[1]}`), `$${partes.slice(2).join('$')}`);
  } else {
    pre.textContent = hash;
  }
  return el('section', { class: 'bloco' },
    el('h3', {}, t('fb.hash.titulo')),
    pre,
    el('p', { class: 'nota' }, t('fb.hash.ajuda', { m: a.m, t: a.t, p: a.p, pm: a.prodM, pt: a.prodT })));
}

// Barras em escala logaritmica (1 s .. 10^20 s), com a janela marcada.
function comparacao(sim) {
  const largura = (seg) => {
    const l = Math.log10(Math.max(1, seg));
    return Math.max(2, Math.min(100, (l / 20) * 100));
  };
  const item = (nome, seg) => el('div', { class: 'comp-item' },
    el('span', { class: 'comp-nome' }, nome),
    el('span', { class: 'comp-valor' }, fmtTempo(seg)),
    el('span', { class: 'comp-barra' }, el('span', {
      style: { width: `${largura(seg)}%`, background: seg <= sim.janela ? 'var(--ataque)' : 'var(--defesa)' },
    })));
  return el('div', { class: 'comparacao' },
    item(t('fb.sim.argon'), sim.segArgon),
    item(t('fb.sim.argonProd'), sim.segArgonProd),
    item(t('fb.sim.sha'), sim.segSha),
    el('p', { class: 'comp-janela' }, t('fb.sim.janela', { t: fmtTempo(sim.janela, false) })));
}

// Animacao do "ataque": a barra enche ate a fracao percorrida do espaco.
async function animarAtaque(alvo, sim, log10Total) {
  const barra = el('span');
  const contador = el('div', { class: 'contador-tentativas', 'aria-hidden': 'true' });
  const bloco = el('section', { class: 'bloco bloco-destaque' },
    el('h3', {}, t('fb.sim.titulo')),
    el('p', { class: 'texto-2' }, t('fb.sim.atacante', { taxa: fmtPotencia(Math.log10(sim.taxaArgon)) })),
    el('div', { class: 'progresso-ataque' }, barra),
    contador);
  alvo.append(bloco);

  const frac = Math.max(0.003, Math.min(1, sim.fracao));
  const duracao = reduzMovimento() ? 0 : 2600;
  const inicio = performance.now();
  await new Promise((resolve) => {
    const passo = () => {
      const p = duracao ? Math.min(1, (performance.now() - inicio) / duracao) : 1;
      const e = 1 - Math.pow(1 - p, 3);
      barra.style.width = `${e * frac * 100}%`;
      const log10Feitas = Math.log10(Math.max(1, e * frac)) + log10Total;
      contador.textContent = `${t('fb.sim.testadas')}: ${fmtPotencia(Math.max(0, log10Feitas))}`;
      if (p < 1) requestAnimationFrame(passo); else resolve();
    };
    requestAnimationFrame(passo);
  });
  await esperar(250);
}

function resultado(venceu, titulo, texto) {
  return el('div', { class: `resultado ${venceu ? 'vitoria' : 'derrota'}`, role: 'status' },
    el('h2', {}, titulo), el('p', {}, texto));
}

// ================================ VITIMA ================================

async function vitima(ctx) {
  const { main, estado } = ctx;
  const dif = estado.dificuldades[estado.dificuldade];

  const usuario = el('input', { type: 'text', id: 'fb-usuario', maxlength: '40', value: ctx.usuario || '', autocomplete: 'off', placeholder: t('fb.v.usuario.ex') });
  const coluna = el('div');
  const lateral = el('div');

  const passo1 = el('section', { class: 'bloco' },
    el('div', { class: 'campo' }, el('label', { for: 'fb-usuario' }, t('fb.v.usuario')), usuario),
    el('p', { class: 'texto-2' }, t('fb.v.regra', { s: dif.tempo })),
    el('p', { class: 'texto-2' }, dif.indicadorForca ? t('fb.v.comMedidor') : t('fb.v.semMedidor')),
    el('div', { class: 'acoes' },
      el('button', { class: 'btn btn-principal', type: 'button', id: 'fb-comecar', onclick: () => comecar() }, t('fb.v.comecar'))));
  coluna.append(passo1);

  lateral.append(el('section', { class: 'bloco' },
    el('h3', {}, t('fb.v.dicas.titulo')),
    el('ul', { class: 'dicas' }, ['fb.v.dica1', 'fb.v.dica2', 'fb.v.dica3'].map((k) => el('li', {}, t(k))))),
  el('p', { class: 'nota' }, t('fb.nota')));

  main.append(cabecalho(ctx, t('fb.v.titulo'), t('fb.v.sub')), el('div', { class: 'jogo' }, coluna, lateral));
  usuario.addEventListener('keydown', (e) => { if (e.key === 'Enter') comecar(); });

  let relogio = null;
  ctx.definirLimpeza(() => relogio && relogio.parar());

  async function comecar() {
    const nome = usuario.value.trim() || t('fb.v.usuario.padrao');
    const sessao = await api.post('/api/fb/vitima/iniciar', { usuario: nome, dificuldade: ctx.estado.dificuldade });
    limpar(coluna);

    const senha = el('input', { type: 'password', id: 'fb-senha', class: 'senha-campo', maxlength: '128', autocomplete: 'off', spellcheck: 'false' });
    const mostrar = el('button', { class: 'btn btn-pequeno', type: 'button', 'aria-pressed': 'false' }, t('fb.v.mostrar'));
    mostrar.addEventListener('click', () => {
      const ver = senha.type === 'password';
      senha.type = ver ? 'text' : 'password';
      mostrar.setAttribute('aria-pressed', String(ver));
      mostrar.textContent = t(ver ? 'fb.v.esconder' : 'fb.v.mostrar');
      senha.focus();
    });

    const medidor = el('span');
    const rotuloForca = el('p', { class: 'texto-2', 'aria-live': 'polite' });
    const tags = el('div');
    const blocoForca = el('div', {},
      el('div', { class: 'rotulo' }, t('fb.v.forca')),
      el('div', { class: 'medidor' }, medidor), rotuloForca, tags);
    if (!sessao.indicador) {
      limpar(blocoForca).append(el('p', { class: 'nota' }, t('fb.v.semMedidor')));
    }

    let enviado = false;
    relogio = new Relogio(sessao.tempo, () => enviar(true), t('relogio.rotulo'));
    const enviarBtn = el('button', { class: 'btn btn-principal', type: 'button', onclick: () => enviar(false) }, t('fb.v.salvar'));

    coluna.append(el('section', { class: 'bloco bloco-destaque' },
      relogio.no,
      el('p', { class: 'texto-2' }, t('fb.v.usuarioLinha', { u: nome })),
      el('div', { class: 'campo' },
        el('label', { for: 'fb-senha' }, t('fb.v.senha')),
        el('div', { class: 'campo-com-botao' }, senha, mostrar)),
      blocoForca,
      el('div', { class: 'acoes' }, enviarBtn)));
    relogio.iniciar();
    senha.focus();
    senha.addEventListener('keydown', (e) => { if (e.key === 'Enter') enviar(false); });

    let atraso = null;
    let ultimaConsulta = 0;
    if (sessao.indicador) {
      senha.addEventListener('input', () => {
        clearTimeout(atraso);
        atraso = setTimeout(async () => {
          const valor = senha.value;
          const id = ++ultimaConsulta;
          if (!valor) { medidor.style.width = '0'; rotuloForca.textContent = ''; limpar(tags); return; }
          const r = await api.post('/api/fb/forca', { senha: valor, dificuldade: ctx.estado.dificuldade }).catch(() => null);
          if (!r || r.oculto || id !== ultimaConsulta || enviado) return;
          const a = r.analise;
          medidor.className = `forca-${a.classificacao}`;
          medidor.style.width = `${Math.max(6, (a.pontuacao / 6) * 100)}%`;
          rotuloForca.textContent = t('fb.v.forcaLinha', {
            c: t(['fb.fraca', 'fb.media', 'fb.forte'][a.classificacao]), b: fmtNum(a.bits, 0),
          });
          limpar(tags).append(tagsAnalise(a));
        }, 180);
      });
    }

    async function enviar(acabouTempo) {
      if (enviado) return;
      if (!acabouTempo && !senha.value) { senha.focus(); return; }
      enviado = true;
      relogio.parar();
      senha.disabled = true;
      enviarBtn.disabled = true;
      const valor = acabouTempo ? '' : senha.value;
      senha.value = '';
      const r = await api.post('/api/fb/vitima/enviar', { sessao: sessao.sessao, senha: valor }).catch((e) => {
        enviado = senha.disabled = enviarBtn.disabled = false;
        senha.value = valor;
        throw e;
      });
      ctx.registrarPartida(r.partida);
      await mostrarResultadoVitima(r);
    }
  }

  async function mostrarResultadoVitima(r) {
    limpar(coluna);
    limpar(lateral);
    if (r.tempoEsgotado) {
      coluna.append(resultado(false, t('fim.derrota'), t('fb.v.tempo')), ctx.botoesFim());
      return;
    }
    lateral.append(hashBloco(estado, r.hash),
      el('section', { class: 'bloco' }, el('h3', {}, t('fb.an.titulo')),
        el('p', { class: 'texto-2' }, t('fb.an.combinacoes', { n: fmtPotencia(r.analise.log10Combinacoes), b: fmtNum(r.analise.bits, 0) })),
        tagsAnalise(r.analise)));

    await animarAtaque(coluna, r.simulacao, r.analise.log10Combinacoes);

    const s = r.simulacao;
    const vezes = s.segArgon / Math.max(1e-12, s.segSha);
    coluna.prepend(resultado(r.venceu,
      t(r.venceu ? 'fim.vitoria' : 'fim.derrota'),
      r.venceu ? t('fb.v.resistiu', { t: fmtTempo(s.segArgon) }) : t('fb.v.quebrada', { t: fmtTempo(s.segArgon) })));
    coluna.append(el('section', { class: 'bloco' },
      el('h3', {}, t('fb.sim.comparar')),
      comparacao(s),
      el('p', { class: 'nota' }, t('fb.sim.licao', { x: fmtPotencia(Math.log10(Math.max(1, vezes))) }))),
    ctx.botoesFim());
  }

  return Promise.resolve();
}

// ================================ INVASOR ================================

async function invasor(ctx) {
  const { main, estado } = ctx;
  const dif = estado.dificuldades[estado.dificuldade];
  const coluna = el('div');
  const lateral = el('div');

  main.append(cabecalho(ctx, t('fb.i.titulo'), t('fb.i.sub')), el('div', { class: 'jogo' }, coluna, lateral));
  coluna.append(el('section', { class: 'bloco' },
    el('p', {}, t('fb.i.regra', { s: dif.tempo })),
    el('div', { class: 'acoes' },
      el('button', { class: 'btn btn-principal', type: 'button', onclick: () => comecar() }, t('fb.i.comecar')))));
  lateral.append(el('section', { class: 'bloco' },
    el('h3', {}, t('fb.i.manual.titulo')),
    el('ul', { class: 'dicas' }, ['fb.i.manual1', 'fb.i.manual2', 'fb.i.manual3'].map((k) => el('li', {}, t(k))))),
  el('p', { class: 'nota' }, t('fb.nota')));

  let relogio = null;
  ctx.definirLimpeza(() => relogio && relogio.parar());

  async function comecar() {
    const s = await api.post('/api/fb/invasor/iniciar', { usuario: ctx.usuario, dificuldade: ctx.estado.dificuldade });
    limpar(coluna);
    limpar(lateral);

    // O que vazou sobre a senha
    const intel = s.intel || {};
    const linhasIntel = [];
    if (intel.comprimento) linhasIntel.push(t('fb.i.intel.comp', { n: intel.comprimento }));
    if (intel.compMin) linhasIntel.push(t('fb.i.intel.faixa', { a: intel.compMin, b: intel.compMax }));
    if (intel.classes) linhasIntel.push(t('fb.i.intel.classes', { l: nomesClasses(intel.classes).join(', ') }));
    if (!linhasIntel.length) linhasIntel.push(t('fb.i.intel.nada'));

    lateral.append(hashBloco(estado, s.hash),
      el('section', { class: 'bloco' }, el('h3', {}, t('fb.i.intel')),
        el('ul', { class: 'dicas' }, linhasIntel.map((l) => el('li', {}, l)))));

    // Plano de ataque
    const checks = el('div', { class: 'checks', role: 'group', 'aria-label': t('fb.i.classes') });
    const marcados = {};
    for (const [chave, bit] of [['min', 1], ['mai', 2], ['dig', 4], ['sim', 8]]) {
      const input = el('input', { type: 'checkbox', checked: bit === 1 || bit === 4 });
      marcados[bit] = input;
      input.addEventListener('change', atualizarEstimativa);
      checks.append(el('label', { class: 'check' }, input, el('span', {}, t(`fb.cl.${chave}`))));
    }
    const sugMin = intel.comprimento || intel.compMin || 1;
    const sugMax = intel.comprimento || intel.compMax || 8;
    const cmin = el('input', { type: 'number', id: 'fb-cmin', min: '1', max: '64', value: String(sugMin) });
    const cmax = el('input', { type: 'number', id: 'fb-cmax', min: '1', max: '64', value: String(sugMax) });
    cmin.addEventListener('input', atualizarEstimativa);
    cmax.addEventListener('input', atualizarEstimativa);

    const estimativa = el('p', { class: 'texto-2', 'aria-live': 'polite' });
    let enviado = false;
    relogio = new Relogio(s.tempo, () => atacar(), t('relogio.rotulo'));
    const botao = el('button', { class: 'btn btn-principal', type: 'button', onclick: () => atacar() }, t('fb.i.lancar'));

    coluna.append(el('section', { class: 'bloco bloco-destaque' },
      relogio.no,
      el('h3', {}, t('fb.i.plano')),
      el('div', { class: 'rotulo' }, t('fb.i.classes')),
      checks,
      el('div', { class: 'linha-campos' },
        el('div', { class: 'campo' }, el('label', { for: 'fb-cmin' }, t('fb.i.cmin')), cmin),
        el('div', { class: 'campo' }, el('label', { for: 'fb-cmax' }, t('fb.i.cmax')), cmax)),
      estimativa,
      el('div', { class: 'acoes' }, botao)));
    relogio.iniciar();
    atualizarEstimativa();

    function plano() {
      let classes = 0;
      for (const bit of [1, 2, 4, 8]) if (marcados[bit].checked) classes |= bit;
      let a = Math.max(1, Math.min(64, parseInt(cmin.value, 10) || 1));
      let b = Math.max(1, Math.min(64, parseInt(cmax.value, 10) || a));
      if (b < a) b = a;
      return { classes: classes || 1, compMin: a, compMax: b };
    }

    function atualizarEstimativa() {
      const p = plano();
      let alf = 0;
      for (const bit of [1, 2, 4, 8]) if (p.classes & bit) alf += ALFABETO[bit];
      const la = Math.log10(alf);
      let max = -Infinity;
      const termos = [];
      for (let L = p.compMin; L <= p.compMax; L++) { termos.push(L * la); max = Math.max(max, L * la); }
      const log10Espaco = max + Math.log10(termos.reduce((acc, x) => acc + Math.pow(10, x - max), 0));
      const taxa = estado.argon2.taxaLocal * estado.argon2.multInvasor;
      const seg = Math.pow(10, Math.min(300, log10Espaco - Math.log10(taxa)));
      estimativa.textContent = t('fb.i.estimativa', {
        n: fmtPotencia(log10Espaco), t: fmtTempo(seg), j: fmtTempo(estado.argon2.janelaInvasor, false),
      });
    }

    async function atacar() {
      if (enviado) return;
      enviado = true;
      relogio.parar();
      botao.disabled = true;
      const r = await api.post('/api/fb/invasor/atacar', { sessao: s.sessao, ...plano() }).catch((e) => {
        enviado = botao.disabled = false;
        throw e;
      });
      ctx.registrarPartida(r.partida);
      limpar(coluna);
      await animarAtaque(coluna, r.simulacao, r.log10Espaco);

      let texto;
      if (r.venceu) texto = t('fb.i.venceu', { s: r.senhaBot, t: fmtTempo(r.simulacao.segArgon) });
      else if (!r.cobre) texto = t('fb.i.naoCobre', { s: r.senhaBot });
      else texto = t('fb.i.lento', { s: r.senhaBot, t: fmtTempo(r.simulacao.segArgon), j: fmtTempo(r.simulacao.janela, false) });
      if (r.tempoEsgotado) texto = `${t('fb.i.tempo')} ${texto}`;

      coluna.prepend(resultado(r.venceu, t(r.venceu ? 'fim.vitoria' : 'fim.derrota'), texto));
      coluna.append(el('section', { class: 'bloco' },
        el('h3', {}, t('fb.i.senhaBot')),
        el('p', { class: 'hash' }, r.senhaBot),
        tagsAnalise(r.analiseBot)),
      el('section', { class: 'bloco' }, el('h3', {}, t('fb.sim.comparar')), comparacao(r.simulacao)),
      ctx.botoesFim());
    }
  }
  return Promise.resolve();
}
