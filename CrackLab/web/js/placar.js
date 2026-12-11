// Placar do jogador, guardado no navegador (localStorage).
// O servidor so diz como a partida terminou; cada jogador tem o seu
// proprio placar, mesmo quando o CrackLab esta hospedado na internet.

const CHAVE = 'cracklab.partidas';
const MAX = 200;

function ler() {
  try {
    const lista = JSON.parse(localStorage.getItem(CHAVE) || '[]');
    return Array.isArray(lista) ? lista.filter((p) => p && typeof p === 'object') : [];
  } catch {
    return [];
  }
}

function gravar(lista) {
  try { localStorage.setItem(CHAVE, JSON.stringify(lista.slice(-MAX))); } catch { /* armazenamento cheio ou bloqueado */ }
}

// partida: { quando, modo, ataque, dificuldade, venceu, ataqueVenceu, usuario } vinda do servidor;
// o nome usado na partida tem preferencia sobre o nome salvo no navegador.
export function registrarPartida(partida, usuario) {
  if (!partida) return;
  const lista = ler();
  lista.push({
    quando: Number(partida.quando) || Math.floor(Date.now() / 1000),
    modo: partida.modo === 1 ? 1 : 0,
    ataque: Number(partida.ataque) || 0,
    dificuldade: Number(partida.dificuldade) || 0,
    venceu: !!partida.venceu,
    ataqueVenceu: !!partida.ataqueVenceu,
    usuario: String((partida.usuario && partida.usuario !== '-' ? partida.usuario : usuario) || '-').slice(0, 40),
  });
  gravar(lista);
}

export function resumo() {
  const lista = ler();
  const r = { pontosVitima: 0, pontosInvasor: 0, vitorias: 0, derrotas: 0, sequenciaAtual: 0, melhorSequencia: 0, total: lista.length };
  let corrente = 0;
  for (const p of lista) {
    if (p.ataqueVenceu) r.pontosInvasor++; else r.pontosVitima++;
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
