"""A senha digitada nao pode ficar na memoria do servidor depois da resposta.

Procura a senha na memoria do processo em /proc (so Linux).
"""
import json
import secrets
import socket
import sys
import time
import unittest

from servidor import Servidor


def achar_na_memoria(pid, trecho):
    """Regioes de memoria do processo em que 'trecho' aparece."""
    achados = []
    with open(f"/proc/{pid}/maps") as mapa, open(f"/proc/{pid}/mem", "rb", 0) as memoria:
        for linha in mapa:
            campos = linha.split()
            if "r" not in campos[1] or linha.rstrip().endswith(("[vvar]", "[vvar_vclock]", "[vsyscall]")):
                continue
            inicio, fim = (int(x, 16) for x in campos[0].split("-"))
            memoria.seek(inicio)
            if trecho in memoria.read(fim - inicio):
                achados.append(campos[5] if len(campos) > 5 else "anonima")
    return achados


@unittest.skipUnless(sys.platform == "linux", "le /proc")
class TestSenhaNaMemoria(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.srv = Servidor().__enter__()

    @classmethod
    def tearDownClass(cls):
        cls.srv.__exit__(None, None, None)

    def conferir(self, usar):
        """'usar(senha)' manda a senha ao servidor; depois ela tem que ter sumido, inteira e aos pedacos."""
        for _ in range(3):
            senha = "Aa1-" + secrets.token_hex(24)
            usar(senha)
            limite = time.time() + 3   # a thread limpa logo depois de responder
            while achar_na_memoria(self.srv.pid, senha.encode()) and time.time() < limite:
                time.sleep(0.05)
            for trecho in (senha, senha[:16], senha[-16:]):
                for codificacao in ("utf-8", "utf-32-le"):   # a analise separa os caracteres em 32 bits
                    self.assertEqual(achar_na_memoria(self.srv.pid, trecho.encode(codificacao)), [], (trecho, codificacao))

    def test_procura_funciona(self):
        self.assertTrue(achar_na_memoria(self.srv.pid, b"Content-Security-Policy"))

    def test_enviar_senha(self):
        def usar(senha):
            sessao = self.srv.post("/api/fb/vitima/iniciar", {"dificuldade": 0})["sessao"]
            self.assertIn("analise", self.srv.post("/api/fb/vitima/enviar", {"sessao": sessao, "senha": senha}))
        self.conferir(usar)

    def test_medidor_de_forca(self):
        self.conferir(lambda senha: self.srv.post("/api/fb/forca", {"senha": senha, "dificuldade": 0}))

    def test_partida_que_nao_existe(self):
        self.conferir(lambda senha: self.srv.post_status("/api/fb/vitima/enviar", {"sessao": "0" * 32, "senha": senha}))

    def test_json_quebrado(self):
        for corpo in ('{"senha":"%s', '{"senha":"%s\\\\u12"}', '{"senha":["%s"]}', '["%s"]'):
            with self.subTest(corpo=corpo):
                self.conferir(lambda senha: self.srv.post_bruto("/api/fb/forca", (corpo % senha).encode()))

    def test_senha_no_campo_errado(self):
        self.conferir(lambda senha: self.srv.post("/api/fb/vitima/iniciar", {"dificuldade": 0, "senha": senha, senha: 1}))

    def test_pedido_abandonado_no_meio(self):
        def usar(senha):
            with socket.create_connection(("127.0.0.1", self.srv.porta)) as c:
                corpo = json.dumps({"senha": senha})
                c.sendall(f"POST /api/fb/forca HTTP/1.1\r\nHost: localhost:{self.srv.porta}\r\n"
                          f"Content-Type: application/json\r\nContent-Length: {len(corpo) + 50}\r\n\r\n{corpo}".encode())
                time.sleep(0.1)
        self.conferir(usar)


if __name__ == "__main__":
    unittest.main()
