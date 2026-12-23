"""O servidor com pouca coisa: sem vagas, sem memoria, sem threads, sem descritores e sem sorteio.

Depois de cada aperto ele tem que voltar a atender como antes.
"""
import contextlib
import http.client
import json
import os
import subprocess
import sys
import tempfile
import time
import unittest

from servidor import AQUI, BINARIO, PASTA_WEB, Servidor, compilador

ROTAS = [
    ("GET", "/", None), ("GET", "/i18n/pt-BR.json", None), ("GET", "/api/estado", None),
    ("POST", "/api/fb/forca", '{"senha":"abc","dificuldade":0}'), ("POST", "/api/fb/invasor/iniciar", '{"dificuldade":3}'),
    ("POST", "/api/se/vitima/iniciar", "{}"), ("POST", "/api/adm/partida", '{"site":1,"linguagem":1,"ataques":[1,3],"aposta":-1}'),
]


@unittest.skipUnless(sys.platform == "linux" and compilador(), "usa LD_PRELOAD e /proc do Linux")
class TestFalhas(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls._pasta = tempfile.TemporaryDirectory()
        cls.addClassCleanup(cls._pasta.cleanup)
        cls.biblioteca = os.path.join(cls._pasta.name, "falhas.so")
        subprocess.run([compilador(), "-shared", "-fPIC", "-w", "-o", cls.biblioteca, os.path.join(AQUI, "c", "falhas.c"), "-ldl"],
                       check=True, capture_output=True)

    def ambiente(self):
        """Variaveis do processo em que falhar(...) liga a falha durante o 'with'."""
        return {"LD_PRELOAD": self.biblioteca,
                **{f"CRACKLAB_{f}": os.path.join(self._pasta.name, f) for f in ("SEM_MEMORIA", "SEM_THREADS", "SEM_SORTEIO")}}

    @contextlib.contextmanager
    def falhar(self, qual):
        arquivo = os.path.join(self._pasta.name, qual)
        open(arquivo, "w").close()
        try:
            yield
        finally:
            os.remove(arquivo)

    def pedir(self, srv, metodo, rota, corpo):
        """Status HTTP, ou None se a conexao caiu sem resposta."""
        c = http.client.HTTPConnection("127.0.0.1", srv.porta, timeout=5)
        try:
            c.request(metodo, rota, corpo, {"Content-Type": "application/json"} if corpo else {})
            r = c.getresponse()
            r.read()
            return r.status
        except (http.client.HTTPException, OSError):
            return None
        finally:
            c.close()

    def test_sem_memoria_ou_threads_nao_perde_vagas(self):
        for falta, respostas in (("SEM_MEMORIA", (None, 500, 503)), ("SEM_THREADS", (None,))):
            with self.subTest(falta=falta), Servidor(ambiente=self.ambiente()) as srv:
                with self.falhar(falta):
                    for i in range(80):   # mais do que as 64 vagas
                        self.assertIn(self.pedir(srv, *ROTAS[i % len(ROTAS)]), respostas)
                for rota in ROTAS * 3:
                    self.assertEqual(self.pedir(srv, *rota), 200, rota)

    def test_sem_sorteio_seguro_recusa_e_continua_no_ar(self):
        with Servidor(ambiente=self.ambiente()) as srv:
            jogo = srv.post("/api/dos/vitima/iniciar", {"dificuldade": 1})
            onda = {"sessao": jogo["sessao"], "defesas": []}
            with self.falhar("SEM_SORTEIO"):
                for metodo, rota, corpo in ROTAS:
                    self.assertEqual(self.pedir(srv, metodo, rota, corpo), 200 if metodo == "GET" else 500, rota)
                self.assertEqual(self.pedir(srv, "POST", "/api/dos/vitima/onda", json.dumps(onda)), 500)
            self.assertEqual(srv.post("/api/dos/vitima/onda", onda)["ondaAtual"], jogo["ondaAtual"] + 1)
            for rota in ROTAS:
                self.assertEqual(self.pedir(srv, *rota), 200, rota)

    def test_sem_sorteio_seguro_nem_comeca(self):
        with self.falhar("SEM_SORTEIO"):
            r = subprocess.run([os.path.abspath(BINARIO), "--porta", "1", "--web", PASTA_WEB], env={**os.environ, **self.ambiente()},
                               cwd=self._pasta.name, capture_output=True, text=True, timeout=10)
        self.assertEqual((r.returncode, r.stdout), (1, ""))
        self.assertIn("getentropy", r.stderr)

    def test_sem_descritores_nao_gira_sem_parar(self):
        import resource
        with Servidor() as srv:
            resource.prlimit(srv.pid, resource.RLIMIT_NOFILE, (20, 20))

            def cpu():
                with open(f"/proc/{srv.pid}/stat") as f:
                    campos = f.read().rsplit(")", 1)[1].split()
                return (int(campos[11]) + int(campos[12])) / os.sysconf("SC_CLK_TCK")
            conexoes = [http.client.HTTPConnection("127.0.0.1", srv.porta) for _ in range(30)]
            for c in conexoes:
                c.connect()
            time.sleep(0.3)
            antes = cpu()
            time.sleep(1)
            self.assertLess(cpu() - antes, 0.3)
            for c in conexoes:
                c.close()
            time.sleep(0.3)
            self.assertEqual(self.pedir(srv, *ROTAS[2]), 200)

    def test_clientes_lentos_soltam_as_vagas(self):
        with Servidor() as srv:
            lentos = [http.client.HTTPConnection("127.0.0.1", srv.porta) for _ in range(64)]
            for c in lentos:
                c.connect()
                c.sock.sendall(b"POST /api/fb/forca HTTP/1.1\r\n")
                time.sleep(0.001)
            inicio, respostas = time.time(), []
            while time.time() - inicio < 13 and 200 not in respostas:
                for c in lentos:
                    with contextlib.suppress(OSError):
                        c.sock.send(b"X")
                respostas.append(self.pedir(srv, *ROTAS[2]))
                time.sleep(0.5)
            demora = time.time() - inicio
            for c in lentos:
                c.close()
            self.assertEqual(respostas[0], 503, "a 65a conexao tem que ser recusada, com resposta")
            self.assertEqual(respostas[-1], 200)
            self.assertTrue(8 < demora < 12, f"soltou as vagas em {demora:.1f} s")


if __name__ == "__main__":
    unittest.main()
