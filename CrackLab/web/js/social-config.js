// Ajustes do modo Engenharia Social: quantos contatos, a inteligencia e o
// dialogo dos bots. Ficam salvos neste navegador e vao no pedido que
// comeca cada partida; quem aplica e o servidor (ajustes_social em Api.c).

import { t } from './i18n.js';
import { el, limpar, grupoRadio } from './ui.js';

const CHAVE = 'cracklab.social';
// contatos 0 = o numero da dificuldade; inteligencia -1 = a da dificuldade
const PADRAO = { contatos: 0, inteligencia: -1, dialogo: 1 };

function ler(estado) {
  let salvo = null;
  try { salvo = JSON.parse(localStorage.getItem(CHAVE)); } catch { /* fica o padrao */ }
  const { contatosMin, contatosMax } = estado.social;
  const valido = (nome, de, ate) => {
    const v = salvo && salvo[nome];
    return Number.isInteger(v) && v >= de && v <= ate ? v : PADRAO[nome];
  };
  return {
    contatos: valido('contatos', contatosMin, contatosMax),
    inteligencia: valido('inteligencia', 0, 3),
    dialogo: valido('dialogo', 0, 2),
  };
}

function gravar(ajustes) { localStorage.setItem(CHAVE, JSON.stringify(ajustes)); }

// Um servidor anterior a estes ajustes nao manda "social" e joga sem eles.
const temAjustes = (estado) => Boolean(estado.social);

export const ajustesDoPedido = (estado) => (temAjustes(estado) ? ler(estado) : {});

const contatosDa = (estado) => estado.dificuldades[estado.dificuldade].contatos;

// Quantos contatos (Vitima) ou alvos possiveis (Invasor) a partida tera.
export const totalContatos = (estado) => ler(estado).contatos || contatosDa(estado);

export const nomeNivel = (n) => t(`config.se.intel.${n}`);

// Nivel do bot na proxima partida.
export function nivelBot(estado) {
  const n = temAjustes(estado) ? ler(estado).inteligencia : -1;
  return n < 0 ? estado.dificuldade : n;
}

// Resumo e botao, para a tela de Configuracoes.
export function blocoAjustes(estado, abrir) {
  if (!temAjustes(estado)) return null;
  const a = ler(estado);
  const linha = (rotulo, valor) => el('div', {}, el('dt', {}, t(rotulo)), el('dd', {}, valor));
  return el('section', { class: 'bloco' },
    el('h2', {}, t('config.se')),
    el('dl', { class: 'resumo' },
      linha('config.se.contatos', a.contatos ? String(a.contatos) : `${contatosDa(estado)} · ${t('config.se.auto')}`),
      linha('config.se.intel', a.inteligencia < 0 ? `${nomeNivel(estado.dificuldade)} · ${t('config.se.intel.auto')}` : nomeNivel(a.inteligencia)),
      linha('config.se.dialogo', t(`config.se.dialogo.${a.dialogo}`))),
    el('button', { class: 'btn', type: 'button', onclick: abrir }, t('config.se.botao')));
}

export function telaAjustes(main, estado, voltar) {
  const { contatosMin, contatosMax } = estado.social;
  const dif = estado.dificuldades[estado.dificuldade].nome;
  const corpo = el('div', {});

  main.append(
    el('div', { class: 'cab-tela' },
      el('div', {}, el('h1', {}, t('config.se.botao')), el('p', {}, t('config.se.ajuda'))),
      el('button', { class: 'btn', type: 'button', onclick: voltar }, t('nav.voltar'))),
    corpo);

  function opcao(valor, rotulo, descricao) {
    return {
      valor, classe: 'opcao-dif',
      dentro: [el('span', { class: 'radio', 'aria-hidden': 'true' }), el('span', {}, el('b', {}, rotulo), el('small', {}, descricao))],
    };
  }

  function desenhar() {
    const a = ler(estado);
    const mudar = (novo) => { Object.assign(a, novo); gravar(a); };

    // ---------- contatos ----------
    const menos = el('button', { class: 'btn btn-pequeno', type: 'button', 'aria-label': t('config.se.menos'), onclick: () => passo(-1) }, '−');
    const mais = el('button', { class: 'btn btn-pequeno', type: 'button', 'aria-label': t('config.se.mais'), onclick: () => passo(1) }, '+');
    const auto = el('button', { class: 'btn btn-pequeno', type: 'button', onclick: () => contatos(a.contatos ? 0 : contatosDa(estado)) }, t('config.se.auto'));
    const numero = el('output', { 'aria-live': 'polite' });
    const nota = el('p', { class: 'nota' });
    const passo = (d) => contatos((a.contatos || contatosDa(estado)) + d);
    function contatos(n) { mudar({ contatos: n }); mostrarContatos(); }
    function mostrarContatos() {
      const n = a.contatos || contatosDa(estado);
      numero.textContent = String(n);
      menos.disabled = n <= contatosMin;
      mais.disabled = n >= contatosMax;
      auto.setAttribute('aria-pressed', String(!a.contatos));
      nota.textContent = a.contatos ? t('config.se.auto.nao') : t('config.se.auto.sim', { dif });
    }
    mostrarContatos();

    limpar(corpo).append(
      el('section', { class: 'bloco' },
        el('h2', {}, t('config.se.contatos')),
        el('p', { class: 'texto-2' }, t('config.se.contatos.ajuda')),
        el('div', { class: 'contatos-ctrl', role: 'group', 'aria-label': t('config.se.contatos') },
          el('span', { class: 'vetor-ctrl' }, menos, numero, mais), auto),
        nota),
      el('div', { class: 'config' },
        el('section', { class: 'bloco' },
          el('h2', {}, t('config.se.intel')),
          grupoRadio({ class: 'opcoes-dif', 'aria-label': t('config.se.intel') }, [
            opcao(-1, t('config.se.intel.auto'), t('config.se.intel.auto.d', { nivel: nomeNivel(estado.dificuldade) })),
            ...[0, 1, 2, 3].map((n) => opcao(n, nomeNivel(n), t(`config.se.intel.${n}.d`))),
          ], a.inteligencia, (inteligencia) => mudar({ inteligencia }))),
        el('section', { class: 'bloco' },
          el('h2', {}, t('config.se.dialogo')),
          grupoRadio({ class: 'opcoes-dif', 'aria-label': t('config.se.dialogo') },
            [0, 1, 2].map((n) => opcao(n, t(`config.se.dialogo.${n}`), t(`config.se.dialogo.${n}.d`))),
            a.dialogo, (dialogo) => mudar({ dialogo })))),
      el('div', { class: 'acoes' },
        el('button', { class: 'btn', type: 'button', onclick: () => { gravar(PADRAO); desenhar(); } }, t('config.se.padrao'))));
  }

  desenhar();
}
