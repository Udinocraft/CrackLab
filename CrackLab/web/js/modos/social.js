// Modo Engenharia Social. Sem cronometro: a dificuldade muda os contatos,
// as chances e o nivel dos bots. O back-end (EngSocial.c) decide quem e o
// impostor, o efeito de cada opcao e as respostas; aqui so mostramos.

import { api } from '../api.js';
import { t, fmtNum } from '../i18n.js';
import { el, limpar, esperar, grupoRadio, reduzMovimento } from '../ui.js';
import { ajustesDoPedido, nivelBot, nomeNivel, totalContatos } from '../social-config.js';

const CORES = {
  mae: '#C2557A', irmao: '#3C7DD9', amiga: '#E08A1E', suporte: '#6B3FA0', pai: '#2A7C93',
  socia: '#A8479A', cliente: '#C2603A', contador: '#55713B', banco: '#2B55A8', entrega: '#9A6118',
  marina: '#1E9E6A', caio: '#3C7DD9', cida: '#C2557A', beto: '#E08A1E', livia: '#6B3FA0',
  renata: '#B23A41', duda: '#2A7C93', otavio: '#5B6B85', sonia: '#A8479A', hugo: '#55713B',
};
const ALVOS_HOMENS = new Set(['caio', 'beto', 'otavio', 'hugo']);   // para a concordancia dos textos

export function iniciar(ctx) {
  return ctx.lado === 'vitima' ? vitima(ctx) : invasor(ctx);
}

function cabecalho(ctx, titulo, sub) {
  return el('div', { class: 'cab-tela' },
    el('div', {},
      el('span', { class: 'selo-lado' }, `${t(`lado.${ctx.lado}`)} | ${t('modo.se')}`),
      el('h1', {}, titulo),
      el('p', {}, sub)),
    el('button', { class: 'btn', type: 'button', onclick: ctx.voltar }, t('nav.voltar')));
}

function avatar(nome, rotulo) {
  return el('span', { class: 'avatar', style: { background: CORES[nome] || '#55657D' }, 'aria-hidden': 'true' },
    (rotulo || '?').trim().charAt(0).toUpperCase());
}

const pausa = (ms) => (reduzMovimento() ? Promise.resolve() : esperar(ms));

function resultado(venceu, texto) {
  return el('div', { class: `resultado ${venceu ? 'vitoria' : 'derrota'}`, role: 'status' },
    el('h2', {}, t(venceu ? 'fim.vitoria' : 'fim.derrota')), el('p', {}, texto));
}

// ================================ VITIMA ================================

