// Idiomas do CrackLab. Cada arquivo em i18n/ e um JSON plano chave -> texto.
// Um arquivo pode declarar "_base" (ex.: pt-PT usa pt-BR como base) e so
// sobrescrever o que muda. Tudo que faltar cai no ingles (en-US).

export const IDIOMAS = [
  { codigo: 'pt-BR', nome: 'Português (Brasil)' },
  { codigo: 'pt-PT', nome: 'Português (Portugal)' },
  { codigo: 'en-US', nome: 'English (US)' },
  { codigo: 'en-GB', nome: 'English (UK)' },
  { codigo: 'es', nome: 'Español (España)' },
  { codigo: 'es-419', nome: 'Español (Latinoamérica)' },
  { codigo: 'zh', nome: '中文 (普通话)' },
  { codigo: 'fr', nome: 'Français' },
  { codigo: 'it', nome: 'Italiano' },
  { codigo: 'de', nome: 'Deutsch' },
  { codigo: 'ja', nome: '日本語' },
  { codigo: 'ko', nome: '한국어' },
  { codigo: 'ru', nome: 'Русский' },
  { codigo: 'nl', nome: 'Nederlands' },
  { codigo: 'sv', nome: 'Svenska' },
  { codigo: 'ar', nome: 'العربية', rtl: true },
];

let dicionario = {};
let atual = 'pt-BR';
const cache = new Map();

async function baixar(codigo) {
  if (cache.has(codigo)) return cache.get(codigo);
  const resp = await fetch(`i18n/${codigo}.json`, { cache: 'no-cache' });
  if (!resp.ok) throw new Error(`idioma ${codigo}`);
  const json = await resp.json();
  cache.set(codigo, json);
  return json;
}

export async function carregarIdioma(codigo) {
  if (!IDIOMAS.some((i) => i.codigo === codigo)) codigo = 'pt-BR';
  const cadeia = [];
  let c = codigo;
  while (c && !cadeia.includes(c)) {
    const json = await baixar(c);
    cadeia.push(c);
    c = json._base;
  }
  const base = cadeia.includes('en-US') ? {} : await baixar('en-US');
  dicionario = Object.assign({}, base);
  for (const cod of cadeia.slice().reverse()) Object.assign(dicionario, cache.get(cod));
  atual = codigo;

  const info = IDIOMAS.find((i) => i.codigo === codigo);
  document.documentElement.lang = codigo.split('-')[0] === 'zh' ? 'zh' : codigo;
  document.documentElement.dir = info && info.rtl ? 'rtl' : 'ltr';
  return codigo;
}

export function idiomaAtual() { return atual; }

// As falas da engenharia social tem codigos neutros ("se.c.1a2b3c4d"), para
// a chave nao dizer quem e o impostor. Um servidor anterior a essa mudanca
// ainda manda a chave interna ("se.v.imp..."): o codigo e o FNV-1a dela.
function codigoDaFala(chave) {
  let h = 0x811c9dc5;
  for (let i = 0; i < chave.length; i++) h = Math.imul(h ^ chave.charCodeAt(i), 0x01000193) >>> 0;
  return `se.c.${h.toString(16).padStart(8, '0')}`;
}

// t('chave', {n: 3}) -> substitui {n}
// "{g:atenta|atento}" concorda com a pessoa da frase: feminino, ou
// masculino com {g: 'm'}
export function t(chave, params) {
  let s = dicionario[chave] ?? dicionario[codigoDaFala(chave)] ?? chave;
  s = s.replace(/\{g:([^|}]*)\|([^}]*)\}/g, (_, f, m) => (params && params.g === 'm' ? m : f));
  if (params) s = s.replace(/\{(\w+)\}/g, (m, k) => (params[k] !== undefined ? params[k] : m));
  return s;
}

export function existe(chave) { return dicionario[chave] !== undefined; }

export function aplicarTextos(raiz = document) {
  raiz.querySelectorAll('[data-t]').forEach((el) => { el.textContent = t(el.dataset.t); });
}

// ------------------------------ numeros ------------------------------

const SOBRESCRITO = { '-': '⁻', 0: '⁰', 1: '¹', 2: '²', 3: '³', 4: '⁴', 5: '⁵', 6: '⁶', 7: '⁷', 8: '⁸', 9: '⁹' };

export function fmtNum(n, casas = 0) {
  return new Intl.NumberFormat(atual, { maximumFractionDigits: casas, minimumFractionDigits: 0 }).format(n);
}

// Numero gigante a partir do log10: "≈ 4,7 × 10²³"
export function fmtPotencia(log10) {
  if (!isFinite(log10)) return '∞';
  if (log10 < 6) return fmtNum(Math.round(Math.pow(10, log10)));
  const exp = Math.floor(log10);
  const mant = Math.pow(10, log10 - exp);
  const e = String(exp).split('').map((c) => SOBRESCRITO[c]).join('');
  return `≈ ${fmtNum(mant, 1)} × 10${e}`;
}

export function fmtTempo(seg, aprox = true) {
  if (!isFinite(seg) || seg >= 1e299) return t('tempo.eterno');
  const MIN = 60, H = 3600, D = 86400, ANO = 365.25 * D;
  if (seg < 1) return t('tempo.menos1s');
  let txt;
  if (seg < MIN) txt = t('tempo.s', { n: fmtNum(seg, 0) });
  else if (seg < H) txt = t('tempo.min', { n: fmtNum(seg / MIN, 1) });
  else if (seg < D) txt = t('tempo.h', { n: fmtNum(seg / H, 1) });
  else if (seg < ANO) txt = t('tempo.d', { n: fmtNum(seg / D, 1) });
  else {
    const anos = seg / ANO;
    if (anos >= 1e6) return t('tempo.anos', { n: fmtPotencia(Math.log10(anos)) }); // ja traz "≈"
    txt = t('tempo.anos', { n: fmtNum(anos, anos < 10 ? 1 : 0) });
  }
  return aprox ? t('tempo.aprox', { t: txt }) : txt;
}
