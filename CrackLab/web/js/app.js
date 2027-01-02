// CrackLab 3.0 - interface principal: menu, configuracoes, placar e
// despacho para os modos de jogo. Fala com o back-end em C via api.js.

import { api, quandoFalhar, ErroApi } from './api.js';
import { IDIOMAS, carregarIdioma, idiomaAtual, t, aplicarTextos } from './i18n.js';
import { el, limpar, icone } from './ui.js';
import * as placar from './placar.js';
import * as forca from './modos/forca.js';
import * as sqli from './modos/sqli.js';
import * as dos from './modos/dos.js';
import * as social from './modos/social.js';
import * as admin from './modos/admin.js';
import { blocoAjustes, telaAjustes, nivelBot, nomeNivel } from './social-config.js';

const MODOS = [
  { id: 'fb', modulo: forca },
  { id: 'sqli', modulo: sqli },
  { id: 'dos', modulo: dos },
  { id: 'se', modulo: social, semTempo: true },
];
const NOMES_ATAQUE = ['fb', 'sqli', 'dos', 'se'];
const LADO_DO_MODO = ['lado.vitima', 'lado.invasor', 'lado.admin'];
const TAG_LADO = ['vit', 'inv', 'adm'];

const main = document.getElementById('conteudo');
const app = {
  estado: null,
  usuario: localStorage.getItem('cracklab.usuario') || '',
  limpeza: null,   // funcao para parar timers do modo atual ao sair
};

// ------------------------------- utilidades -------------------------------

const TEXTO_ERRO = {
  sem_servidor: 'erro.servidor',
  lotado: 'erro.lotado',    // sem vaga para mais uma partida
  ocupado: 'erro.lotado',   // sem vaga para mais uma conexao
  sessao: 'erro.sessao',    // a partida expirou ou o servidor reiniciou
};

function mostrarErro(codigo) {
  if (app.iniciando) return; // durante a espera inicial a tela ja explica
  const caixa = document.getElementById('aviso-erro');
  caixa.textContent = t(TEXTO_ERRO[codigo] || 'erro.geral');
  caixa.hidden = false;
  clearTimeout(mostrarErro.id);
  mostrarErro.id = setTimeout(() => { caixa.hidden = true; }, 6000);
}
quandoFalhar(mostrarErro);

// Erro numa acao no meio do jogo (botao, cronometro): sem este aviso, ela
// pareceria nao fazer nada. Cada modo destrava a propria tela.
window.addEventListener('unhandledrejection', (e) => {
  if (e.reason instanceof ErroApi) mostrarErro(e.reason.codigo);
});

function atualizarPlacar(p = placar.resumo()) {
  const v = p.pontosVitima, i = p.pontosInvasor;
  const total = v + i;
  const pct = total ? (v / total) * 100 : 50;
  document.getElementById('pontos-vitima').textContent = v;
  document.getElementById('pontos-invasor').textContent = i;
  document.getElementById('cabo-verde').style.width = `${pct}%`;
  document.getElementById('cabo-no').style.insetInlineStart = `${pct}%`;
  document.getElementById('cabo').setAttribute('aria-label', t('placar.cabo', { v, i }));
}

function nomeDificuldade(d) {
  const info = app.estado && app.estado.dificuldades[d];
  return info ? info.nome : '?';
}
function tempoDificuldade(d) {
  const info = app.estado && app.estado.dificuldades[d];
  return info ? info.tempo : 0;
}

function sair() {
  if (app.limpeza) { try { app.limpeza(); } catch { /* ok */ } app.limpeza = null; }
  document.body.classList.remove('lado-invasor', 'lado-admin');
  document.querySelectorAll('.nav button').forEach((b) => b.removeAttribute('aria-current'));
  limpar(main);
  window.scrollTo(0, 0);
}

function focarTitulo() {
  const h = main.querySelector('h1, h2');
  if (h) { h.setAttribute('tabindex', '-1'); h.focus({ preventScroll: true }); }
}

// --------------------------------- telas ---------------------------------

