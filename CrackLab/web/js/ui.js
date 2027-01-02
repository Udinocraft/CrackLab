// Pequenos utilitarios de interface. Texto sempre via textContent
// (nunca innerHTML com dados), para nao abrir brecha de XSS.

export function el(tag, attrs = {}, ...filhos) {
  const e = document.createElement(tag);
  for (const [k, v] of Object.entries(attrs || {})) {
    if (v === null || v === undefined || v === false) continue;
    if (k === 'class') e.className = v;
    else if (k === 'text') e.textContent = v;
    else if (k.startsWith('on') && typeof v === 'function') e.addEventListener(k.slice(2), v);
    else if (k === 'style' && typeof v === 'object') Object.assign(e.style, v);
    else e.setAttribute(k, v === true ? '' : v);
  }
  for (const f of filhos.flat()) {
    if (f === null || f === undefined || f === false) continue;
    e.append(f instanceof Node ? f : document.createTextNode(String(f)));
  }
  return e;
}

export function limpar(no) { while (no.firstChild) no.removeChild(no.firstChild); return no; }

// Botoes em que so um fica marcado. opcoes = [{ valor, classe, dentro: [nos] }]
export function grupoRadio(attrs, opcoes, atual, aoEscolher) {
  const botoes = opcoes.map((o) => el('button', {
    type: 'button', role: 'radio', class: o.classe, 'aria-checked': String(o.valor === atual),
    onclick: () => {
      botoes.forEach((b, i) => b.setAttribute('aria-checked', String(opcoes[i] === o)));
      aoEscolher(o.valor);
    },
  }, o.dentro));
  return el('div', { role: 'radiogroup', ...attrs }, botoes);
}

export const esperar = (ms) => new Promise((r) => setTimeout(r, ms));

export const reduzMovimento = () => window.matchMedia('(prefers-reduced-motion: reduce)').matches;

const SVG_NS = 'http://www.w3.org/2000/svg';
export function svg(tag, attrs = {}, ...filhos) {
  const e = document.createElementNS(SVG_NS, tag);
  for (const [k, v] of Object.entries(attrs)) e.setAttribute(k, v);
  for (const f of filhos.flat()) if (f) e.append(f instanceof Node ? f : document.createTextNode(String(f)));
  return e;
}

// Cronometro visual. aoAcabar() e chamado uma vez quando zera.
export class Relogio {
  constructor(segundos, aoAcabar, rotulo) {
    this.total = segundos;
    this.aoAcabar = aoAcabar;
    this.num = el('span', { class: 'relogio-num', 'aria-hidden': 'true' }, String(segundos));
    this.barra = el('span');
    this.sr = el('span', { class: 'sr', 'aria-live': 'polite' });
    this.no = el('div', { class: 'relogio', role: 'timer', 'aria-label': rotulo || '' },
      this.num, el('div', { class: 'relogio-barra' }, this.barra), this.sr);
    this.id = null;
  }
  iniciar(segundos = this.total) {
    this.parar();
    this.total = segundos;
    this.fim = performance.now() + segundos * 1000;
    this.no.classList.remove('parado', 'critico');
    this.ultimoAnunciado = null;
    const passo = () => {
      const resta = Math.max(0, (this.fim - performance.now()) / 1000);
      const inteiro = Math.ceil(resta);
      this.num.textContent = String(inteiro);
      this.barra.style.transform = `scaleX(${resta / this.total})`;
      this.no.classList.toggle('critico', resta <= Math.min(5, this.total * 0.3));
      if (inteiro !== this.ultimoAnunciado && (inteiro === 10 || inteiro === 5 || inteiro <= 3)) {
        this.sr.textContent = String(inteiro);
        this.ultimoAnunciado = inteiro;
      }
      if (resta <= 0) { this.parar(); this.aoAcabar && this.aoAcabar(); return; }
      this.id = requestAnimationFrame(passo);
    };
    this.id = requestAnimationFrame(passo);
  }
  parar() {
    if (this.id) cancelAnimationFrame(this.id);
    this.id = null;
    this.no.classList.add('parado');
  }
  restante() { return Math.max(0, (this.fim - performance.now()) / 1000); }
}

// Icones dos modos (desenhados aqui para nao depender de nada externo)
export function icone(nome) {
  const a = { viewBox: '0 0 48 48', fill: 'none', stroke: 'currentColor', 'stroke-width': '3', 'stroke-linecap': 'round', 'stroke-linejoin': 'round', 'aria-hidden': 'true' };
  const formas = {
    fb: [svg('rect', { x: 9, y: 21, width: 30, height: 21, rx: 4 }), svg('path', { d: 'M15 21v-6a9 9 0 0 1 18 0v6' }), svg('path', { d: 'M24 29v6' })],
    sqli: [svg('ellipse', { cx: 24, cy: 11, rx: 14, ry: 5 }), svg('path', { d: 'M10 11v26c0 3 6 5 14 5s14-2 14-5V11' }), svg('path', { d: 'M10 24c0 3 6 5 14 5s14-2 14-5' })],
    dos: [svg('path', { d: 'M6 38h36' }), svg('path', { d: 'M10 38V26M18 38V16M26 38V22M34 38V8' }), svg('path', { d: 'M8 12l8 4 10-8 14 10' })],
    se: [svg('rect', { x: 14, y: 5, width: 20, height: 38, rx: 4 }), svg('path', { d: 'M21 37h6' }), svg('path', { d: 'M5 16c3-4 3-8 0-12M43 16c-3-4-3-8 0-12' })],
    escudo: [svg('path', { d: 'M24 5 9 11v12c0 10 6 17 15 20 9-3 15-10 15-20V11z' }), svg('path', { d: 'M17 24l5 5 9-10' })],
    alvo: [svg('circle', { cx: 24, cy: 24, r: 17 }), svg('circle', { cx: 24, cy: 24, r: 9 }), svg('path', { d: 'M24 2v10M24 36v10M2 24h10M36 24h10' })],
    olho: [svg('path', { d: 'M3 24s8-13 21-13 21 13 21 13-8 13-21 13S3 24 3 24z' }), svg('circle', { cx: 24, cy: 24, r: 6 })],
  };
  return svg('svg', a, formas[nome] || []);
}
