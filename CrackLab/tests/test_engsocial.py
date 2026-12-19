"""Engenharia social: a resposta do bot tem que ser a da opcao escolhida.

Joga, pela API, todos os caminhos das conversas (lado Invasor e lado
Vitima, todos os niveis) e confere as chaves de texto que o servidor
devolve. Rodar da raiz do repositorio, com o servidor ja compilado:

    python3 -m unittest discover -s CrackLab/tests
"""
import itertools
import unittest

from servidor import Servidor, idiomas, idiomas_completos

SUFIXOS_IMPOSTOR = {"desvia", "responde", "pressiona", "obrigado"}


class TestEngenhariaSocial(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.chaves = set()
        cls.erros_invasor = []
        cls.erros_vitima = []
        with Servidor() as srv:
            cls._jogar_invasor(srv)
            cls._jogar_vitima(srv)

    # ------------------------------ INVASOR ------------------------------
    @classmethod
    def _jogar_invasor(cls, srv):
        for persona, nivel in itertools.product(range(3), range(4)):
            for caminho in itertools.product(range(3), repeat=4):
                s = srv.post("/api/se/invasor/iniciar", {"dificuldade": nivel, "persona": persona})
                sessao = s["sessao"]
                for slot in caminho:
                    if s.get("fim"):
                        break
                    cls.chaves.update(o["chave"] for o in s["opcoes"])
                    r = srv.post("/api/se/invasor/responder", {"sessao": sessao, "slot": slot})
                    cls.chaves.update((r["enviada"], r["resposta"]))
                    if not r["fim"]:
                        humor = "desconfia" if r["desconfiada"] else "calma"
                        if r["resposta"] != f"{r['enviada']}.{humor}":
                            cls.erros_invasor.append((r["enviada"], r["resposta"]))
                    s = r

    # ------------------------------ VITIMA ------------------------------
    @classmethod
    def _base_da_mensagem(cls, chave):
        if chave.startswith("se.v.imp."):
            if not chave.endswith((".o", ".s")):
                cls.erros_vitima.append(("mensagem do impostor sem .o/.s", chave))
            return chave[:-2]
        return chave

    @classmethod
    def _conversar(cls, srv, sessao, estado, contato, caminho):
        for slot in caminho:
            c = estado["contatos"][contato]
            if estado.get("fim") or not c["mensagem"]:
                return estado
            base = cls._base_da_mensagem(c["mensagem"])
            cls.chaves.add(c["mensagem"])
            for o in c["opcoes"]:
                cls.chaves.add(o["chave"])
                if o["chave"] != f"{base}.op{o['slot']}":
                    cls.erros_vitima.append(("opcao nao e da mensagem", c["mensagem"], o["chave"]))
            r = srv.post("/api/se/vitima/responder", {"sessao": sessao, "contato": contato, "slot": slot})
            cls.chaves.add(r["enviada"])
            if r["enviada"] != f"{base}.op{slot}":
                cls.erros_vitima.append(("enviada errada", base, slot, r["enviada"]))
            if r["resposta"]:
                cls.chaves.add(r["resposta"])
                sufixo = r["resposta"][len(r["enviada"]) + 1:]
                esperado = SUFIXOS_IMPOSTOR if base.startswith("se.v.imp.") else {"r"}
                if not r["resposta"].startswith(r["enviada"] + ".") or sufixo not in esperado:
                    cls.erros_vitima.append(("resposta nao e da opcao", r["enviada"], r["resposta"]))
            estado = r
        return estado

    @classmethod
    def _jogar_vitima(cls, srv):
        for nivel in range(4):
            faltam_impostor = {c: list(itertools.product(range(3), repeat=3)) for c in range(4)}
            faltam_verdadeiro = {c: list(itertools.product(range(3), repeat=2)) for c in range(4)}
            while any(faltam_impostor.values()):
                s = srv.post("/api/se/vitima/iniciar", {"dificuldade": nivel})
                sessao = s["sessao"]
                impostor = next(i for i, c in enumerate(s["contatos"]) if c["mensagem"].startswith("se.v.imp."))
                for c in range(4):
                    if c != impostor and faltam_verdadeiro[c]:
                        s = cls._conversar(srv, sessao, s, c, faltam_verdadeiro[c].pop())
                if faltam_impostor[impostor]:
                    cls._conversar(srv, sessao, s, impostor, faltam_impostor[impostor].pop())

    # ------------------------------ testes ------------------------------
    def test_invasor_resposta_e_da_opcao(self):
        self.assertEqual(self.erros_invasor[:10], [], f"{len(self.erros_invasor)} respostas fora da opcao")

    def test_vitima_resposta_e_da_opcao(self):
        self.assertEqual(self.erros_vitima[:10], [], f"{len(self.erros_vitima)} problemas")

    def test_chaves_existem_em_todos_os_idiomas(self):
        faltando = {cod: sorted(k for k in self.chaves if k not in d) for cod, d in idiomas_completos().items()}
        faltando = {cod: ks for cod, ks in faltando.items() if ks}
        self.assertEqual({cod: ks[:5] for cod, ks in faltando.items()}, {},
                         f"chaves faltando: { {c: len(k) for c, k in faltando.items()} }")

    def test_sem_chaves_orfas(self):
        base = idiomas()["pt-BR"]
        orfas = {cod: sorted(k for k in d if k != "_base" and k not in base) for cod, d in idiomas().items()}
        orfas = {cod: ks for cod, ks in orfas.items() if ks}
        self.assertEqual({cod: ks[:5] for cod, ks in orfas.items()}, {},
                         f"chaves que o pt-BR nao tem: { {c: len(k) for c, k in orfas.items()} }")


if __name__ == "__main__":
    unittest.main()
