// Modo DoS (simulado). "Trafego" aqui sao numeros num modelo de carga x
// capacidade calculado em DosSim.c. Nenhum trafego de rede e gerado.

import { api } from '../api.js';
import { t, fmtNum } from '../i18n.js';
import { el, svg, limpar, esperar, Relogio, reduzMovimento } from '../ui.js';

const VETORES = [0, 1, 2];
const DEFESAS = [0, 1, 2, 3, 4, 5];

export function iniciar(ctx) {
  return ctx.lado === 'vitima' ? vitima(ctx) : invasor(ctx);
}

function cabecalho(ctx, titulo, sub) {
  return el('div', { class: 'cab-tela' },
    el('div', {},
      el('span', { class: 'selo-lado' }, `${t(`lado.${ctx.lado}`)} | ${t('modo.dos')}`),
      el('h1', {}, titulo),
      el('p', {}, sub)),
    el('button', { class: 'btn', type: 'button', onclick: ctx.voltar }, t('nav.voltar')));
}

const pct = (x) => `${fmtNum(x * 100, 0)}%`;

// Grafico de barras da onda: carga por tick e linha da capacidade.
function criarGrafico() {
  const L = 560, A = 220, M = 26;
  const raiz = svg('svg', { class: 'grafico', viewBox: `0 0 ${L} ${A}`, role: 'img', 'aria-label': t('ds.grafico') });
  return {
    no: raiz,
    async desenhar(ticks) {
      while (raiz.firstChild) raiz.removeChild(raiz.firstChild);
      const max = Math.max(...ticks.map((k) => Math.max(k.carga, k.capacidade))) * 1.1 || 1;
      const larg = (L - M * 2) / ticks.length;
      const y = (v) => A - M - (v / max) * (A - M * 2);
      raiz.append(svg('line', { class: 'eixo', x1: M, x2: L - M, y1: A - M, y2: A - M }));
      const cap = ticks[0].capacidade;
      const barras = ticks.map((k, i) => {
        const r = svg('rect', {
          class: k.carga <= k.capacidade ? 'barra-ok' : 'barra-mal',
          x: M + i * larg + 6, width: larg - 12, y: A - M, height: 0, rx: 3,
        });
        raiz.append(r);
        raiz.append(svg('text', { x: M + i * larg + larg / 2, y: A - 8, 'text-anchor': 'middle' }, pct(k.disp)));
        return [r, k];
      });
      raiz.append(svg('line', { class: 'cap', x1: M, x2: L - M, y1: y(cap), y2: y(cap) }));
      for (const [r, k] of barras) {
        if (!reduzMovimento()) await esperar(140);
        r.setAttribute('y', y(k.carga));
        r.setAttribute('height', Math.max(1, A - M - y(k.carga)));
      }
    },
  };
}

function legenda() {
  return el('div', { class: 'legenda' },
    el('span', {}, el('i', { style: { background: 'var(--defesa)' } }), t('ds.leg.ok')),
    el('span', {}, el('i', { style: { background: 'var(--ataque)' } }), t('ds.leg.mal')),
    el('span', {}, el('i', { style: { background: 'var(--alerta)' } }), t('ds.capacidade')));
}

function resultado(venceu, texto) {
  return el('div', { class: `resultado ${venceu ? 'vitoria' : 'derrota'}`, role: 'status' },
    el('h2', {}, t(venceu ? 'fim.vitoria' : 'fim.derrota')), el('p', {}, texto));
}

function vetoresInfo() {
  return el('section', { class: 'bloco' }, el('h3', {}, t('ds.vetores')),
    el('ul', { class: 'dicas' }, VETORES.map((v) => el('li', {}, el('b', {}, t(`ds.v.${v}`)), ` ${t(`ds.v.${v}.d`)}`))));
}

// ================================ VITIMA ================================

