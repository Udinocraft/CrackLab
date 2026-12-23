"""Testes em C dos modulos do servidor (CrackLab/tests/c).

Cada programa e compilado aqui mesmo, com AddressSanitizer e UBSan quando o
compilador tem os dois. Sem compilador C, sao pulados.

    python3 -m unittest discover -s CrackLab/tests
"""
import hashlib
import unittest

from servidor import rodar_teste_c


class TestUnidades(unittest.TestCase):
    def conferir(self, *args, **opcoes):
        r = rodar_teste_c(*args, **opcoes)
        self.assertEqual(r.returncode, 0, f"\n{r.stdout}{r.stderr}")

    def test_utf8(self):
        self.conferir("teste_utf8", "Utf8.c")

    def test_json(self):
        self.conferir("teste_json", "Json.c", "Utf8.c")

    def test_aleatorio(self):
        self.conferir("teste_aleatorio")

    def test_hash(self):
        self.conferir("teste_hash", "Aleatorio.c", biblioteca_argon2=True)

    def test_sha256(self):
        r = rodar_teste_c("teste_sha256", "Sha256.c")
        certos = [hashlib.sha256(bytes((i * 7 + n) % 256 for i in range(n if n <= 300 else 1000000))).hexdigest() for n in range(302)]
        self.assertEqual((r.returncode, r.stdout.split()), (0, certos), r.stderr)

    def test_senha(self):
        self.conferir("teste_senha", "ForcaBruta.c", "Utf8.c", "Hash.c", "Sha256.c", "Aleatorio.c", "Config.c")

    def test_api(self):
        self.conferir("teste_api", "Json.c", "Utf8.c", "Hash.c", "Aleatorio.c", "ForcaBruta.c", "Sha256.c", "Config.c",
                      "SqlSim.c", "DosSim.c", "EngSocial.c", "AdminSim.c", "Placar.c", "Http.c")

    def test_http(self):
        self.conferir("teste_http", "Hash.c", "Aleatorio.c")


if __name__ == "__main__":
    unittest.main()
