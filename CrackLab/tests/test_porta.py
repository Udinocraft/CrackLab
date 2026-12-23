"""Porta do servidor: --porta e PORT so aceitam um numero de 1 a 65535."""
import os
import subprocess
import tempfile
import unittest

from servidor import BINARIO, PASTA_WEB, _porta_livre


def iniciar(argumentos=(), port=None):
    """Sobe o servidor e devolve ("no ar", endereco) ou ("recusou", codigo)."""
    ambiente = {k: v for k, v in os.environ.items() if k != "PORT"}
    if port is not None:
        ambiente["PORT"] = port
    with tempfile.TemporaryDirectory() as pasta:
        proc = subprocess.Popen([os.path.abspath(BINARIO), "--web", PASTA_WEB, *argumentos], cwd=pasta, env=ambiente,
                                stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True)
        try:
            for linha in proc.stdout:
                if "http://" in linha:
                    return "no ar", linha.split("http://")[1].strip()
            return "recusou", proc.wait(10)
        finally:
            proc.kill()
            proc.wait()
            proc.stdout.close()


class TestPorta(unittest.TestCase):
    def test_recusa_o_que_nao_e_numero_de_porta(self):
        livre = str(_porta_livre())
        for texto in (livre + "abc", livre + " ", " " + livre, "+" + livre, livre + ".0", livre + "\n", "0x1F90", "abc",
                      "", "0", "-1", "65536", "4295032896", "18446744073709559616", "９０９０"):
            with self.subTest(argumento=texto):
                self.assertEqual(iniciar(["--porta", texto]), ("recusou", 1))
            if texto:   # PORT vazia vale como ausente
                with self.subTest(ambiente=texto):
                    self.assertEqual(iniciar(port=texto), ("recusou", 1))

    def test_aceita_porta_valida(self):
        livre = str(_porta_livre())
        self.assertEqual(iniciar(["--porta", livre]), ("no ar", f"localhost:{livre}"))
        self.assertEqual(iniciar(port=livre), ("no ar", f"localhost:{livre}"))
        self.assertEqual(iniciar(["--porta", "65535"]), ("no ar", "localhost:65535"))

    def test_argumento_vale_mais_que_o_ambiente(self):
        livre = str(_porta_livre())
        self.assertEqual(iniciar(["--porta", livre], port="1"), ("no ar", f"localhost:{livre}"))
        self.assertEqual(iniciar(["--porta", livre], port="abc"), ("no ar", f"localhost:{livre}"))

    def test_sem_porta_usa_8080(self):
        self.assertEqual(iniciar(), ("no ar", "localhost:8080"))
        self.assertEqual(iniciar(port=""), ("no ar", "localhost:8080"))


if __name__ == "__main__":
    unittest.main()
