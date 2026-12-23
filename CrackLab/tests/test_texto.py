"""Nomes em qualquer alfabeto: o que o jogador digita volta igual.

O nome vai em JSON na criacao da partida e volta no fim dela, em
"partida.usuario", para o placar.
"""
import json
import unittest

from servidor import Servidor

MAX_NA_TELA = 40   # maxlength do campo de nome (index: unidades UTF-16)

# Nomes compridos nos alfabetos dos idiomas do jogo
NOMES = {
    "portugues": "João Gonçalves d'Ávila da Conceição Araújo",
    "alemao": "Jürgen Großmann-Überschär von Österreich",
    "sueco": "Åsa Öberg-Sjöström från Malmö och Växjö",
    "russo": "Владимир Александрович Константинопольский",
    "arabe": "عبدالرحمن بن عبدالعزيز آل عبداللطيف الكبير",
    "japones": "さくらんぼうけんしゃ" * 4,
    "chines": "欧阳修司马光诸葛亮上官婉儿" * 3,
    "coreano": "선우용녀남궁옥분황보관독고탁" * 3,
    "emoji": "😀🎉🚀" * 7,
}


def unidades_utf16(texto):
    return len(texto.encode("utf-16-le")) // 2


class TestNomes(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.srv = Servidor().__enter__()

    @classmethod
    def tearDownClass(cls):
        cls.srv.__exit__(None, None, None)

    def eco(self, nome, escapado):
        """Joga uma partida curta e devolve o nome que voltou, em bytes."""
        corpo = json.dumps({"usuario": nome, "dificuldade": 0}, ensure_ascii=escapado).encode()
        sessao = json.loads(self.srv.post_bruto("/api/fb/invasor/iniciar", corpo)[1])["sessao"]
        _, resposta = self.srv.post_bruto("/api/fb/invasor/atacar", json.dumps({"sessao": sessao}).encode())
        inicio = resposta.index(b'"usuario":"') + len(b'"usuario":"')
        return resposta[inicio:resposta.index(b'"', inicio)]

    def test_emoji_escapado_volta_inteiro(self):
        for nome in ("Ana 😀", "🇧🇷", "𝕏𠮷", "a😀b"):
            with self.subTest(nome=nome):
                self.assertEqual(self.eco(nome, escapado=True), nome.encode())

    def test_nome_do_tamanho_que_a_tela_permite_nao_e_cortado(self):
        for idioma, nome in NOMES.items():
            while unidades_utf16(nome) > MAX_NA_TELA:
                nome = nome[:-1]
            for escapado in (False, True):
                with self.subTest(idioma=idioma, escapado=escapado):
                    self.assertEqual(self.eco(nome, escapado).decode("utf-8", "backslashreplace"), nome)

    def test_nome_maior_e_cortado_entre_caracteres(self):
        for idioma, nome in NOMES.items():
            longo = nome * 5
            for sobra in range(4):   # desloca o ponto do corte dentro do caractere
                with self.subTest(idioma=idioma, sobra=sobra):
                    enviado = "x" * sobra + longo
                    voltou = self.eco(enviado, escapado=False).decode("utf-8")   # falha se for invalido
                    self.assertTrue(enviado.startswith(voltou) and voltou, voltou[-5:])

    def test_bytes_invalidos_nao_voltam(self):
        cru = b'{"usuario":"a\xff\xc3","dificuldade":0}'
        sessao = json.loads(self.srv.post_bruto("/api/fb/invasor/iniciar", cru)[1])["sessao"]
        r = self.srv.post_bruto("/api/fb/invasor/atacar", json.dumps({"sessao": sessao}).encode())[1]
        self.assertEqual(json.loads(r.decode("utf-8"))["partida"]["usuario"], "a\ufffd\ufffd")


if __name__ == "__main__":
    unittest.main()
