// Modo Administrador: o jogador so assiste. Ele monta o confronto (tipo
// de site, linguagem da vitima, 1 ou 2 ataques), pode apostar, e o
// servidor (AdminSim.c) devolve a partida inteira de uma vez. Aqui so
// animamos o roteiro: o editor da vitima, as defesas compradas, o
// terminal do invasor (etapas conceituais, nenhum comando real) e, com
// engenharia social, os celulares dos dois.

import { api } from '../api.js';
import { t, fmtNum, fmtTempo } from '../i18n.js';
import { el, svg, limpar, reduzMovimento, icone } from '../ui.js';
import { NOMES_LINGUAGEM, ARQUIVOS, montarCodigo } from './admin-codigo.js';

const ATAQUES = ['fb', 'sqli', 'dos', 'se'];
const FB = 0, SQLI = 1, DOS = 2, SE = 3;
const TOTAL_SITES = 6;
const CORES = { marina: '#1E9E6A', primo: '#3C7DD9', suporte: '#6B3FA0', colega: '#E08A1E' };
const PARADO = Symbol('parado');

// A escolha fica guardada entre partidas ("Assistir de novo").
const escolha = { site: 0, ling: -1, ataques: [], aposta: -1 };
let catalogo = null;
let execucao = null;

export async function iniciar(ctx) {
  if (!catalogo) catalogo = await api.get('/api/adm/catalogo');
  montar(ctx);
}

const pct = (x) => `${fmtNum(x * 100, 0)}%`;
const nomeSite = (s) => t(`ad.s.${s}`);
const nomeAtaque = (a) => t(`modo.${ATAQUES[a]}`);

function nomeDefesa(familia, id) {
  if (familia === SQLI) return t(`sq.d.${id}`);
  if (familia === DOS) return t(`ds.d.${id}`);
  return t(`${familia === FB ? 'ad.df' : 'ad.de'}.${id}`);
}

function nomesClasses(bits) {
  return ['fb.cl.min', 'fb.cl.mai', 'fb.cl.dig', 'fb.cl.sim'].filter((_, i) => bits & (1 << i)).map((k) => t(k));
}

function avatar(nome, rotulo) {
  return el('span', { class: 'avatar', style: { background: CORES[nome] || '#55657D' }, 'aria-hidden': 'true' },
    (rotulo || '?').trim().charAt(0).toUpperCase());
}

// Controle da animacao: pausas que o botao "Pular animacao" encurta e que
// param de vez quando o jogador sai da tela (nada continua escrevendo).
function novaExecucao(ctx) {
  if (execucao) execucao.parar();
  const ex = { vivo: true, pular: reduzMovimento(), timer: null, acordar: null };
  ex.pausa = (ms) => {
    if (!ex.vivo) return Promise.reject(PARADO);
    if (ex.pular) return Promise.resolve();
    return new Promise((resolver) => {
      ex.acordar = resolver;
      ex.timer = setTimeout(() => { ex.acordar = null; resolver(); }, ms);
    });
  };
  ex.pularTudo = () => {
    ex.pular = true;
    clearTimeout(ex.timer);
    const a = ex.acordar;
    ex.acordar = null;
    if (a) a();
  };
  ex.parar = () => { ex.vivo = false; clearTimeout(ex.timer); ex.acordar = null; };
  execucao = ex;
  ctx.definirLimpeza(ex.parar);
  return ex;
}

function cabecalho(titulo, sub, ...botoes) {
  return el('div', { class: 'cab-tela' },
    el('div', {},
      el('span', { class: 'selo-lado' }, t('lado.admin')),
      el('h1', {}, titulo),
      el('p', {}, sub)),
    el('div', { class: 'acoes acoes-cab' }, botoes));
}

// ============================ montar o confronto ============================

