// Placar do jogador, guardado no navegador (localStorage).
// O servidor so diz como a partida terminou; cada jogador tem o seu
// proprio placar, mesmo quando o CrackLab esta hospedado na internet.

const CHAVE = 'cracklab.partidas';
const MAX = 200;

function ler() {
  try {
    const lista = JSON.parse(localStorage.getItem(CHAVE) || '[]');
    return Array.isArray(lista) ? lista.filter((p) => p && typeof p === 'object').map(normalizar) : [];
  } catch {
    return [];
  }
}

function gravar(lista) {
  try { localStorage.setItem(CHAVE, JSON.stringify(lista.slice(-MAX))); } catch { /* armazenamento cheio ou bloqueado */ }
}

// Modos: 0 vitima, 1 invasor, 2 administrador (bot x bot). No modo 2
// "venceu" e se a aposta deu certo, ou null sem aposta.
const ADMIN = 2;

// Entradas antigas (sem aposta/ataques) continuam valendo.
function normalizar(p) {
  const modo = p.modo === 1 || p.modo === ADMIN ? p.modo : 0;
  const ataque = Number(p.ataque) || 0;
  const n = {
    quando: Number(p.quando) || 0,
    modo,
    ataque,
    dificuldade: Number(p.dificuldade) || 0,
    venceu: modo === ADMIN && (p.venceu === null || p.venceu === undefined) ? null : !!p.venceu,
    ataqueVenceu: !!p.ataqueVenceu,
    usuario: String(p.usuario || '-').slice(0, 40),
  };
  if (modo === ADMIN) {
    const lista = Array.isArray(p.ataques) ? p.ataques.map(Number).filter((a) => a >= 0 && a <= 3).slice(0, 2) : [];
    n.ataques = lista.length ? lista : [ataque];
    n.aposta = [0, 1].includes(p.aposta) ? p.aposta : -1;
    n.dificuldade = -1;
  }
  return n;
}

// partida: { quando, modo, ataque, dificuldade, venceu, ataqueVenceu, usuario
// [, ataques, aposta] } vinda do servidor; o nome usado na partida tem
// preferencia sobre o nome salvo no navegador.
export function registrarPartida(partida, usuario) {
  if (!partida) return;
  const lista = ler();
  lista.push(normalizar({
    ...partida,
    quando: Number(partida.quando) || Math.floor(Date.now() / 1000),
    usuario: (partida.usuario && partida.usuario !== '-' ? partida.usuario : usuario) || '-',
  }));
  gravar(lista);
}

// O cabo de guerra Vitima x Invasor ignora o modo Administrador; vitorias,
// derrotas e sequencias contam so partidas com resultado para o jogador.
export function resumo() {
  const todas = ler();
  const r = { pontosVitima: 0, pontosInvasor: 0, vitorias: 0, derrotas: 0, sequenciaAtual: 0, melhorSequencia: 0, total: todas.length };
  for (const p of todas) {
    if (p.modo === ADMIN) continue;
    if (p.ataqueVenceu) r.pontosInvasor++; else r.pontosVitima++;
  }
  const lista = todas.filter((p) => p.venceu !== null);
  let corrente = 0;
  for (const p of lista) {
    if (p.venceu) {
      r.vitorias++;
      corrente++;
      r.melhorSequencia = Math.max(r.melhorSequencia, corrente);
    } else {
      r.derrotas++;
      corrente = 0;
    }
  }
  if (lista.length) {
    const ultima = lista[lista.length - 1].venceu;
    let n = 0;
    for (let i = lista.length - 1; i >= 0 && lista[i].venceu === ultima; i--) n++;
    r.sequenciaAtual = ultima ? n : -n;
  }
  return r;
}

// Mais recentes primeiro
export function ultimas(max = 30) {
  return ler().slice(-max).reverse();
}