async function vitima(ctx) {
  const { main } = ctx;
  let s = await api.post('/api/se/vitima/iniciar', {
    usuario: ctx.usuario, dificuldade: ctx.estado.dificuldade, ...ajustesDoPedido(ctx.estado),
  });
  const nivel = s.nivel;
  const sessao = s.sessao;
  const conversas = s.contatos.map(() => []);
  const naoLidas = s.contatos.map(() => 0);
  let contatos = s.contatos;
  let aberto = -1;
  let ocupado = false;
  let fim = false;
  let vazou = { info: false, critico: false };

  // Primeira mensagem de cada contato
  contatos.forEach((c, i) => { if (c.mensagem) { conversas[i].push({ tipo: 'deles', texto: t(c.mensagem) }); naoLidas[i] = 1; } });

  // ---------- painel do site ----------
  const codigo = el('dd', { class: 'codigo-2fa' }, formatarCodigo(s.codigo2fa));
  const codigoDica = el('p', { class: 'site-dica' });
  const campoSenha = el('dd', {}, '••••••••••••');
  const campoEmail = el('dd', {}, 'admin@atelie-aurora.example');
  const statusJogo = el('div', { class: 'status-linha' });
  const colunaSite = el('div', {},
    el('div', { class: 'site', 'aria-label': t('se.site.painel') },
      el('div', { class: 'site-topo' },
        el('span', { class: 'site-logo' }, t('se.site.nome')),
        el('span', {}, t('se.site.painel'))),
      el('div', { class: 'site-corpo' },
        el('h3', {}, t('se.site.ola')),
        el('div', { class: 'site-cartoes' },
          el('div', { class: 'site-cartao' }, el('small', {}, t('se.site.pedidos')), el('b', {}, '18')),
          el('div', { class: 'site-cartao' }, el('small', {}, t('se.site.visitas')), el('b', {}, fmtNum(1204))),
          el('div', { class: 'site-cartao' }, el('small', {}, t('se.site.avaliacao')), el('b', {}, fmtNum(4.8, 1)))),
        el('dl', { class: 'site-segredos' },
          el('div', {}, el('dt', {}, t('se.site.email')), campoEmail),
          el('div', {}, el('dt', {}, t('se.site.senha')), campoSenha),
          el('div', {}, el('dt', {}, t('se.site.codigo')), codigo)),
        codigoDica,
        el('p', { class: 'site-dica' }, t('se.site.aviso')))),
    el('section', { class: 'bloco' }, statusJogo,
      el('p', { class: 'texto-2' }, t('se.v.regras'))));

  // ---------- celular ----------
  const telaCel = el('div', { class: 'tela-cel' });
  const celular = el('div', { class: 'celular', 'aria-label': t('se.cel.titulo') }, telaCel);

  main.append(cabecalho(ctx, t('se.v.titulo'), t('se.v.sub')), el('div', { class: 'social' }, colunaSite, celular));

  const timer2fa = setInterval(async () => {
    const r = await api.get(`/api/se/vitima/codigo?sessao=${sessao}`).catch(() => null);
    if (r) { codigo.textContent = formatarCodigo(r.codigo2fa); codigoDica.textContent = t('se.site.codigoDica', { s: r.segundos }); }
  }, 5000);
  codigoDica.textContent = t('se.site.codigoDica', { s: 30 });
  ctx.definirLimpeza(() => clearInterval(timer2fa));

  function formatarCodigo(n) {
    const x = String(n).padStart(6, '0');
    return `${x.slice(0, 3)} ${x.slice(3)}`;
  }

  function nomeContato(c) { return t(`se.contato.${c.nome}`); }

  function desenharStatus() {
    limpar(statusJogo).append(
      el('span', {}, t('se.v.verificacoes'), ' ', el('b', {}, String(s.verificacoes))),
      // o erro que gasta a ultima vida encerra a partida: esse nao e permitido
      el('span', {}, t('se.v.vidas'), ' ', el('b', {}, String(Math.max(0, s.vidas - 1)))),
      el('span', {}, t('se.v.nivel'), ' ', el('b', {}, nomeNivel(nivel))));
  }

  function desenharLista() {
    aberto = -1;
    limpar(telaCel).append(
      el('div', { class: 'cel-topo' }, el('h3', {}, t('se.cel.titulo'))),
      el('ul', { class: 'cel-lista' }, contatos.map((c, i) => {
        const ultima = conversas[i].length ? conversas[i][conversas[i].length - 1].texto : '';
        return el('li', {}, el('button', { type: 'button', onclick: () => abrir(i) },
          avatar(c.nome, nomeContato(c)),
          el('span', {}, el('span', { class: 'cel-nome' }, nomeContato(c)), el('span', { class: 'cel-previa' }, ultima)),
          c.denunciado ? el('span', { class: 'badge bloq' }, '⛔')
            : naoLidas[i] ? el('span', { class: 'badge', 'aria-label': t('se.cel.novas') }, String(naoLidas[i])) : el('span')));
      })));
  }

  function bolhas(i) {
    return conversas[i].map((m) => el('div', { class: `bolha ${m.tipo} ${m.classe || ''}` }, m.texto));
  }

  function abrir(i) {
    aberto = i;
    naoLidas[i] = 0;
    const c = contatos[i];
    const conversa = el('div', { class: 'conversa', 'aria-live': 'polite' }, bolhas(i));
    const opcoes = el('div', { class: 'cel-opcoes' });
    // Enquanto uma resposta esta chegando, as opcoes somem: as da mensagem
    // anterior nao valem mais e as novas ainda nao chegaram.
    if (ocupado) {
      // nada
    } else if (!fim && c.mensagem && !c.denunciado) {
      for (const o of c.opcoes) {
        opcoes.append(el('button', { type: 'button', onclick: () => responder(i, o.slot) }, t(o.chave)));
      }
    } else if (!fim && !c.denunciado) {
      opcoes.append(el('p', { class: 'site-dica' }, t('se.cel.semOpcoes')));
    }
    const acoes = el('div', { class: 'cel-acoes' },
      el('button', { type: 'button', class: 'verif', disabled: ocupado || fim || c.verificado || s.verificacoes <= 0 || c.denunciado ? true : null, onclick: () => verificar(i) },
        t('se.cel.verificar')),
      el('button', { type: 'button', class: 'denun', disabled: ocupado || fim || c.denunciado ? true : null, onclick: () => denunciar(i) },
        t('se.cel.denunciar')));

    limpar(telaCel).append(
      el('div', { class: 'cel-topo' },
        el('button', { class: 'btn-voltar', type: 'button', 'aria-label': t('nav.voltar'), onclick: desenharLista }, '‹'),
        avatar(c.nome, nomeContato(c)),
        el('h3', {}, nomeContato(c))),
      conversa, opcoes, acoes);
    conversa.scrollTop = conversa.scrollHeight;
  }

  function sistema(i, texto, classe) { conversas[i].push({ tipo: 'sistema', texto, classe }); }

  async function mostrarDigitando(i) {
    if (aberto !== i) return;
    const conv = telaCel.querySelector('.conversa');
    if (!conv) return;
    const d = el('div', { class: 'digitando' }, t('se.cel.digitando'));
    conv.append(d);
    conv.scrollTop = conv.scrollHeight;
    await pausa(900);
    d.remove();
  }

  function atualizar(r) {
    s = r;
    contatos = r.contatos;
    if (r.codigo2fa !== undefined) codigo.textContent = formatarCodigo(r.codigo2fa);
    desenharStatus();
  }

  // A acao falhou: destrava a conversa para o jogador tentar de novo.
  function falhou(e) {
    ocupado = false;
    if (aberto >= 0) abrir(aberto);
    throw e;
  }

  async function responder(i, slot) {
    if (ocupado || fim) return;
    ocupado = true;
    const r = await api.post('/api/se/vitima/responder', { sessao, contato: i, slot }).catch(falhou);
    conversas[i].push({ tipo: 'minha', texto: t(r.enviada) });
    abrir(i);
    if (r.efeito === 'vaza_info') { vazou.info = true; campoEmail.classList.add('vazou'); sistema(i, t('se.v.vazouInfo'), 'mal'); }
    if (r.efeito === 'vaza_critico') { vazou.critico = true; campoSenha.classList.add('vazou'); codigo.classList.add('vazou'); sistema(i, t('se.v.vazouCritico'), 'mal'); }
    atualizar(r);
    if (r.resposta) {
      await mostrarDigitando(i);
      conversas[i].push({ tipo: 'deles', texto: t(r.resposta) });
    }
    const depois = contatos[i];
    if (!r.fim && depois.mensagem) {
      await mostrarDigitando(i);
      conversas[i].push({ tipo: 'deles', texto: t(depois.mensagem) });
    }
    ocupado = false;
    if (aberto !== i) naoLidas[i]++;
    if (aberto >= 0) abrir(aberto); else desenharLista();
    if (r.fim) terminar(r);
  }

  async function verificar(i) {
    if (ocupado || fim) return;
    ocupado = true;
    const r = await api.post('/api/se/vitima/verificar', { sessao, contato: i }).catch(falhou);
    atualizar(r);
    sistema(i, t(r.verificacao === 'impostor' ? 'se.v.verifImpostor' : 'se.v.verifVerdadeiro'), r.verificacao === 'impostor' ? 'mal' : 'ok');
    ocupado = false;
    abrir(i);
  }

  async function denunciar(i) {
    if (ocupado || fim) return;
    ocupado = true;
    const r = await api.post('/api/se/vitima/denunciar', { sessao, contato: i }).catch(falhou);
    atualizar(r);
    sistema(i, t(r.acertou ? 'se.v.denunciaCerta' : 'se.v.denunciaErrada'), r.acertou ? 'ok' : 'mal');
    ocupado = false;
    abrir(i);
    if (r.fim) terminar(r);
  }

  function terminar(r) {
    fim = true;
    clearInterval(timer2fa);
    ctx.registrarPartida(r.partida);
    const imp = contatos[r.impostor];
    const texto = t(`se.v.fim.${r.motivo}`, { c: nomeContato(imp) });
    colunaSite.prepend(resultado(r.venceu, texto),
      el('section', { class: 'bloco' },
        el('h3', {}, t('se.v.pistas.titulo')),
        el('p', { class: 'texto-2' }, t(`se.v.pistas.${imp.nome}`)),
        el('h3', {}, t('se.dicas.titulo')),
        el('ul', { class: 'dicas' }, ['se.dica1', 'se.dica2', 'se.dica3', 'se.dica4'].map((k) => el('li', {}, t(k))))),
      ctx.botoesFim());
    if (aberto >= 0) abrir(aberto); else desenharLista();
    window.scrollTo({ top: 0, behavior: reduzMovimento() ? 'auto' : 'smooth' });
  }

  desenharStatus();
  desenharLista();
}