function montar(ctx) {
  if (execucao) { execucao.parar(); execucao = null; }
  const { main } = ctx;
  limpar(main);

  const btnComecar = el('button', { class: 'btn btn-principal', type: 'button', onclick: () => comecar() }, t('ad.comecar'));
  const falta = el('p', { class: 'nota', 'aria-live': 'polite' });
  const contador = el('span', { class: 'adm-contador' });

  const botoesSite = [];
  const sites = el('div', { class: 'adm-opcoes adm-sites', role: 'radiogroup', 'aria-label': t('ad.site.titulo') });
  for (let s = 0; s < TOTAL_SITES; s++) {
    const b = el('button', { type: 'button', role: 'radio', class: 'adm-opcao', onclick: () => { escolha.site = s; atualizar(); } },
      el('b', {}, nomeSite(s)), el('small', {}, t(`ad.s.${s}.d`)));
    botoesSite.push(b);
    sites.append(b);
  }

  const botoesLing = [];
  const tagsLing = [];
  const linguagens = el('div', { class: 'adm-opcoes adm-linguagens', role: 'radiogroup', 'aria-label': t('ad.ling.titulo') });
  NOMES_LINGUAGEM.forEach((nome, l) => {
    const tag = el('span', { class: 'adeq' });
    const b = el('button', { type: 'button', role: 'radio', class: 'adm-opcao', onclick: () => { escolha.ling = l; atualizar(); } },
      el('span', { class: 'adm-opcao-topo' }, el('b', { dir: 'ltr' }, nome), tag), el('small', {}, t(`ad.l.${l}.d`)));
    botoesLing.push(b);
    tagsLing.push(tag);
    linguagens.append(b);
  });

  const botoesAtaque = [];
  const ataques = el('div', { class: 'adm-opcoes adm-ataques', role: 'group', 'aria-label': t('ad.atq.titulo') });
  ATAQUES.forEach((id, a) => {
    const b = el('button', { type: 'button', class: 'adm-opcao adm-ataque', onclick: () => alternarAtaque(a) },
      icone(id), el('span', {}, el('b', {}, nomeAtaque(a)), el('small', {}, t(`ad.a.${id}.d`, { alvo: t('se.a.marina') }))));
    botoesAtaque.push(b);
    ataques.append(b);
  });

  const botoesAposta = [];
  const apostas = el('div', { class: 'adm-apostas', role: 'radiogroup', 'aria-label': t('ad.aposta.titulo') });
  [[-1, 'ad.aposta.nenhuma'], [0, 'ad.aposta.vitima'], [1, 'ad.aposta.invasor']].forEach(([valor, chave]) => {
    const b = el('button', { type: 'button', role: 'radio', class: `adm-opcao aposta-${valor + 1}`, onclick: () => { escolha.aposta = valor; atualizar(); } },
      el('span', { class: 'radio', 'aria-hidden': 'true' }), t(chave));
    botoesAposta.push([valor, b]);
    apostas.append(b);
  });

  function alternarAtaque(a) {
    const i = escolha.ataques.indexOf(a);
    if (i >= 0) escolha.ataques.splice(i, 1);
    else if (escolha.ataques.length < catalogo.maxAtaques) escolha.ataques.push(a);
    atualizar();
  }

  function atualizar() {
    botoesSite.forEach((b, s) => b.setAttribute('aria-checked', String(s === escolha.site)));
    botoesLing.forEach((b, l) => b.setAttribute('aria-checked', String(l === escolha.ling)));
    tagsLing.forEach((tag, l) => {
      const n = catalogo.adequacao[escolha.site][l];
      tag.className = `adeq adeq-${n}`;
      tag.textContent = t(`ad.adeq.${n}`);
    });
    const cheio = escolha.ataques.length >= catalogo.maxAtaques;
    botoesAtaque.forEach((b, a) => {
      const marcado = escolha.ataques.includes(a);
      b.setAttribute('aria-pressed', String(marcado));
      b.disabled = cheio && !marcado;
    });
    contador.textContent = t('ad.atq.contador', { n: escolha.ataques.length, max: catalogo.maxAtaques });
    botoesAposta.forEach(([valor, b]) => b.setAttribute('aria-checked', String(valor === escolha.aposta)));
    const pronto = escolha.ling >= 0 && escolha.ataques.length > 0;
    btnComecar.disabled = !pronto;
    falta.textContent = pronto ? '' : t(escolha.ling < 0 ? 'ad.falta.ling' : 'ad.falta.atq');
  }

  async function comecar() {
    if (escolha.ling < 0 || !escolha.ataques.length) return;
    btnComecar.disabled = true;
    try {
      await assistir(ctx);
    } catch (e) {
      if (e === PARADO) return;
      console.error(e);
      ctx.mostrarErro(e && e.codigo);
      if (main.contains(btnComecar)) atualizar();
    }
  }

  main.append(
    cabecalho(t('ad.titulo'), t('ad.sub'),
      el('button', { class: 'btn', type: 'button', onclick: ctx.inicio }, t('nav.trocarLado'))),
    el('p', { class: 'nota adm-nota' }, t('ad.nota')),
    el('section', { class: 'bloco' }, el('h2', {}, t('ad.site.titulo')), sites),
    el('section', { class: 'bloco' }, el('h2', {}, t('ad.ling.titulo')),
      el('p', { class: 'texto-2' }, t('ad.ling.ajuda')), linguagens),
    el('section', { class: 'bloco' },
      el('div', { class: 'adm-titulo-linha' }, el('h2', {}, t('ad.atq.titulo')), contador),
      el('p', { class: 'texto-2' }, t('ad.atq.ajuda')), ataques),
    el('section', { class: 'bloco' }, el('h2', {}, t('ad.aposta.titulo')),
      el('p', { class: 'texto-2' }, t('ad.aposta.ajuda')), apostas),
    el('div', { class: 'acoes' }, btnComecar), falta,
  );
  atualizar();
  ctx.focarTitulo();
}