function telaInicio() {
  sair();
  const lado = (id, titulo, desc, simbolo) => el('button', {
    class: `lado lado-${id}`, type: 'button', onclick: () => (id === 'admin' ? telaAdmin() : telaModos(id)),
  },
  el('span', { class: 'lado-simbolo' }, icone(simbolo)),
  el('h2', {}, titulo),
  el('p', {}, desc),
  el('span', { class: 'lado-acao' }, t('inicio.escolher')));

  main.append(
    el('div', { class: 'inicio-titulo' },
      el('h1', {}, t('inicio.titulo')),
      el('p', {}, t('inicio.sub'))),
    el('div', { class: 'lados' },
      lado('vitima', t('lado.vitima'), t('lado.vitima.desc'), 'escudo'),
      lado('invasor', t('lado.invasor'), t('lado.invasor.desc'), 'alvo'),
      lado('admin', t('lado.admin'), t('lado.admin.desc'), 'olho')),
    el('p', { class: 'dica-inicio' }, t('inicio.dica', {
      dif: nomeDificuldade(app.estado.dificuldade),
    })),
  );
  focarTitulo();
}

function telaModos(lado) {
  sair();
  if (lado === 'invasor') document.body.classList.add('lado-invasor');
  const dif = app.estado.dificuldade;

  const lista = el('div', { class: 'lista-modos' });
  for (const m of MODOS) {
    const extra = m.semTempo
      ? t('modo.semTempo', { dif: nomeNivel(nivelBot(app.estado)) })
      : t('modo.tempo', { s: tempoDificuldade(dif) });
    lista.append(el('button', { class: 'modo', type: 'button', onclick: () => jogar(m, lado) },
      icone(m.id),
      el('h3', {}, t(`modo.${m.id}`)),
      el('p', {}, t(`modo.${m.id}.${lado}`)),
      el('p', { class: 'modo-tempo' }, extra)));
  }

  main.append(
    el('div', { class: 'cab-tela' },
      el('div', {},
        el('span', { class: 'selo-lado' }, t(`lado.${lado}`)),
        el('h1', {}, t('modos.titulo')),
        el('p', {}, t(`modos.sub.${lado}`))),
      el('button', { class: 'btn', type: 'button', onclick: telaInicio }, t('nav.trocarLado'))),
    lista,
  );
  focarTitulo();
}

function jogar(modo, lado) {
  sair();
  if (lado === 'invasor') document.body.classList.add('lado-invasor');
  const ctx = {
    main,
    lado,
    estado: app.estado,
    usuario: app.usuario,
    registrarPartida: (partida) => {
      placar.registrarPartida(partida, app.usuario);
      atualizarPlacar();
    },
    definirLimpeza: (fn) => { app.limpeza = fn; },
    voltar: () => telaModos(lado),
    jogarDeNovo: () => jogar(modo, lado),
    trocarLado: () => jogar(modo, lado === 'vitima' ? 'invasor' : 'vitima'),
    nomeDificuldade,
    tempoDificuldade,
    // Botoes padrao de fim de partida
    botoesFim: () => el('div', { class: 'acoes' },
      el('button', { class: 'btn btn-principal', type: 'button', onclick: () => jogar(modo, lado) }, t('fim.denovo')),
      el('button', { class: 'btn', type: 'button', onclick: () => jogar(modo, lado === 'vitima' ? 'invasor' : 'vitima') },
        t(lado === 'vitima' ? 'fim.comoInvasor' : 'fim.comoVitima')),
      el('button', { class: 'btn', type: 'button', onclick: () => telaModos(lado) }, t('fim.menu'))),
  };
  modo.modulo.iniciar(ctx).then(focarTitulo).catch((e) => {
    console.error(e);
    mostrarErro(e && e.codigo);
    telaModos(lado);
  });
}

// Modo Administrador: bot x bot, o jogador so assiste (e pode apostar).
// Sem dificuldade: o modulo cuida das proprias telas.
function telaAdmin() {
  sair();
  document.body.classList.add('lado-admin');
  const ctx = {
    main,
    lado: 'admin',
    estado: app.estado,
    usuario: app.usuario,
    registrarPartida: (partida) => {
      placar.registrarPartida(partida, app.usuario);
      atualizarPlacar();
    },
    definirLimpeza: (fn) => { app.limpeza = fn; },
    inicio: telaInicio,
    focarTitulo,
    mostrarErro,
  };
  admin.iniciar(ctx).catch((e) => {
    console.error(e);
    mostrarErro(e && e.codigo);
    telaInicio();
  });
}