// ================================ INVASOR ================================

// Nome do alvo e concordancia, para os textos com {alvo} e {g:...|...}
const pessoa = (nome) => ({ alvo: t(`se.a.${nome}`), g: ALVOS_HOMENS.has(nome) ? 'm' : 'f' });

// Quem pode ser atacado, do mais dificil ao mais facil de enganar.
// 'indice' e o numero do alvo no servidor.
function alvosPossiveis(estado) {
  return estado.social.alvos.slice(0, totalContatos(estado))
    .map((a, indice) => ({ ...a, indice }))
    .sort((a, b) => b.resistencia - a.resistencia);
}

function ficha({ nome, resistencia }) {
  const rotulo = t(`se.a.${nome}`);
  return [avatar(nome, rotulo),
    el('span', {}, el('b', {}, rotulo), el('small', {}, t(`se.a.${nome}.d`))),
    el('span', { class: 'resistencia' }, t(`se.i.resist.${Math.ceil(resistencia / 20) - 1}`),
      el('span', { class: 'medidor', 'aria-hidden': 'true' }, el('span', { style: { width: `${resistencia}%` } })))];
}

// Escolha do disfarce e do alvo. Em Hard e Ultra Hard o servidor sorteia
// o alvo: aqui so mostramos o sorteio e, abaixo, quem e mais dificil de enganar.
async function invasor(ctx) {
  const { main, estado } = ctx;
  const alvos = estado.social ? alvosPossiveis(estado) : [];   // servidor anterior: so a Marina
  const sorteia = alvos.length > 0 && estado.dificuldades[estado.dificuldade].sorteiaAlvo;
  let persona = 0;
  let alvo = 0;
  let saiu = false;
  ctx.definirLimpeza(() => { saiu = true; });

  const disfarces = grupoRadio({ class: 'personas', 'aria-label': t('se.i.escolha') }, ['primo', 'suporte', 'colega'].map((p, i) => ({
    valor: i,
    classe: 'persona',
    dentro: [avatar(p === 'suporte' ? 'suporte' : p === 'primo' ? 'irmao' : 'amiga', t(`se.p.${p}`)),
      el('h3', {}, t(`se.p.${p}`)),
      el('p', {}, t(`se.p.${p}.d`))],
  })), persona, (i) => { persona = i; });

  const iniciarPartida = () => api.post('/api/se/invasor/iniciar', {
    usuario: ctx.usuario, dificuldade: estado.dificuldade, persona, alvo, ...ajustesDoPedido(estado),
  });
  const botao = el('button', { class: 'btn btn-principal', type: 'button' }, t(sorteia ? 'se.i.sorteio.botao' : 'se.i.comecar'));

  main.append(cabecalho(ctx, t('se.i.titulo'), t('se.i.sub')),
    el('section', { class: 'bloco' },
      el('p', {}, t('se.i.regras', { nivel: nomeNivel(nivelBot(estado)) })),
      el('h2', {}, t('se.i.escolha')),
      disfarces));

  if (sorteia) {
    main.append(...blocosSorteio());
  } else {
    botao.onclick = async () => {
      botao.disabled = true;
      const s0 = await iniciarPartida().catch((e) => { botao.disabled = false; throw e; });
      if (!saiu) conversar(ctx, s0);
    };
    main.append(el('section', { class: 'bloco' },
      alvos.length > 0 && [
        el('h2', {}, t('se.i.alvo.escolha')),
        el('p', { class: 'texto-2' }, t('se.i.alvo.ajuda')),
        grupoRadio({ class: 'opcoes-dif', 'aria-label': t('se.i.alvo.escolha') },
          alvos.map((a) => ({ valor: a.indice, classe: 'opcao-dif alvo', dentro: ficha(a) })), alvo, (i) => { alvo = i; })],
      el('div', { class: 'acoes' }, botao)));
  }
  main.append(el('p', { class: 'nota' }, t('se.i.nota')));

  function blocosSorteio() {
    const roleta = el('div', { class: 'roleta', 'aria-hidden': 'true' }, avatar('', '?'), el('b', {}, '?'));
    const aviso = el('p', { class: 'texto-2', role: 'status' },
      t('se.i.sorteio.ajuda', { dif: ctx.nomeDificuldade(estado.dificuldade), n: alvos.length }));
    const lugares = new Map(alvos.map((a) => [a.nome, el('li', { class: 'opcao-dif alvo' }, ficha(a))]));
    const mostrar = (nome) => limpar(roleta).append(avatar(nome, t(`se.a.${nome}`)), el('b', {}, t(`se.a.${nome}`)));

    botao.onclick = async () => {
      const travar = (sim) => [botao, ...disfarces.children].forEach((b) => { b.disabled = sim; });
      travar(true);
      const s0 = await iniciarPartida().catch((e) => { travar(false); throw e; });
      if (saiu) return;
      aviso.textContent = t('se.i.sorteio.girando');
      if (!reduzMovimento()) {
        for (let i = 0, ms = 60; ms < 320; i++, ms *= 1.1) {
          mostrar(alvos[i % alvos.length].nome);
          await esperar(ms);
          if (saiu) return;
        }
      }
      mostrar(s0.alvo);
      roleta.classList.add('saiu');
      lugares.get(s0.alvo).setAttribute('aria-current', 'true');
      limpar(aviso).append(t('se.i.sorteio.saiu', pessoa(s0.alvo)), el('br'), t(`se.a.${s0.alvo}.d`));
      botao.textContent = t('se.i.comecar');
      botao.onclick = () => conversar(ctx, s0);
      botao.disabled = false;
      botao.focus();
    };

    return [
      el('section', { class: 'bloco bloco-destaque' },
        el('h2', {}, t('se.i.sorteio')), aviso, roleta, el('div', { class: 'acoes' }, botao)),
      el('section', { class: 'bloco' },
        el('h2', {}, t('se.i.ranking')),
        el('p', { class: 'texto-2' }, t('se.i.ranking.ajuda')),
        el('ol', { class: 'opcoes-dif ranking' }, [...lugares.values()])),
    ];
  }
}