// ================================ assistir ================================

async function assistir(ctx) {
  const cfg = { site: escolha.site, ling: escolha.ling, ataques: escolha.ataques.slice(), aposta: escolha.aposta };
  // Tela que pediu a partida. Se o jogador saiu dela enquanto o servidor
  // respondia (servidor lento ou acordando), a resposta e descartada: nao
  // pode apagar nem desenhar por cima da tela para onde ele foi.
  const telaDoPedido = ctx.main.firstElementChild;
  const r = await api.post('/api/adm/partida', {
    usuario: ctx.usuario, site: cfg.site, linguagem: cfg.ling, ataques: cfg.ataques, aposta: cfg.aposta,
  });
  if (!telaDoPedido || !ctx.main.contains(telaDoPedido)) return;
  // O servidor ja decidiu e guardou a partida: entra no placar mesmo que
  // o jogador saia antes do fim da animacao.
  ctx.registrarPartida(r.partida);

  const ex = novaExecucao(ctx);
  const { main } = ctx;
  limpar(main);
  const ling = NOMES_LINGUAGEM[cfg.ling];
  const temSocial = cfg.ataques.includes(SE);
  const temDos = cfg.ataques.includes(DOS);

  // ---------- cabecalho ----------
  const btnPular = el('button', { class: 'btn', type: 'button', onclick: () => { ex.pularTudo(); btnPular.hidden = true; } }, t('ad.pular'));
  btnPular.hidden = ex.pular;
  const sub = `${t('ad.v.ataques', { a: cfg.ataques.map(nomeAtaque).join(' + ') })} · ${t(`ad.v.aposta.${cfg.aposta + 1}`)}`;
  const fimArea = el('div', { class: 'adm-fim-area' });

  // ---------- vitima ----------
  const editorCodigo = el('code', {});
  const editor = el('div', { class: 'editor', dir: 'ltr' },
    el('div', { class: 'editor-barra' }, el('i'), el('i'), el('i'), el('span', {}, ARQUIVOS[cfg.ling])),
    el('pre', {}, editorCodigo));
  const medidor = el('span', { style: { width: '0%' } });
  const rotuloOrc = el('span', {}, t('ad.orcamento', { g: 0, o: r.orcamento }));
  const listaDefesas = el('ul', { class: 'adm-defesas', 'aria-live': 'polite' });
  const colVitima = el('div', { class: 'adm-coluna' },
    el('section', { class: 'bloco adm-bloco-vitima' },
      el('h3', {}, t('ad.vitima.titulo', { ling })),
      el('p', { class: 'texto-2' }, t(`ad.adeq.frase.${r.adequacao}`, { ling, para: t(`ad.s.${cfg.site}.para`) })),
      editor),
    el('section', { class: 'bloco' },
      el('h3', {}, t('ad.defesas')),
      el('div', { class: 'adm-orcamento' }, rotuloOrc, el('div', { class: 'medidor' }, medidor)),
      listaDefesas));

  // ---------- invasor ----------
  const terminal = el('div', { class: 'terminal', dir: 'ltr', 'aria-live': 'polite' });
  const registro = el('ul', { class: 'registro' }, el('li', { class: 'vazio-registro' }, t('ad.resultados.vazio')));
  const colInvasor = el('div', { class: 'adm-coluna' },
    el('section', { class: 'bloco adm-bloco-invasor' },
      el('h3', {}, t('ad.terminal')),
      el('div', { class: 'terminal-caixa' }, el('div', { class: 'editor-barra' }, el('i'), el('i'), el('i'), el('span', {}, 'invasor@lab')), terminal)),
    el('section', { class: 'bloco' }, el('h3', {}, t('ad.resultados')), registro));

  // ---------- monitor do DoS ----------
  const grafico = temDos ? criarGrafico(ex) : null;
  const rotuloOnda = el('p', { class: 'texto-2' }, t('ad.monitor.espera'));
  if (grafico) {
    colVitima.append(el('section', { class: 'bloco' },
      el('h3', {}, t('ad.monitor')), rotuloOnda, grafico.no, legendaGrafico()));
  }

  // ---------- celulares ----------
  const cels = temSocial ? criarCelulares() : null;

  main.append(
    cabecalho(`${nomeSite(cfg.site)} · ${ling}`, sub,
      btnPular,
      el('button', { class: 'btn', type: 'button', onclick: () => montar(ctx) }, t('ad.mudar'))),
    fimArea,
    el('div', { class: 'adm-palco' }, colVitima, colInvasor),
  );
  if (cels) main.append(cels.no);
  ctx.focarTitulo();

  // ---------- utilidades de cena ----------
  function linha(texto, tipo = '') {
    terminal.append(el('div', { class: `term-linha ${tipo}` }, tipo === 'cmd' ? `$ ${texto}` : texto));
    terminal.scrollTop = terminal.scrollHeight;
  }

  async function digitar(linhas) {
    for (const l of linhas) {
      const no = el('span', { class: `cod ${l.tipo}` });
      editorCodigo.append(no, '\n');
      if (ex.pular || !l.texto) {
        no.textContent = l.texto;
      } else {
        for (let i = 3; i < l.texto.length; i += 3) {
          no.textContent = l.texto.slice(0, i);
          await ex.pausa(14);
        }
        no.textContent = l.texto;
        await ex.pausa(70);
      }
      editor.querySelector('pre').scrollTop = editorCodigo.scrollHeight;
    }
  }

  function resultadoAtaque(a, texto) {
    const vazio = registro.querySelector('.vazio-registro');
    if (vazio) vazio.remove();
    registro.append(el('li', { class: a.sucesso ? 'mal' : 'ok' },
      el('span', { class: 'reg-titulo' }, `${nomeAtaque(a.tipo)}: ${t(a.sucesso ? 'ad.passou' : 'ad.segurou')}`),
      el('span', { class: 'reg-sub' }, texto)));
  }

  // ---------- roteiro ----------
  try {
    linha(t('ad.t.espera'), 'info');

    const ativas = (familia, id) => r.defesas.some((d) => d.familia === familia && d.id === id);
    await digitar(montarCodigo(cfg.ling, {
      limite: ativas(SQLI, 6) || ativas(DOS, 2),
      param: ativas(SQLI, 0),
      hashLento: ativas(FB, 0),
      doisFatores: ativas(FB, 2),
    }, (chave) => t(chave)));

    let gasto = 0;
    for (const d of r.defesas) {
      gasto += d.custo;
      listaDefesas.append(el('li', { class: d.gratis ? 'gratis' : '' },
        el('span', {}, el('b', {}, nomeDefesa(d.familia, d.id)), el('small', {}, t('ad.contra', { a: nomeAtaque(d.familia) }))),
        el('span', { class: 'adm-custo' }, d.gratis ? t('ad.gratis', { ling }) : t('ad.custo', { n: d.custo }))));
      rotuloOrc.textContent = t('ad.orcamento', { g: gasto, o: r.orcamento });
      medidor.style.width = `${Math.round((gasto / Math.max(1, r.orcamento)) * 100)}%`;
      await ex.pausa(260);
    }
    if (!r.defesas.length) listaDefesas.append(el('li', { class: 'vazio-registro' }, t('ad.defesas.nenhuma')));
    linha(t('ad.t.publicado', { site: nomeSite(cfg.site) }), 'info');
    await ex.pausa(500);

    for (const a of r.ataques) {
      linha(`— ${nomeAtaque(a.tipo)} —`, 'titulo');
      await ex.pausa(300);
      let texto;
      if (a.tipo === SQLI) texto = await cenaSql(a);
      else if (a.tipo === DOS) texto = await cenaDos(a);
      else if (a.tipo === FB) texto = await cenaForca(a);
      else texto = await cenaSocial(a);
      linha(t(a.sucesso ? 'ad.t.ok' : 'ad.t.falhou'), a.sucesso ? 'mal' : 'ok');
      resultadoAtaque(a, texto);
      await ex.pausa(600);
    }
    terminar();
  } catch (e) {
    if (e !== PARADO) throw e;
  }

  // ---------- cenas de cada ataque ----------
  async function cenaSql(a) {
    for (const p of a.passos) {
      if (p.tecnica < 0) {
        linha(t('ad.t.sq.recon'), 'cmd');
        await ex.pausa(600);
        linha(p.defesa >= 0 ? t('ad.t.sq.viu', { d: t(`sq.d.${p.defesa}`) }) : t('ad.t.sq.nada'), 'info');
      } else {
        linha(t('ad.t.sq.tenta', { tec: t(`sq.t.${p.tecnica}`) }), 'cmd');
        await ex.pausa(650);
        if (p.resultado === 'sucesso') linha(t('ad.t.sq.passou'), 'mal');
        else linha(p.defesa >= 0 ? t('ad.t.sq.bloq', { d: t(`sq.d.${p.defesa}`) }) : t('ad.t.sq.bloqSem'), 'ok');
      }
      await ex.pausa(250);
    }
    const ultima = a.passos[a.passos.length - 1];
    return t(`ad.m.sqli.${a.motivo}`, { tec: ultima ? t(`sq.t.${ultima.tecnica}`) : '', n: a.passos.length - 1 });
  }

  async function cenaDos(a) {
    linha(t('ad.t.ds.cap', { ling, x: fmtNum(a.multCapacidade, 2) }), 'info');
    for (let k = 0; k < a.ondas.length; k++) {
      const o = a.ondas[k];
      linha(t('ad.t.ds.onda', { n: k + 1, v: t(`ds.v.${o.foco}`) }), 'cmd');
      rotuloOnda.textContent = t('ad.monitor.onda', { n: k + 1, total: a.ondas.length });
      await grafico.desenhar(o.ticks);
      linha(t('ad.t.ds.disp', { p: pct(o.disp) }), o.disp >= a.meta ? 'ok' : 'mal');
      await ex.pausa(400);
    }
    linha(t('ad.t.ds.media', { m: pct(a.media), meta: pct(a.meta) }), 'info');
    return t(`ad.m.dos.${a.motivo}`, { m: pct(a.media), meta: pct(a.meta) });
  }

  async function cenaForca(a) {
    const alg = a.algoritmo === 'argon2id' ? 'Argon2id' : 'SHA-256';
    linha(t('ad.t.fb.alvo'), 'cmd');
    await ex.pausa(500);
    linha(t('ad.t.fb.alg', { alg }), 'info');
    linha(t('ad.t.fb.senha', { n: a.comprimento, c: nomesClasses(a.classes).join(', ') }), 'info');
    linha(t('ad.t.fb.rodando'), 'cmd');
    await ex.pausa(1100);
    const tempo = fmtTempo(a.segundos);
    const janela = fmtTempo(a.janela, false);
    linha(t(a.quebrada ? 'ad.t.fb.quebrou' : 'ad.t.fb.resistiu', { t: tempo, j: janela }), a.quebrada ? 'mal' : 'ok');
    if (a.quebrada && a.doisFatores) {
      await ex.pausa(500);
      linha(t('ad.t.fb.2fa'), 'ok');
    }
    return t(`ad.m.fb.${a.motivo}`, { alg, t: tempo, j: janela });
  }

  async function cenaSocial(a) {
    const persona = t(`se.p.${a.persona}`);
    const alvo = { alvo: t('se.a.marina') };
    cels.iniciar(a.persona, persona);
    linha(t('ad.t.se.disfarce', { p: persona }), 'cmd');
    await ex.pausa(500);
    for (let i = 0; i < a.conversa.length; i++) {
      const m = a.conversa[i];
      const ultima = i === a.conversa.length - 1;
      cels.mensagem('invasor', t(m.enviada, alvo));
      linha(t('ad.t.se.enviou'), '');
      await cels.digitando(ex, 'vitima', 900);
      if (ultima) cels.sistema(t(m.resposta, alvo), a.sucesso ? 'mal' : 'ok');
      else cels.mensagem('vitima', t(m.resposta, alvo));
      linha(t('ad.t.se.susp', { n: fmtNum(Math.min(100, m.suspeita), 0) }), m.desconfiada ? 'ok' : 'info');
      await ex.pausa(500);
    }
    if (a.sinais.length) linha(t('ad.t.se.sinais', { l: a.sinais.map((x) => t(`se.sinal.${x}`)).join(', ') }), 'info');
    return t(`ad.m.se.${a.motivo}`, { p: persona });
  }

  // ---------- fim ----------
  function terminar() {
    btnPular.hidden = true;
    const venceuInvasor = r.invasorVenceu;
    const aposta = r.aposta < 0 ? t('ad.aposta.semAposta')
      : t(`ad.aposta.${r.acertou ? 'certa' : 'errada'}.${r.aposta}`);
    const licoes = [t(`ad.licao.adeq.${r.adequacao}`, { ling, para: t(`ad.s.${cfg.site}.para`), o: r.orcamento })];
    for (const a of cfg.ataques) {
      if (a === SQLI) licoes.push(t(`ad.licao.banco.${r.tracos.bancoSeguro}`, { ling }));
      if (a === FB) licoes.push(t(`ad.licao.senhas.${r.tracos.senhas}`, { ling }));
      if (a === DOS) licoes.push(t(`ad.licao.desemp.${r.tracos.desempenho}`, { ling }));
      if (a === SE) licoes.push(t('ad.licao.se'));
    }
    limpar(fimArea).append(
      el('div', { class: `resultado adm-fim ${venceuInvasor ? 'inv' : 'vit'}`, role: 'status' },
        el('h2', {}, t(venceuInvasor ? 'ad.fim.invasor' : 'ad.fim.vitima')),
        el('p', {}, t(venceuInvasor ? 'ad.fim.invasor.d' : 'ad.fim.vitima.d')),
        el('p', { class: `adm-aposta ${r.aposta < 0 ? 'nenhuma' : r.acertou ? 'certa' : 'errada'}` }, aposta)),
      el('section', { class: 'bloco' },
        el('h3', {}, t('ad.licao.titulo')),
        el('ul', { class: 'dicas' }, licoes.map((x) => el('li', {}, x)))),
      el('div', { class: 'acoes' },
        el('button', { class: 'btn btn-principal', type: 'button', onclick: () => repetir() }, t('ad.denovo')),
        el('button', { class: 'btn', type: 'button', onclick: () => montar(ctx) }, t('ad.mudar')),
        el('button', { class: 'btn', type: 'button', onclick: ctx.inicio }, t('ad.inicio'))));
    window.scrollTo({ top: 0, behavior: reduzMovimento() ? 'auto' : 'smooth' });
  }

  async function repetir() {
    try {
      await assistir(ctx);
    } catch (e) {
      if (e === PARADO) return;
      console.error(e);
      ctx.mostrarErro(e && e.codigo);
    }
  }
}

