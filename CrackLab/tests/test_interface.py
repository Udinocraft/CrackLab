"""Interface: textos completos em todos os idiomas e respostas antigas da API.

As partes que rodam o JavaScript de web/js precisam do Node (22 ou mais
novo); sem ele, sao puladas.
"""
import json
import os
import re
import shutil
import subprocess
import unittest

from conversas import INTERNA, chaves_internas, codigo
from servidor import PASTA_WEB, Servidor, idiomas

# Carrega i18n.js com os arquivos do disco e traduz cada chave recebida, em cada idioma.
TRADUTOR = """
import { readFileSync } from 'node:fs';
const [web, pedido] = [process.argv[1], JSON.parse(readFileSync(0, 'utf8'))];
globalThis.fetch = async (url) => ({ ok: true, json: async () => JSON.parse(readFileSync(`${web}/${url}`, 'utf8')) });
globalThis.document = { documentElement: {} };
const i18n = await import(`file://${web}/js/i18n.js`);
const saida = {};
for (const idioma of pedido.idiomas) {
  await i18n.carregarIdioma(idioma);
  saida[idioma] = pedido.chaves.map((c) => i18n.t(c, pedido.params));
}
console.log(JSON.stringify(saida));
"""

# O que social-config.js manda no pedido, para cada valor salvo no navegador.
AJUSTES = """
const [web, pedido] = [process.argv[1], JSON.parse(process.argv[2])];
const ajustes = await import(`file://${web}/js/social-config.js`);
console.log(JSON.stringify(pedido.map(({ estado, salvo }) => {
  globalThis.localStorage = { getItem: () => salvo };
  return [ajustes.ajustesDoPedido(estado), ajustes.nivelBot(estado), estado.social ? ajustes.totalContatos(estado) : 0];
})));
"""

# Joga como Vitima na tela de verdade (modos/social.js), denunciando so contatos verdadeiros.
# Devolve os "Erros permitidos" que a tela mostra no comeco e depois de cada denuncia, ate a
# partida acabar. Da pagina, so o DOM e de mentira: guarda a arvore e os cliques.
DENUNCIAS_ERRADAS = """
const [web, servidor, pedido] = [process.argv[1], process.argv[2], JSON.parse(process.argv[3])];
class No {
  constructor(texto) { Object.assign(this, { filhos: [], cliques: {}, style: {}, className: '', classList: { add() {} }, texto }); }
  get firstChild() { return this.filhos[0]; }
  removeChild(f) { this.filhos.splice(this.filhos.indexOf(f), 1); }
  append(...f) { this.filhos.push(...f); }
  prepend(...f) { this.filhos.unshift(...f); }
  setAttribute() {}
  addEventListener(tipo, f) { this.cliques[tipo] = f; }
  get textContent() { return this.texto ?? this.filhos.map((f) => f.textContent).join(''); }
  set textContent(v) { this.texto = v; }
  achar(classe) { return this.filhos.flatMap((f) => [...(f.className.split(' ').includes(classe) ? [f] : []), ...f.achar(classe)]); }
}
const naRede = globalThis.fetch;
Object.assign(globalThis, {
  Node: No,
  document: { createElement: () => new No(), createTextNode: (x) => new No(x) },
  window: { matchMedia: () => ({ matches: true }), scrollTo() {} },
  localStorage: { getItem: () => '{"contatos":10}' },
  fetch: (caminho, opcoes) => naRede(servidor + caminho, opcoes),
});
const main = new No();
let acabou = false;
const { iniciar } = await import(`file://${web}/js/modos/social.js`);
await iniciar({ main, lado: 'vitima', usuario: '', estado: pedido.estado, voltar() {}, definirLimpeza() {},
  registrarPartida() { acabou = true; }, botoesFim: () => new No() });
const mostra = () => Number(main.achar('status-linha')[0].filhos.map((f) => f.textContent).find((x) => x.startsWith('se.v.vidas')).split(' ')[1]);
const contatos = main.achar('cel-lista')[0].filhos.map((li) => li.filhos[0]);   // sem idioma carregado, a previa e o codigo da fala
const verdadeiros = contatos.filter((b) => !pedido.impostor.includes(b.achar('cel-previa')[0].textContent));
const saida = [mostra()];
while (!acabou) {
  verdadeiros.pop().cliques.click();
  await main.achar('denun')[0].cliques.click();
  saida.push(mostra());
}
console.log(JSON.stringify(saida));
"""