async function vitima(ctx) {
  const { main } = ctx;
  const s = await api.post('/api/dos/vitima/iniciar', { usuario: ctx.usuario, dificuldade: ctx.estado.dificuldade });
  let intel = s.intel;
  let onda = s.ondaAtual;
  const escolhidas = new Set();
  let ocupado = false;

  const status = el('div', { class: 'status-linha' });
  const blocoIntel = el('div');
  const lista = el('div', { class: 'escolhas' });
  const grafico = criarGrafico();
  const historico = el('ol', { class: 'registro' }, el('li', { class: 'vazio-registro' }, t('ds.semOndas')));
  const relogio = new Relogio(s.tempo, () => rodar(), t('relogio.rotulo'));
  const botao = el('button', { class: 'btn btn-principal', type: 'button', onclick: () => rodar() }, t('ds.rodar'));
  ctx.definirLimpeza(() => relogio.parar());

  const coluna = el('div', {},
    el('section', { class: 'bloco bloco-destaque' },
      relogio.no, status, blocoIntel,
      el('h3', {}, t('ds.v.defesas')), lista,
      el('div', { class: 'acoes' }, botao)),
    el('section', { class: 'bloco' }, el('h3', {}, t('ds.graficoTitulo')), grafico.no, legenda()));
  const lateral = el('div', {},
    el('section', { class: 'bloco' }, el('h3', {}, t('ds.historico')), historico),
    vetoresInfo(),
    el('p', { class: 'nota' }, t('ds.nota')));
  main.append(cabecalho(ctx, t('ds.v.titulo'), t('ds.v.sub', { m: pct(s.metaVitima), o: s.totalOndas })), el('div', { class: 'jogo' }, coluna, lateral));

  const custo = () => [...escolhidas].reduce((a, d) => a + s.custos[d], 0);

  function desenhar(media) {
    const sobra = s.orcamento - custo();
    limpar(status).append(
      el('span', {}, t('ds.onda', { n: onda, t: s.totalOndas })),
      el('span', {}, t('ds.orcamento'), ' ', el('b', {}, String(sobra))),
      media !== undefined ? el('span', {}, t('ds.media'), ' ', el('b', {}, pct(media))) : '');

    limpar(blocoIntel);
    if (intel.nivel === 0) {
      const max = Math.max(...intel.ataque, 1);
      blocoIntel.append(el('p', { class: 'rotulo' }, t('ds.intel.completa')),
        el('div', { class: 'barras-intel' }, VETORES.map((v) => el('div', {}, t(`ds.v.${v}`),
          el('span', { style: { width: `${(intel.ataque[v] / max) * 100}%` } })))));
    } else if (intel.nivel === 1) {
      blocoIntel.append(el('p', { class: 'texto-2' }, t('ds.intel.principal', { v: t(`ds.v.${intel.principal}`) })));
    } else {
      blocoIntel.append(el('p', { class: 'texto-2' }, t('ds.intel.nada')));
    }

    limpar(lista);
    for (const d of DEFESAS) {
      const sel = escolhidas.has(d);
      lista.append(el('button', {
        type: 'button', class: 'escolha', 'aria-pressed': String(sel),
        disabled: !sel && s.custos[d] > sobra ? true : null,
        onclick: () => { if (sel) escolhidas.delete(d); else escolhidas.add(d); desenhar(media); },
      },
      el('span', { class: 'esc-nome' }, t(`ds.d.${d}`)),
      el('span', { class: 'esc-custo' }, t('sq.custo', { n: s.custos[d] })),
      el('span', { class: 'esc-desc' }, t(`ds.d.${d}.d`))));
    }
  }

  let mediaAtual;
  async function rodar() {
    if (ocupado) return;
    ocupado = true;
    relogio.parar();
    botao.disabled = true;
    lista.querySelectorAll('button').forEach((b) => { b.disabled = true; });
    const r = await api.post('/api/dos/vitima/onda', { sessao: s.sessao, defesas: [...escolhidas] }).catch((e) => {
      ocupado = botao.disabled = false;
      desenhar(mediaAtual);
      throw e;
    });
    await grafico.desenhar(r.onda.ticks);
    const vazio = historico.querySelector('.vazio-registro');
    if (vazio) vazio.remove();
    historico.prepend(el('li', { class: r.onda.disp >= s.metaVitima ? 'ok' : 'mal' },
      el('span', { class: 'reg-titulo' }, t('ds.ondaDisp', { n: onda, p: pct(r.onda.disp) })),
      el('span', { class: 'reg-sub' }, r.tempoEsgotado ? t('ds.semDefesa')
        : (r.onda.defesas.length ? r.onda.defesas.map((d) => t(`ds.d.${d}`)).join(', ') : t('ds.nenhuma')))));
    mediaAtual = r.media;

    if (r.fim) {
      ctx.registrarPartida(r.partida);
      relogio.no.remove();
      botao.remove();
      desenhar(mediaAtual);
      lista.querySelectorAll('button').forEach((b) => { b.disabled = true; });
      coluna.prepend(resultado(r.venceu, t(r.venceu ? 'ds.v.venceu' : 'ds.v.perdeu', { p: pct(r.media), m: pct(s.metaVitima) })));
      coluna.append(ctx.botoesFim());
      return;
    }
    onda = r.ondaAtual;
    intel = r.intel;
    escolhidas.clear();
    desenhar(mediaAtual);
    ocupado = false;
    botao.disabled = false;
    relogio.iniciar();
  }

  desenhar();
  relogio.iniciar();
}

// ================================ INVASOR ================================