// ============================ peças da tela ============================

// Grafico de barras de uma onda (mesmas classes do modo DoS), com as
// pausas da execucao para poder pular ou parar.
function criarGrafico(ex) {
  const L = 560, A = 200, M = 26;
  const raiz = svg('svg', { class: 'grafico', viewBox: `0 0 ${L} ${A}`, role: 'img', 'aria-label': t('ds.grafico') });
  return {
    no: raiz,
    async desenhar(ticks) {
      while (raiz.firstChild) raiz.removeChild(raiz.firstChild);
      const max = Math.max(...ticks.map((k) => Math.max(k.carga, k.capacidade))) * 1.1 || 1;
      const larg = (L - M * 2) / ticks.length;
      const y = (v) => A - M - (v / max) * (A - M * 2);
      raiz.append(svg('line', { class: 'eixo', x1: M, x2: L - M, y1: A - M, y2: A - M }));
      const barras = ticks.map((k, i) => {
        const r = svg('rect', { class: k.carga <= k.capacidade ? 'barra-ok' : 'barra-mal', x: M + i * larg + 6, width: larg - 12, y: A - M, height: 0, rx: 3 });
        raiz.append(r, svg('text', { x: M + i * larg + larg / 2, y: A - 8, 'text-anchor': 'middle' }, pct(k.disp)));
        return [r, k];
      });
      const cap = ticks[0].capacidade;
      raiz.append(svg('line', { class: 'cap', x1: M, x2: L - M, y1: y(cap), y2: y(cap) }));
      for (const [r, k] of barras) {
        await ex.pausa(120);
        r.setAttribute('y', y(k.carga));
        r.setAttribute('height', Math.max(1, A - M - y(k.carga)));
      }
    },
  };
}

