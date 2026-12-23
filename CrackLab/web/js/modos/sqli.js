// Modo SQL Injection (simulado). Tecnicas e defesas sao conceitos: nenhuma
// consulta e montada ou enviada. As regras vivem em SqlSim.c no back-end.

import { api } from '../api.js';
import { t } from '../i18n.js';
import { el, limpar, esperar, Relogio, reduzMovimento } from '../ui.js';

export function iniciar(ctx) {
  return ctx.lado === 'vitima' ? vitima(ctx) : invasor(ctx);
}

function cabecalho(ctx, titulo, sub) {
  return el('div', { class: 'cab-tela' },
    el('div', {},
      el('span', { class: 'selo-lado' }, `${t(`lado.${ctx.lado}`)} | ${t('modo.sqli')}`),
      el('h1', {}, titulo),
      el('p', {}, sub)),
    el('button', { class: 'btn', type: 'button', onclick: ctx.voltar }, t('nav.voltar')));
}

const nomeDef = (d) => t(`sq.d.${d}`);
const nomeTec = (x) => t(`sq.t.${x}`);

function pips(atual, max) {
  const c = el('span', { class: 'pips', role: 'img', 'aria-label': `${atual}/${max}` });
  for (let i = 0; i < max; i++) c.append(el('i', { class: i < atual ? '' : 'vazio' }));
  return c;
}

function resultado(venceu, texto) {
  return el('div', { class: `resultado ${venceu ? 'vitoria' : 'derrota'}`, role: 'status' },
    el('h2', {}, t(venceu ? 'fim.vitoria' : 'fim.derrota')), el('p', {}, texto));
}

// ================================ VITIMA ================================

