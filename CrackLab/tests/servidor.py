"""Ajudante dos testes: sobe o servidor do CrackLab numa porta livre.

O binario vem de CRACKLAB_BIN ou, por padrao, de build/cracklab na raiz do
repositorio (como no README: cmake -S CrackLab -B build). O servidor roda
numa pasta temporaria para que o historico local nao suje o repositorio.
"""
import functools
import json
import os
import shutil
import socket
import subprocess
import tempfile
import time
import unittest
import urllib.error
import urllib.request

AQUI = os.path.dirname(os.path.abspath(__file__))
FONTES = os.path.normpath(os.path.join(AQUI, ".."))
PASTA_WEB = os.path.join(FONTES, "web")
PASTA_I18N = os.path.join(PASTA_WEB, "i18n")
BINARIO = os.environ.get("CRACKLAB_BIN") or os.path.normpath(os.path.join(AQUI, "..", "..", "build", "cracklab"))


def _porta_livre():
    with socket.socket() as s:
        s.bind(("127.0.0.1", 0))
        return s.getsockname()[1]


class Servidor:
    """web: pasta servida; ambiente: variaveis a mais; historico: conteudo
    inicial de cracklab_historico.txt."""

    def __init__(self, web=PASTA_WEB, ambiente=None, historico=None):
        self._web = web
        self._ambiente = {**os.environ, **(ambiente or {})}
        self._historico = historico

    def __enter__(self):
        if not os.path.exists(BINARIO):
            raise RuntimeError(f"Compile antes: binario nao encontrado em {BINARIO} (ou defina CRACKLAB_BIN)")
        self.porta = _porta_livre()
        self._pasta = tempfile.TemporaryDirectory()
        self.pasta = self._pasta.name
        if self._historico is not None:
            with open(os.path.join(self.pasta, "cracklab_historico.txt"), "w", encoding="utf-8") as f:
                f.write(self._historico)
        self._proc = subprocess.Popen(
            [os.path.abspath(BINARIO), "--porta", str(self.porta), "--web", self._web],
            cwd=self.pasta, env=self._ambiente, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        self.pid = self._proc.pid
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
                return r.status, r.read()
        except urllib.error.HTTPError as e:
            return e.code, e.read()

    def get(self, caminho):
        return json.loads(self._pedir(urllib.request.Request(f"http://127.0.0.1:{self.porta}{caminho}"))[1])

    def post_bruto(self, caminho, corpo):
        """Manda os bytes de 'corpo' como estao; devolve (status, bytes da resposta)."""
        return self._pedir(urllib.request.Request(f"http://127.0.0.1:{self.porta}{caminho}", data=corpo,
                                                  headers={"Content-Type": "application/json"}))

    def post_status(self, caminho, corpo):
        status, dados = self.post_bruto(caminho, json.dumps(corpo).encode())
        return status, json.loads(dados)

    def post(self, caminho, corpo):
        status, dados = self.post_status(caminho, corpo)
        if status != 200:
            raise AssertionError(f"{caminho} respondeu {status}: {dados}")
        return dados


def compilador():
    return os.environ.get("CC") or shutil.which("cc") or shutil.which("gcc") or shutil.which("clang")


@functools.lru_cache(maxsize=1)
def _sanitizadores():
    """Opcoes do AddressSanitizer/UBSan, ou () se o compilador nao tiver."""
    opcoes = ("-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-fno-omit-frame-pointer")
    with tempfile.TemporaryDirectory() as d:
        fonte, saida = os.path.join(d, "t.c"), os.path.join(d, "t")
        with open(fonte, "w") as f:
            f.write("int main(void) { return 0; }")
        ok = subprocess.run([compilador(), *opcoes, fonte, "-o", saida], capture_output=True).returncode == 0
        return opcoes if ok and subprocess.run([saida], capture_output=True).returncode == 0 else ()


def _compilar(argumentos):
    r = subprocess.run([compilador(), "-std=c11", "-g", "-w", *argumentos], capture_output=True, text=True)
    if r.returncode != 0:
        raise AssertionError(f"nao compilou:\n{r.stderr}")


def rodar_teste_c(nome, *modulos, biblioteca_argon2=False):
    """Compila tests/c/<nome>.c com os modulos dados do servidor (e o Argon2, se
    pedido ou se Hash.c estiver entre eles) e roda. Devolve o resultado do processo."""
    if not compilador():
        raise unittest.SkipTest("sem compilador C")
    argon2 = os.path.join(FONTES, "third_party", "argon2")
    inclui = ["-I", FONTES, "-I", os.path.join(argon2, "include"), "-I", os.path.join(argon2, "src")]
    with tempfile.TemporaryDirectory() as d:
        partes = [os.path.join(AQUI, "c", f"{nome}.c"), *(os.path.join(FONTES, m) for m in modulos)]
        if biblioteca_argon2 or "Hash.c" in modulos:
            # a parte: com os sanitizadores, so esta biblioteca levaria 4 s para compilar
            biblioteca = os.path.join(d, "argon2.so")
            _compilar(["-O2", "-shared", "-fPIC", *inclui, "-pthread", "-o", biblioteca, *(
                os.path.join(argon2, "src", f) for f in
                ("argon2.c", "core.c", "encoding.c", "ref.c", "thread.c", os.path.join("blake2", "blake2b.c")))])
            partes += [biblioteca, f"-Wl,-rpath,{d}"]
        programa = os.path.join(d, nome)
        _compilar(["-O1", *_sanitizadores(), *inclui, *partes, "-pthread", "-lm", "-o", programa])
        return subprocess.run([programa], cwd=d, capture_output=True, text=True, timeout=120)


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
