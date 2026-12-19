"""Ajudante dos testes: sobe o servidor do CrackLab numa porta livre.

O binario vem de CRACKLAB_BIN ou, por padrao, de build/cracklab na raiz do
repositorio (como no README: cmake -S CrackLab -B build). O servidor roda
numa pasta temporaria para que o historico local nao suje o repositorio.
"""
import json
import os
import socket
import subprocess
import tempfile
import time
import urllib.error
import urllib.request

AQUI = os.path.dirname(os.path.abspath(__file__))
PASTA_WEB = os.path.normpath(os.path.join(AQUI, "..", "web"))
PASTA_I18N = os.path.join(PASTA_WEB, "i18n")
BINARIO = os.environ.get("CRACKLAB_BIN") or os.path.normpath(os.path.join(AQUI, "..", "..", "build", "cracklab"))


def _porta_livre():
    with socket.socket() as s:
        s.bind(("127.0.0.1", 0))
        return s.getsockname()[1]


class Servidor:
    def __enter__(self):
        if not os.path.exists(BINARIO):
            raise RuntimeError(f"Compile antes: binario nao encontrado em {BINARIO} (ou defina CRACKLAB_BIN)")
        self.porta = _porta_livre()
        self._pasta = tempfile.TemporaryDirectory()
        self._proc = subprocess.Popen(
            [BINARIO, "--porta", str(self.porta), "--web", PASTA_WEB],
            cwd=self._pasta.name, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        limite = time.time() + 15
        while time.time() < limite:
            try:
                self.get("/api/estado")
                return self
            except (urllib.error.URLError, ConnectionError):
                time.sleep(0.1)
        self.__exit__(None, None, None)
        raise RuntimeError("o servidor nao respondeu")

    def __exit__(self, *_):
        self._proc.terminate()
        self._proc.wait(timeout=5)
        self._pasta.cleanup()

    def _pedir(self, req):
        try:
            with urllib.request.urlopen(req, timeout=10) as r:
                return r.status, json.load(r)
        except urllib.error.HTTPError as e:
            return e.code, json.load(e)

    def get(self, caminho):
        return self._pedir(urllib.request.Request(f"http://127.0.0.1:{self.porta}{caminho}"))[1]

    def post_status(self, caminho, corpo):
        req = urllib.request.Request(f"http://127.0.0.1:{self.porta}{caminho}", data=json.dumps(corpo).encode(),
                                     headers={"Content-Type": "application/json"})
        return self._pedir(req)

    def post(self, caminho, corpo):
        status, dados = self.post_status(caminho, corpo)
        if status != 200:
            raise AssertionError(f"{caminho} respondeu {status}: {dados}")
        return dados


def idiomas():
    """Todos os arquivos de idioma: {codigo: dicionario}."""
    saida = {}
    for nome in sorted(os.listdir(PASTA_I18N)):
        if nome.endswith(".json"):
            with open(os.path.join(PASTA_I18N, nome), encoding="utf-8") as f:
                saida[nome[:-5]] = json.load(f)
    return saida


def idiomas_completos():
    """Idiomas que nao herdam de outro (_base): precisam ter todas as chaves."""
    return {c: d for c, d in idiomas().items() if "_base" not in d}