async function vitima(ctx) {
  const { main } = ctx;
  const s = await api.post('/api/sqli/vitima/iniciar', { usuario: ctx.usuario, dificuldade: ctx.estado.dificuldade });
  let est = { rodada: s.rodada, totalRodadas: s.totalRodadas, orcamento: s.orcamento, integridade: s.integridade, integridadeMax: s.integridadeMax, ativas: s.ativas };
  const selecionadas = new Set();

  const status = el('div', { class: 'status-linha' });
  const listaDef = el('div', { class: 'escolhas' });
  const registro = el('ol', { class: 'registro', 'aria-live': 'polite' }, el('li', { class: 'vazio-registro' }, t('sq.v.registroVazio')));
  let relogio = new Relogio(s.tempo, () => fecharRodada(true), t('relogio.rotulo'));
  const botao = el('button', { class: 'btn btn-principal', type: 'button', onclick: () => fecharRodada(false) }, t('sq.v.fechar'));
  let ocupado = false;
  ctx.definirLimpeza(() => relogio.parar());

  const coluna = el('div', {},
    el('section', { class: 'bloco bloco-destaque' },
      relogio.no, status,
      el('h3', {}, t('sq.v.defesas')),
      listaDef,
      el('div', { class: 'acoes' }, botao)));
  const lateral = el('div', {},
    el('section', { class: 'bloco' }, el('h3', {}, t('sq.registro')), registro),
    el('section', { class: 'bloco' }, el('h3', {}, t('sq.tecnicas')),
      el('ul', { class: 'dicas' }, s.tecnicas.map((x) => el('li', {}, el('b', {}, nomeTec(x.id)), ` ${t(`sq.t.${x.id}.d`)} `, el('span', { class: 'texto-2' }, t('sq.dano', { n: x.dano })))))),
    el('p', { class: 'nota' }, t('sq.nota')));

  main.append(cabecalho(ctx, t('sq.v.titulo'), t('sq.v.sub', { r: s.totalRodadas, a: s.ataquesPorRodada })), el('div', { class: 'jogo' }, coluna, lateral));

  function custoSelecionado() {
    let c = 0;
    for (const d of selecionadas) c += s.defesas[d].custo;
    return c;
  }

  function desenhar() {
    const sobra = est.orcamento - custoSelecionado();
    limpar(status).append(
      el('span', {}, t('sq.rodada', { r: est.rodada, t: est.totalRodadas })),
      el('span', {}, t('sq.orcamento'), ' ', el('b', {}, String(sobra))),
      el('span', {}, t('sq.integridade'), ' ', pips(est.integridade, est.integridadeMax)));
    limpar(listaDef);
    for (const d of s.defesas) {
      const ativa = est.ativas.includes(d.id);
      const sel = selecionadas.has(d.id);
      const podePagar = sel || d.custo <= sobra;
      const btn = el('button', {
        type: 'button', class: `escolha ${ativa ? 'ativa' : ''}`, 'aria-pressed': ativa ? null : String(sel),
        disabled: !ativa && !podePagar ? true : null,
        onclick: ativa ? null : () => { if (sel) selecionadas.delete(d.id); else selecionadas.add(d.id); desenhar(); },
      },
      el('span', { class: 'esc-nome' }, nomeDef(d.id)),
      el('span', { class: 'esc-custo' }, ativa ? t('sq.ativa') : t('sq.custo', { n: d.custo })),
      el('span', { class: 'esc-desc' }, t(`sq.d.${d.id}.d`), d.parcial ? ` ${t('sq.parcial')}` : ''));
      listaDef.append(btn);
    }
  }

  async function fecharRodada(acabouTempo) {
    if (ocupado) return;
    ocupado = true;
    relogio.parar();
    botao.disabled = true;
    const r = await api.post('/api/sqli/vitima/rodada', { sessao: s.sessao, comprar: [...selecionadas] }).catch((e) => {
      ocupado = botao.disabled = false;
      throw e;
    });
    selecionadas.clear();
    const vazio = registro.querySelector('.vazio-registro');
    if (vazio) vazio.remove();

    const titulo = el('li', { class: 'info' }, el('span', { class: 'reg-titulo' }, t('sq.rodada', { r: est.rodada, t: est.totalRodadas })),
      el('span', { class: 'reg-sub' }, r.tempoEsgotado ? t('sq.v.semCompra') : (r.compradas.length ? t('sq.v.comprou', { l: r.compradas.map(nomeDef).join(', ') }) : t('sq.v.nada'))));
    registro.prepend(titulo);
    for (const a of r.ataques) {
      if (!reduzMovimento()) await esperar(450);
      registro.prepend(el('li', { class: a.bloqueado ? 'ok' : 'mal' },
        el('span', { class: 'reg-titulo' }, t('sq.ataqueDe', { t: nomeTec(a.tecnica) })),
        el('span', { class: 'reg-sub' }, a.bloqueado ? t('sq.bloqueadoPor', { d: nomeDef(a.bloqueadoPor) }) : t('sq.passou', { n: a.dano }))));
    }
    est = { rodada: r.rodada, totalRodadas: r.totalRodadas, orcamento: r.orcamento, integridade: r.integridade, integridadeMax: r.integridadeMax, ativas: r.ativas };
    desenhar();

    if (r.fim) {
      ctx.registrarPartida(r.partida);
      relogio.no.remove();
      botao.remove();
      coluna.prepend(resultado(r.venceu, t(r.venceu ? 'sq.v.venceu' : 'sq.v.perdeu')));
      coluna.append(ctx.botoesFim());
      return;
    }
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
  const s = await api.post('/api/sqli/invasor/iniciar', { usuario: ctx.usuario, dificuldade: ctx.estado.dificuldade });
  let tentativas = s.tentativas;
  let reveladas = new Set();
  const testadas = new Set();
  let ocupado = false;

  const status = el('div', { class: 'status-linha' });
  const lista = el('div', { class: 'escolhas' });
  const conhecidas = el('ul', { class: 'dicas' });
  const registro = el('ol', { class: 'registro', 'aria-live': 'polite' }, el('li', { class: 'vazio-registro' }, t('sq.i.registroVazio')));
  const relogio = new Relogio(s.tempo, () => agir(null, true), t('relogio.rotulo'));
  const recon = el('button', { class: 'btn', type: 'button', onclick: () => agir(-1) }, t('sq.i.recon'));
  ctx.definirLimpeza(() => relogio.parar());

  const coluna = el('div', {},
    el('section', { class: 'bloco bloco-destaque' },
      relogio.no, status,
      el('h3', {}, t('sq.i.tecnicas')),
      lista,
      el('div', { class: 'acoes' }, recon),
      el('p', { class: 'nota' }, t(s.mostraBloqueador ? 'sq.i.comPista' : 'sq.i.semPista'))));
  const lateral = el('div', {},
    el('section', { class: 'bloco' }, el('h3', {}, t('sq.i.conhecidas')), conhecidas),
    el('section', { class: 'bloco' }, el('h3', {}, t('sq.registro')), registro),
    el('section', { class: 'bloco' }, el('h3', {}, t('sq.i.guia')),
      el('ul', { class: 'dicas' }, s.defesas.map((d) => el('li', {}, el('b', {}, nomeDef(d.id)), ': ',
        d.parcial ? t('sq.i.guiaParcial') : t('sq.i.guiaBloqueia', { l: d.bloqueia.map(nomeTec).join(', ') }))))),
    el('p', { class: 'nota' }, t('sq.nota')));

  main.append(cabecalho(ctx, t('sq.i.titulo'), t('sq.i.sub')), el('div', { class: 'jogo' }, coluna, lateral));

  function bloqueadaPorConhecida(tec) {
    for (const d of reveladas) if (s.defesas[d].bloqueia.includes(tec)) return true;
    return false;
  }

  function desenhar() {
    limpar(status).append(el('span', {}, t('sq.i.tentativas'), ' ', el('b', {}, String(tentativas))));
    limpar(lista);
    for (const x of s.tecnicas) {
      const conhecida = bloqueadaPorConhecida(x.id);
      lista.append(el('button', {
        type: 'button', class: `escolha ${testadas.has(x.id) ? 'testada' : ''}`, onclick: () => agir(x.id),
      },
      el('span', { class: 'esc-nome' }, nomeTec(x.id)),
      el('span', { class: 'esc-custo' }, conhecida ? t('sq.i.provavelBloqueada') : ''),
      el('span', { class: 'esc-desc' }, t(`sq.t.${x.id}.d`))));
    }
    limpar(conhecidas);
    if (!reveladas.size) conhecidas.append(el('li', { class: 'vazio-registro' }, t('sq.i.nenhuma')));
    for (const d of reveladas) conhecidas.append(el('li', {}, nomeDef(d)));
  }

  async function agir(tecnica, acabouTempo = false) {
    if (ocupado) return;
    ocupado = true;
    relogio.parar();
    const r = await api.post('/api/sqli/invasor/acao', {
      sessao: s.sessao, tecnica: acabouTempo ? 0 : tecnica, tempoEsgotado: acabouTempo,
    }).catch((e) => { ocupado = false; throw e; });
    tentativas = r.tentativas;
    reveladas = new Set(r.reveladas);
    if (tecnica !== null && tecnica >= 0 && !acabouTempo) testadas.add(tecnica);
    const vazio = registro.querySelector('.vazio-registro');
    if (vazio) vazio.remove();

    let classe = 'info', titulo = '', sub = '';
    if (r.resultado === 'sucesso') { classe = 'ok'; titulo = t('sq.ataqueDe', { t: nomeTec(r.tecnica) }); sub = t('sq.i.sucesso'); }
    else if (r.resultado === 'bloqueado') { classe = 'mal'; titulo = t('sq.ataqueDe', { t: nomeTec(r.tecnica) }); sub = r.defesa >= 0 ? t('sq.bloqueadoPor', { d: nomeDef(r.defesa) }) : t('sq.i.bloqueado'); }
    else if (r.resultado === 'recon') { titulo = t('sq.i.recon'); sub = r.defesa >= 0 ? t('sq.i.revelou', { d: nomeDef(r.defesa) }) : t('sq.i.reconNada'); }
    else if (r.resultado === 'tempo') { classe = 'mal'; titulo = t('relogio.esgotou'); sub = t('sq.i.perdeuVez'); }
    registro.prepend(el('li', { class: classe }, el('span', { class: 'reg-titulo' }, titulo), el('span', { class: 'reg-sub' }, sub)));
    desenhar();

    if (r.fim) {
      ctx.registrarPartida(r.partida);
      relogio.no.remove();
      recon.remove();
      lista.querySelectorAll('button').forEach((b) => { b.disabled = true; });
      coluna.prepend(resultado(r.venceu, t(r.venceu ? 'sq.i.venceu' : 'sq.i.perdeu')));
      coluna.append(el('section', { class: 'bloco' }, el('h3', {}, t('sq.i.defesasBot')),
        el('ul', { class: 'dicas' }, (r.defesasBot || []).map((d) => el('li', {}, nomeDef(d))))),
      ctx.botoesFim());
      return;
    }
    ocupado = false;
    relogio.iniciar();
  }

  desenhar();
  relogio.iniciar();
}