function conversar(ctx, s0) {
  const { main } = ctx;
  const persona = s0.persona;
  const nomeAlvo = s0.alvo || 'marina';
  const quem = pessoa(nomeAlvo);
  let s = s0;
  let ocupado = false;
  const mensagens = [];

  const medidor = el('span', { style: { width: '0%' } });
  const rotuloSusp = el('p', { class: 'texto-2', 'aria-live': 'polite' });
  const coluna = el('div', {},
    el('section', { class: 'bloco bloco-destaque' },
      el('h3', {}, t('se.i.disfarce', { p: t(`se.p.${persona}`) })),
      el('p', { class: 'texto-2' }, t(`se.p.${persona}.d`)),
      el('h3', {}, t('se.i.alvo.atual', quem)),
      el('p', { class: 'texto-2' }, t(`se.a.${nomeAlvo}.d`)),
      el('div', { class: 'suspeita' },
        el('div', { class: 'rotulo' }, t('se.i.suspeita')),
        el('div', { class: 'medidor' }, medidor),
        rotuloSusp),
      el('p', { class: 'texto-2' }, t('se.i.objetivo'))),
    el('section', { class: 'bloco' }, el('h3', {}, t('se.i.dica.titulo')),
      el('ul', { class: 'dicas' }, ['se.i.dica1', 'se.i.dica2', 'se.i.dica3'].map((k) => el('li', {}, t(k))))));

  const telaCel = el('div', { class: 'tela-cel' });
  const celular = el('div', { class: 'celular' }, telaCel);
  limpar(main).append(cabecalho(ctx, t('se.i.titulo'), t('se.i.sub')), el('div', { class: 'social' }, coluna, celular));

  function desenharSuspeita() {
    const v = Math.min(100, s.suspeita);
    medidor.style.width = `${Math.max(2, v)}%`;
    rotuloSusp.textContent = t(`se.i.susp.${v < 25 ? 0 : v < 45 ? 1 : v < 75 ? 2 : 3}`, quem);
  }

  function desenharCelular() {
    const conversa = el('div', { class: 'conversa', 'aria-live': 'polite' },
      mensagens.length ? mensagens.map((m) => el('div', { class: `bolha ${m.tipo} ${m.classe || ''}` }, m.texto))
        : el('div', { class: 'bolha sistema' }, t('se.i.comece')));
    const opcoes = el('div', { class: 'cel-opcoes' });
    if (!s.fim && s.opcoes) for (const o of s.opcoes) opcoes.append(el('button', { type: 'button', onclick: () => enviar(o.slot) }, t(o.chave, quem)));
    limpar(telaCel).append(
      el('div', { class: 'cel-topo' }, avatar(nomeAlvo, quem.alvo), el('h3', {}, quem.alvo)),
      conversa, opcoes);
    conversa.scrollTop = conversa.scrollHeight;
  }

  async function enviar(slot) {
    if (ocupado || s.fim) return;
    ocupado = true;
    const r = await api.post('/api/se/invasor/responder', { sessao: s0.sessao, slot })
      .catch((e) => { ocupado = false; throw e; });
    mensagens.push({ tipo: 'minha', texto: t(r.enviada, quem) });
    s = Object.assign({}, s, { opcoes: null });
    desenharCelular();
    const conv = telaCel.querySelector('.conversa');
    const dig = el('div', { class: 'digitando' }, t('se.cel.digitando'));
    conv.append(dig);
    conv.scrollTop = conv.scrollHeight;
    await pausa(1000);
    s = r;
    const resposta = t(r.resposta, quem);
    mensagens.push(r.fim ? { tipo: 'sistema', texto: resposta, classe: r.venceu ? 'ok' : 'mal' } : { tipo: 'deles', texto: resposta });
    desenharSuspeita();
    desenharCelular();
    ocupado = false;
    if (r.fim) terminar(r);
  }

  function terminar(r) {
    ctx.registrarPartida(r.partida);
    const sinais = r.sinais || [];
    coluna.prepend(resultado(r.venceu, t(`se.i.fim.texto.${r.motivo}`, quem)),
      el('section', { class: 'bloco' },
        el('h3', {}, t('se.i.sinais.titulo')),
        sinais.length
          ? el('ul', { class: 'sinais' }, sinais.map((x) => el('li', {}, el('b', {}, t(`se.sinal.${x}`)), el('span', {}, t(`se.sinal.${x}.d`)))))
          : el('p', { class: 'texto-2' }, t('se.i.sinais.nenhum')),
        el('p', { class: 'nota' }, t('se.i.licao'))),
      ctx.botoesFim());
    window.scrollTo({ top: 0, behavior: reduzMovimento() ? 'auto' : 'smooth' });
  }

  desenharSuspeita();
  desenharCelular();
  window.scrollTo(0, 0);
}