function marcarConfig() { document.querySelector('[data-acao="config"]').setAttribute('aria-current', 'page'); }

function telaConfigSocial() {
  sair();
  marcarConfig();
  telaAjustes(main, app.estado, telaConfig);
  focarTitulo();
}

function telaConfig() {
  sair();
  marcarConfig();

  const dif = app.estado.dificuldade;
  const opcoesDif = el('div', { class: 'opcoes-dif', role: 'radiogroup', 'aria-label': t('config.dificuldade') });
  app.estado.dificuldades.forEach((d) => {
    opcoesDif.append(el('button', {
      type: 'button', role: 'radio', class: 'opcao-dif', 'aria-checked': String(d.id === dif),
      onclick: () => {
        app.estado.dificuldade = d.id;
        localStorage.setItem('cracklab.dificuldade', String(d.id));
        telaConfig();
      },
    },
    el('span', { class: 'radio', 'aria-hidden': 'true' }),
    el('span', {}, el('b', {}, d.nome), el('small', {}, t(`dif.desc.${d.id}`))),
    el('span', { class: 'tempo' }, t('dif.tempo', { s: d.tempo }))));
  });

  const idiomas = el('div', { class: 'idiomas', role: 'radiogroup', 'aria-label': t('config.idioma') });
  for (const i of IDIOMAS) {
    idiomas.append(el('button', {
      type: 'button', role: 'radio', class: 'idioma', lang: i.codigo, 'aria-checked': String(i.codigo === idiomaAtual()),
      dir: i.rtl ? 'rtl' : 'ltr',
      onclick: async () => {
        await trocarIdioma(i.codigo);
        telaConfig();
      },
    }, i.nome));
  }

  const nome = el('input', { type: 'text', id: 'nome-jogador', maxlength: '40', value: app.usuario, autocomplete: 'nickname' });
  nome.addEventListener('change', () => {
    app.usuario = nome.value.trim();
    localStorage.setItem('cracklab.usuario', app.usuario);
  });

  main.append(
    el('div', { class: 'cab-tela' }, el('div', {}, el('h1', {}, t('config.titulo')))),
    el('div', { class: 'config' },
      el('div', {},
        el('section', { class: 'bloco' },
          el('h2', {}, t('config.dificuldade')),
          el('p', { class: 'texto-2' }, t('config.dificuldade.ajuda')),
          opcoesDif),
        blocoAjustes(app.estado, telaConfigSocial)),
      el('div', {},
        el('section', { class: 'bloco' },
          el('h2', {}, t('config.idioma')),
          idiomas),
        el('section', { class: 'bloco' },
          el('h2', {}, t('config.jogador')),
          el('div', { class: 'campo' },
            el('label', { for: 'nome-jogador' }, t('config.nome')),
            nome),
          el('p', { class: 'nota' }, t('config.nome.ajuda'))))),
  );
  focarTitulo();
}

