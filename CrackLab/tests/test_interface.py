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

from conversas import chaves_internas, codigo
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
  saida[idioma] = pedido.chaves.map((c) => i18n.t(c));
}
console.log(JSON.stringify(saida));
"""


def tem_node():
    node = shutil.which("node")
    return node and int(subprocess.run([node, "-p", "process.versions.node.split('.')[0]"],
                                       capture_output=True, text=True).stdout or 0) >= 22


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
        pedido = {"idiomas": list(idiomas()), "chaves": antigas + [codigo(k) for k in antigas] + ["nav.voltar", "nao.existe"]}
        r = subprocess.run([shutil.which("node"), "--input-type=module", "-e", TRADUTOR, PASTA_WEB],
                           input=json.dumps(pedido), capture_output=True, text=True, timeout=60)
        self.assertEqual(r.returncode, 0, r.stderr)
        for cod, textos in json.loads(r.stdout).items():
            with self.subTest(idioma=cod):
                n = len(antigas)
                self.assertEqual(textos[:n], textos[n:2 * n])
                self.assertEqual([x for x in textos[:2 * n] if x.startswith("se.")], [])
                self.assertEqual(textos[-1], "nao.existe")


if __name__ == "__main__":
    unittest.main()