async function invasor(ctx) {
  const { main } = ctx;
  const s = await api.post('/api/dos/invasor/iniciar', { usuario: ctx.usuario, dificuldade: ctx.estado.dificuldade });
  let onda = s.ondaAtual;
  const aloc = [4, 3, 3];
  let ocupado = false;

  const status = el('div', { class: 'status-linha' });
  const controles = el('div', { class: 'vetores' });
  const grafico = criarGrafico();
  const historico = el('ol', { class: 'registro' }, el('li', { class: 'vazio-registro' }, t('ds.semOndas')));
  const relogio = new Relogio(s.tempo, () => rodar(), t('relogio.rotulo'));
  const botao = el('button', { class: 'btn btn-principal', type: 'button', onclick: () => rodar() }, t('ds.i.lancar'));
  ctx.definirLimpeza(() => relogio.parar());

  const coluna = el('div', {},
    el('section', { class: 'bloco bloco-destaque' },
      relogio.no, status,
      el('h3', {}, t('ds.i.distribua')), controles,
      el('div', { class: 'acoes' }, botao)),
    el('section', { class: 'bloco' }, el('h3', {}, t('ds.graficoTitulo')), grafico.no, legenda()));
  const lateral = el('div', {},
    el('section', { class: 'bloco' }, el('h3', {}, t('ds.historico')), historico),
    el('section', { class: 'bloco' }, el('h3', {}, t('ds.i.defesasPossiveis')),
      el('ul', { class: 'dicas' }, DEFESAS.map((d) => el('li', {}, el('b', {}, t(`ds.d.${d}`)), ` ${t(`ds.d.${d}.d`)}`)))),
    el('p', { class: 'nota' }, t('ds.nota')));
  main.append(cabecalho(ctx, t('ds.i.titulo'), t('ds.i.sub', { n: s.pontos, m: pct(s.metaInvasor), o: s.totalOndas })), el('div', { class: 'jogo' }, coluna, lateral));

  const usados = () => aloc.reduce((a, b) => a + b, 0);

  function desenhar(media) {
    limpar(status).append(
      el('span', {}, t('ds.onda', { n: onda, t: s.totalOndas })),
      el('span', {}, t('ds.i.pontos'), ' ', el('b', {}, String(s.pontos - usados()))),
      media !== undefined ? el('span', {}, t('ds.media'), ' ', el('b', {}, pct(media))) : '');
    limpar(controles);
    for (const v of VETORES) {
      const saida = el('output', { 'aria-live': 'polite' }, String(aloc[v]));
      const menos = el('button', { class: 'btn btn-pequeno', type: 'button', 'aria-label': `${t('ds.i.menos')} ${t(`ds.v.${v}`)}`, disabled: aloc[v] <= 0 ? true : null,
        onclick: () => { aloc[v]--; desenhar(media); } }, '−');
      const mais = el('button', { class: 'btn btn-pequeno', type: 'button', 'aria-label': `${t('ds.i.mais')} ${t(`ds.v.${v}`)}`, disabled: usados() >= s.pontos ? true : null,
        onclick: () => { aloc[v]++; desenhar(media); } }, '+');
      controles.append(el('div', { class: 'vetor' },
        el('span', { class: 'esc-nome' }, el('b', {}, t(`ds.v.${v}`))),
        el('span', { class: 'vetor-ctrl' }, menos, saida, mais),
        el('span', { class: 'vetor-desc' }, t(`ds.v.${v}.d`))));
    }
  }

  async function rodar() {
    if (ocupado) return;
    ocupado = true;
    relogio.parar();
    botao.disabled = true;
    const r = await api.post('/api/dos/invasor/onda', { sessao: s.sessao, alocacao: aloc }).catch((e) => {
      ocupado = botao.disabled = false;
      throw e;
    });
    await grafico.desenhar(r.onda.ticks);
    const vazio = historico.querySelector('.vazio-registro');
    if (vazio) vazio.remove();
    historico.prepend(el('li', { class: r.onda.disp <= s.metaInvasor ? 'ok' : 'mal' },
      el('span', { class: 'reg-titulo' }, t('ds.ondaDisp', { n: onda, p: pct(r.onda.disp) })),
      el('span', { class: 'reg-sub' }, t('ds.i.botUsou', {
        l: r.onda.defesas.length ? r.onda.defesas.map((d) => t(`ds.d.${d}`)).join(', ') : t('ds.nenhuma'),
      }))));

    if (r.fim) {
      ctx.registrarPartida(r.partida);
      relogio.no.remove();
      botao.remove();
      desenhar(r.media);
      controles.querySelectorAll('button').forEach((b) => { b.disabled = true; });
      coluna.prepend(resultado(r.venceu, t(r.venceu ? 'ds.i.venceu' : 'ds.i.perdeu', { p: pct(r.media), m: pct(s.metaInvasor) })));
      coluna.append(ctx.botoesFim());
      return;
    }
    onda = r.ondaAtual;
    desenhar(r.media);
    ocupado = false;
    botao.disabled = false;
    relogio.iniciar();
  }

  desenhar();
  relogio.iniciar();
}
