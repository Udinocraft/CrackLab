// Cliente da API do back-end em C. Todas as regras e segredos ficam no
// servidor; aqui so enviamos escolhas e recebemos chaves/numeros.

export class ErroApi extends Error {
  constructor(status, codigo) { super(codigo); this.status = status; this.codigo = codigo; }
}

let aoFalhar = () => {};
export function quandoFalhar(fn) { aoFalhar = fn; }

async function pedir(caminho, opcoes) {
  let resp;
  try {
    resp = await fetch(caminho, opcoes);
  } catch (e) {
    aoFalhar('sem_servidor');
    throw new ErroApi(0, 'sem_servidor');
  }
  let dados = null;
  try { dados = await resp.json(); } catch { /* corpo vazio */ }
  if (!resp.ok) throw new ErroApi(resp.status, (dados && dados.erro) || 'erro');
  return dados;
}

export const api = {
  get: (caminho) => pedir(caminho, { method: 'GET', cache: 'no-store' }),
  post: (caminho, corpo = {}) => pedir(caminho, {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify(corpo),
  }),
};