def tem_node():
    node = shutil.which("node")
    return node and int(subprocess.run([node, "-p", "process.versions.node.split('.')[0]"],
                                       capture_output=True, text=True).stdout or 0) >= 22


def rodar_js(programa, *argumentos, entrada=None):
    r = subprocess.run([shutil.which("node"), "--input-type=module", "-e", programa, PASTA_WEB, *argumentos],
                       input=entrada, capture_output=True, text=True, timeout=60)
    if r.returncode != 0:
        raise AssertionError(r.stderr)
    return json.loads(r.stdout)


def traduzir(chaves, params=None):
    """{idioma: [texto de cada chave]}, pelo t() da interface."""
    return rodar_js(TRADUTOR, entrada=json.dumps({"idiomas": list(idiomas()), "chaves": chaves, "params": params}))


class TestTextos(unittest.TestCase):
    def test_idiomas_tem_as_mesmas_chaves_e_parametros(self):
        parametros = re.compile(r"\{(\w+)\}")
        base = idiomas()["pt-BR"]
        for cod, d in idiomas().items():
            with self.subTest(idioma=cod):
                variante = d.pop("_base", None)   # pt-PT, en-GB e es: so trazem o que muda
                self.assertEqual(set(d) - set(base), set())
                if not variante:
                    self.assertEqual(set(base) - set(d), set())
                self.assertEqual([k for k in d if set(parametros.findall(base[k])) != set(parametros.findall(d[k]))], [])

    def test_chaves_escritas_no_codigo_existem(self):
        base = idiomas()["pt-BR"]
        usadas = set()
        for pasta, _, arquivos in os.walk(PASTA_WEB):
            for nome in arquivos:
                if nome.endswith((".js", ".html")):
                    with open(os.path.join(pasta, nome), encoding="utf-8") as f:
                        texto = re.sub(r"(?m)(^|\s)//.*$", "", f.read())   # sem os comentarios
                    usadas.update(re.findall(r"""['"]((?:[a-z][A-Za-z0-9]*\.)+[A-Za-z0-9.]+)['"]""", texto))
        prefixos = {k.split(".")[0] for k in base}
        usadas = {k for k in usadas if k.split(".")[0] in prefixos and not k.endswith((".js", ".json", ".css"))}
        self.assertGreater(len(usadas), 200)
        # "ad.df" tambem vale: e o comeco de chaves montadas na hora (ad.df.0, ad.df.1...)
        self.assertEqual(sorted(k for k in usadas if k not in base and not any(b.startswith(k + ".") for b in base)), [])

    def test_exemplos_das_etiquetas_sao_reconhecidos(self):
        """Ex.: "senha comum (123456, senha)": o servidor aponta mesmo esse padrao nas duas."""
        etiquetas = {"fb.pd.sequencia": 2, "fb.pd.teclado": 4, "fb.pd.comum": 16}
        with Servidor() as srv:
            for cod, d in idiomas().items():
                for chave, padrao in etiquetas.items():
                    if chave not in d:
                        continue   # variante que herda o texto
                    exemplos = re.findall(r"\w+", re.search(r"[(（](.+)[)）]", d[chave])[1])
                    self.assertTrue(exemplos)
                    for senha in exemplos:
                        with self.subTest(idioma=cod, senha=senha):
                            r = srv.post("/api/fb/forca", {"senha": senha, "dificuldade": 0})["analise"]
                            self.assertTrue(r["padroes"] & padrao, r)
                            self.assertEqual(r["classificacao"], 0)

    @unittest.skipUnless(tem_node(), "sem Node 22+")
    def test_entende_as_falas_de_um_servidor_anterior(self):
        """A Vercel publica antes do Render: por alguns minutos a interface nova fala
        com o servidor anterior, que manda a chave interna em vez do codigo."""
        antigas = list(chaves_internas())
        for cod, textos in traduzir(antigas + [codigo(k) for k in antigas] + ["nav.voltar", "nao.existe"]).items():
            with self.subTest(idioma=cod):
                n = len(antigas)
                self.assertEqual(textos[:n], textos[n:2 * n])
                self.assertEqual([x for x in textos[:2 * n] if x.startswith("se.")], [])
                self.assertEqual(textos[-1], "nao.existe")

    def test_marcas_de_concordancia(self):
        """"{g:atenta|atento}" concorda com o alvo do Invasor: so os textos dele sabem de quem falam."""
        for cod, d in idiomas().items():
            for chave, texto in d.items():
                marcas = re.findall(r"\{g:[^{|}]*\|[^{|}]*\}", texto)
                with self.subTest(idioma=cod, chave=INTERNA.get(chave, chave)):
                    self.assertEqual(texto.count("{g:"), len(marcas), texto)
                    self.assertTrue(not marcas or INTERNA.get(chave, chave).startswith("se.i."), texto)

    @unittest.skipUnless(tem_node(), "sem Node 22+")
    def test_textos_do_invasor_com_cada_alvo(self):
        """Nome e concordancia entram no lugar, e nenhuma marca sobra na tela."""
        chaves = [k for k in idiomas()["pt-BR"] if INTERNA.get(k, k).startswith(("se.i.", "se.a."))]
        sem_par = re.compile(r"\{(g:|alvo)|[|]")
        ela, ele, ninguem = (traduzir(chaves, p) for p in ({"alvo": "Xis", "g": "f"}, {"alvo": "Xis", "g": "m"}, None))
        for cod in ela:
            with self.subTest(idioma=cod):
                self.assertEqual([x for x in ela[cod] + ele[cod] if sem_par.search(x)], [])
                self.assertEqual([x for x in ninguem[cod] if "{g:" in x], [])   # sem saber: o feminino
                self.assertTrue(any("Xis" in x for x in ele[cod]))
        self.assertEqual({cod for cod in ela if ela[cod] != ele[cod]},
                         {"ar", "es", "es-419", "fr", "it", "ko", "pt-BR", "pt-PT", "ru"})

    @unittest.skipUnless(tem_node(), "sem Node 22+")
    def test_ajustes_da_engenharia_social(self):
        """O que foi salvo no navegador so vale dentro da faixa, e um servidor anterior nao recebe nada."""
        padrao = {"contatos": 0, "inteligencia": -1, "dialogo": 1}
        casos = [(None, padrao), ("nao e json", padrao), ("null", padrao), ("[1,2]", padrao), ("7", padrao),
                 ('{"contatos":7,"inteligencia":0,"dialogo":2}', {"contatos": 7, "inteligencia": 0, "dialogo": 2}),
                 ('{"contatos":2,"inteligencia":4,"dialogo":-1}', padrao),
                 ('{"contatos":11,"inteligencia":"3","dialogo":1.5}', padrao),
                 ('{"contatos":10}', {**padrao, "contatos": 10})]
        with Servidor() as srv:
            estado = {**srv.get("/api/estado"), "dificuldade": 2}
        antigo = {k: v for k, v in estado.items() if k != "social"}
        saida = rodar_js(AJUSTES, json.dumps([{"estado": e, "salvo": s} for e in (estado, antigo) for s, _ in casos]))
        for (salvo, vale), novo, velho in zip(casos, saida, saida[len(casos):]):
            with self.subTest(salvo=salvo):
                nivel = 2 if vale["inteligencia"] < 0 else vale["inteligencia"]
                self.assertEqual(novo, [vale, nivel, vale["contatos"] or estado["dificuldades"][2]["contatos"]])
                self.assertEqual(velho, [{}, 2, 0])

    @unittest.skipUnless(tem_node(), "sem Node 22+")
    def test_erros_permitidos_na_tela_sao_os_que_o_jogo_aceita(self):
        """A tela promete N erros: a partida aguenta N denuncias erradas e acaba na seguinte."""
        impostor = [codigo(k) for k in chaves_internas() if k.startswith("se.v.imp.")]
        with Servidor() as srv:
            estado = srv.get("/api/estado")
            for dif in range(4):
                with self.subTest(dificuldade=dif):
                    pedido = {"estado": {**estado, "dificuldade": dif}, "impostor": impostor}
                    mostrados = rodar_js(DENUNCIAS_ERRADAS, f"http://127.0.0.1:{srv.porta}", json.dumps(pedido))
                    aceitos = len(mostrados) - 2   # tirando o comeco e a denuncia que encerrou a partida
                    self.assertEqual(mostrados, [*range(aceitos, -1, -1), 0])


if __name__ == "__main__":
    unittest.main()