function telaPlacar() {
  sair();
  document.querySelector('[data-acao="placar"]').setAttribute('aria-current', 'page');
  const p = placar.resumo();
  const partidas = placar.ultimas(30);
  atualizarPlacar(p);
  const total = p.vitorias + p.derrotas;
  const taxa = total ? Math.round((p.vitorias / total) * 100) : 0;

  const seq = p.sequenciaAtual > 0
    ? t('placar.seqVitorias', { n: p.sequenciaAtual })
    : p.sequenciaAtual < 0 ? t('placar.seqDerrotas', { n: -p.sequenciaAtual }) : '—';

  const numeros = el('div', { class: 'placar-num' },
    el('div', {}, el('b', {}, `${p.vitorias} / ${p.derrotas}`), el('span', {}, t('placar.campanha'))),
    el('div', {}, el('b', {}, `${taxa}%`), el('span', {}, t('placar.taxa'))),
    el('div', {}, el('b', {}, seq), el('span', {}, t('placar.seqAtual'))),
    el('div', {}, el('b', {}, String(p.melhorSequencia)), el('span', {}, t('placar.melhorSeq'))));

  let corpo;
  if (!partidas.length) {
    corpo = el('p', { class: 'texto-2' }, t('placar.vazio'));
  } else {
    const fmtData = new Intl.DateTimeFormat(idiomaAtual(), { dateStyle: 'short', timeStyle: 'short' });
    corpo = el('table', { class: 'tabela' },
      el('thead', {}, el('tr', {},
        el('th', {}, t('placar.col.data')), el('th', {}, t('placar.col.lado')), el('th', {}, t('placar.col.ataque')),
        el('th', {}, t('placar.col.dif')), el('th', {}, t('placar.col.jogador')), el('th', {}, t('placar.col.resultado')))),
      el('tbody', {}, partidas.map((m) => el('tr', {},
        el('td', {}, fmtData.format(new Date(m.quando * 1000))),
        el('td', {}, el('span', { class: `tag-lado ${TAG_LADO[m.modo]}` }, t(LADO_DO_MODO[m.modo]))),
        el('td', {}, (m.modo === 2 ? m.ataques : [m.ataque]).map((a) => t(`modo.${NOMES_ATAQUE[a] || 'fb'}`)).join(' + ')),
        el('td', {}, m.modo === 2 ? '—' : nomeDificuldade(m.dificuldade)),
        el('td', {}, m.usuario),
        m.venceu === null
          ? el('td', { class: 'n' }, t('placar.semAposta'))
          : el('td', { class: m.venceu ? 'v' : 'd' }, t(m.venceu ? 'placar.vitoria' : 'placar.derrota'))))));
  }

  main.append(
    el('div', { class: 'cab-tela' }, el('div', {}, el('h1', {}, t('placar.titulo')))),
    numeros,
    el('section', { class: 'bloco' }, el('h2', {}, t('placar.ultimas')), corpo),
  );
  focarTitulo();
}

async function trocarIdioma(codigo) {
  await carregarIdioma(codigo);
  localStorage.setItem('cracklab.idioma', codigo);
  aplicarTextos();
  document.title = t('app.tituloPagina');
  atualizarPlacar();
}

// ------------------------------- inicializacao -------------------------------

document.querySelector('[data-acao="inicio"]').addEventListener('click', telaInicio);
document.querySelector('[data-acao="config"]').addEventListener('click', telaConfig);
document.querySelector('[data-acao="placar"]').addEventListener('click', telaPlacar);

// Quando hospedado, o servidor em C pode estar "dormindo" (planos
// gratuitos desligam apos um tempo sem uso) e leva ate ~1 minuto para
// acordar. Enquanto isso, tenta de novo e avisa o jogador.
const ESPERA_MAX_MS = 120000;
const INTERVALO_MS = 4000;

async function buscarEstado() {
  const inicio = Date.now();
  let aviso = null;
  while (true) {
    try {
      return await api.get('/api/estado');
    } catch {
      if (Date.now() - inicio > ESPERA_MAX_MS) throw new Error('sem_servidor');
      if (!aviso) {
        aviso = el('div', { class: 'bloco', role: 'status' }, el('p', {}, t('erro.acordando')));
        main.append(aviso);
      }
      await new Promise((r) => setTimeout(r, INTERVALO_MS));
    }
  }
}

async function iniciar() {
  app.iniciando = true;
  await carregarIdioma(localStorage.getItem('cracklab.idioma') || 'pt-BR').catch(() => {});
  aplicarTextos();
  atualizarPlacar();
  let estado;
  try {
    estado = await buscarEstado();
  } catch {
    limpar(main);
    main.append(el('div', { class: 'bloco' }, el('h1', {}, t('erro.titulo')), el('p', {}, t('erro.servidor'))));
    return;
  } finally {
    app.iniciando = false;
  }
  limpar(main);
  const dif = Number(localStorage.getItem('cracklab.dificuldade'));
  if (Number.isInteger(dif) && estado.dificuldades[dif]) estado.dificuldade = dif;
  app.estado = estado;
  await trocarIdioma(localStorage.getItem('cracklab.idioma') || 'pt-BR');
  telaInicio();
}

iniciar();