function legendaGrafico() {
  return el('div', { class: 'legenda' },
    el('span', {}, el('i', { style: { background: 'var(--defesa)' } }), t('ds.leg.ok')),
    el('span', {}, el('i', { style: { background: 'var(--ataque)' } }), t('ds.leg.mal')),
    el('span', {}, el('i', { style: { background: 'var(--alerta)' } }), t('ds.capacidade')));
}

// Dois celulares lado a lado: o da vitima (Marina) e o do invasor.
// Cada mensagem aparece nos dois, do ponto de vista de cada um.
function criarCelulares() {
  const marina = t('se.a.marina');
  const topoVitima = el('div', { class: 'cel-topo' }, el('h3', {}, '…'));
  const topoInvasor = el('div', { class: 'cel-topo' }, avatar('marina', marina), el('h3', {}, marina));
  const convVitima = el('div', { class: 'conversa', 'aria-live': 'polite' }, el('div', { class: 'bolha sistema' }, t('ad.cel.aguardando')));
  const convInvasor = el('div', { class: 'conversa' }, el('div', { class: 'bolha sistema' }, t('ad.cel.aguardando')));
  const celular = (rotulo, topo, conv) => el('figure', { class: 'adm-cel' },
    el('figcaption', {}, rotulo),
    el('div', { class: 'celular' }, el('div', { class: 'tela-cel' }, topo, conv)));
  const no = el('section', { class: 'bloco adm-cels-bloco' },
    el('h3', {}, t('ad.cels')),
    el('div', { class: 'adm-cels' },
      celular(t('ad.cel.vitima', { nome: marina }), topoVitima, convVitima),
      celular(t('ad.cel.invasor'), topoInvasor, convInvasor)));

  const rolar = () => { convVitima.scrollTop = convVitima.scrollHeight; convInvasor.scrollTop = convInvasor.scrollHeight; };
  const bolha = (conv, classe, texto) => conv.append(el('div', { class: `bolha ${classe}` }, texto));
  return {
    no,
    iniciar(persona, nome) {
      limpar(topoVitima).append(avatar(persona, nome), el('h3', {}, nome));
      limpar(convVitima);
      limpar(convInvasor);
    },
    // quem = quem enviou ('invasor' ou 'vitima')
    mensagem(quem, texto) {
      bolha(convInvasor, quem === 'invasor' ? 'minha' : 'deles', texto);
      bolha(convVitima, quem === 'vitima' ? 'minha' : 'deles', texto);
      rolar();
    },
    sistema(texto, classe) {
      bolha(convInvasor, `sistema ${classe}`, texto);
      bolha(convVitima, `sistema ${classe}`, texto);
      rolar();
    },
    async digitando(ex, quem, ms) {
      if (ex.pular) return;
      const conv = quem === 'vitima' ? convInvasor : convVitima; // aparece no celular de quem espera
      const d = el('div', { class: 'digitando' }, t('se.cel.digitando'));
      conv.append(d);
      rolar();
      try { await ex.pausa(ms); } finally { d.remove(); }
    },
  };
}
