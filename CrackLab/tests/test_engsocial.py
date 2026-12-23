"""Engenharia social: conversas coerentes e impostor em segredo.

Joga, pela API, todos os caminhos das conversas (lado Invasor e lado
Vitima, todos os niveis): a resposta do bot tem que ser a da opcao
escolhida, e nada do que chega ao navegador pode dizer quem e o impostor
antes da hora. Rodar da raiz do repositorio, com o servidor ja compilado:

    python3 -m unittest discover -s CrackLab/tests
"""
import collections
import itertools
import json
import re
import unittest

from conversas import INTERNA, chaves_internas, codigo
from servidor import Servidor, idiomas, idiomas_completos

SUFIXOS_IMPOSTOR = {"desvia", "responde", "pressiona", "obrigado"}
CODIGO = re.compile(r"^se\.c\.[0-9a-f]{8}$")


def interna(cod):
    """Chave interna de um codigo da API (ele mesmo, se nao for um codigo conhecido)."""
    return INTERNA.get(cod, cod)


def opcao(opcoes, k):
    """Posicao na tela (o 'slot' da API) da opcao k do roteiro."""
    return next(o["slot"] for o in opcoes if interna(o["chave"]).endswith(f".op{k}"))


class TestEngenhariaSocial(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.chaves = set()
        cls.erros_invasor = []
        cls.erros_vitima = []
        cls.srv = Servidor().__enter__()
        cls.addClassCleanup(cls.srv.__exit__, None, None, None)
        cls._jogar_invasor(cls.srv)
        cls._jogar_vitima(cls.srv)

    # ------------------------------ INVASOR ------------------------------
    @classmethod
    def _jogar_invasor(cls, srv):
        for persona, nivel in itertools.product(range(3), range(4)):
            for caminho in itertools.product(range(3), repeat=4):
                s = srv.post("/api/se/invasor/iniciar", {"dificuldade": nivel, "persona": persona})
                sessao = s["sessao"]
                for k in caminho:
                    if s.get("fim"):
                        break
                    cls.chaves.update(o["chave"] for o in s["opcoes"])
                    escolhida = next(o["chave"] for o in s["opcoes"] if interna(o["chave"]).endswith(f".op{k}"))
                    r = srv.post("/api/se/invasor/responder", {"sessao": sessao, "slot": opcao(s["opcoes"], k)})
                    cls.chaves.update((r["enviada"], r["resposta"]))
                    if r["enviada"] != escolhida:
                        cls.erros_invasor.append((interna(escolhida), interna(r["enviada"])))
                    if not r["fim"]:
                        humor = "desconfia" if r["desconfiada"] else "calma"
                        if interna(r["resposta"]) != f"{interna(r['enviada'])}.{humor}":
                            cls.erros_invasor.append((interna(r["enviada"]), interna(r["resposta"])))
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
        for k in caminho:
            c = estado["contatos"][contato]
            if estado.get("fim") or not c["mensagem"]:
                return estado
            base = cls._base_da_mensagem(interna(c["mensagem"]))
            cls.chaves.add(c["mensagem"])
            cls.chaves.update(o["chave"] for o in c["opcoes"])
            if sorted(interna(o["chave"]) for o in c["opcoes"]) != [f"{base}.op{i}" for i in range(3)]:
                cls.erros_vitima.append(("opcoes nao sao da mensagem", base, c["opcoes"]))
            r = srv.post("/api/se/vitima/responder", {"sessao": sessao, "contato": contato, "slot": opcao(c["opcoes"], k)})
            cls.chaves.add(r["enviada"])
            enviada = interna(r["enviada"])
            if enviada != f"{base}.op{k}":
                cls.erros_vitima.append(("enviada errada", base, k, enviada))
            if r["resposta"]:
                cls.chaves.add(r["resposta"])
                resposta = interna(r["resposta"])
                sufixo = resposta[len(enviada) + 1:]
                esperado = SUFIXOS_IMPOSTOR if base.startswith("se.v.imp.") else {"r"}
                if not resposta.startswith(enviada + ".") or sufixo not in esperado:
                    cls.erros_vitima.append(("resposta nao e da opcao", enviada, resposta))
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
                impostor = next(i for i, c in enumerate(s["contatos"]) if interna(c["mensagem"]).startswith("se.v.imp."))
                for c in range(4):
                    if c != impostor and faltam_verdadeiro[c]:
                        s = cls._conversar(srv, sessao, s, c, faltam_verdadeiro[c].pop())
                if faltam_impostor[impostor]:
                    cls._conversar(srv, sessao, s, impostor, faltam_impostor[impostor].pop())

    # ------------------------------ coerencia ------------------------------
    def test_invasor_resposta_e_da_opcao(self):
        self.assertEqual(self.erros_invasor[:10], [], f"{len(self.erros_invasor)} respostas fora da opcao")

    def test_vitima_resposta_e_da_opcao(self):
        self.assertEqual(self.erros_vitima[:10], [], f"{len(self.erros_vitima)} problemas")

    def test_slot_invalido_nao_mexe_na_partida(self):
        for rota, corpo in (("vitima", {"contato": 2}), ("invasor", {})):
            s = self.srv.post(f"/api/se/{rota}/iniciar", {"dificuldade": 1})
            for slot in (-1, 3, 99, 2**31, -2**63):
                with self.subTest(rota=rota, slot=slot):
                    status, erro = self.srv.post_status(f"/api/se/{rota}/responder", {"sessao": s["sessao"], "slot": slot, **corpo})
                    self.assertEqual((status, erro), (409, {"erro": "invalido"}))
            r = self.srv.post(f"/api/se/{rota}/responder", {"sessao": s["sessao"], "slot": 0, **corpo})
            alvo = s["contatos"][2] if rota == "vitima" else s
            self.assertEqual(r["enviada"], alvo["opcoes"][0]["chave"])

    # ------------------------------ segredo ------------------------------
    def test_api_nao_diz_quem_e_o_impostor(self):
        """Antes do fim, os contatos so diferem no nome e no texto das falas."""
        for i in range(200):
            s = self.srv.post("/api/se/vitima/iniciar", {"dificuldade": i % 4})
            self.assertNotIn("impostor", s)
            formas = set()
            for c in s["contatos"]:
                for cod in (c["mensagem"], *(o["chave"] for o in c["opcoes"])):
                    self.assertRegex(cod, CODIGO)
                self.assertEqual([o["slot"] for o in c["opcoes"]], [0, 1, 2])
                formas.add(json.dumps({**c, "id": 0, "nome": "", "mensagem": "", "opcoes": [sorted(o) for o in c["opcoes"]]}))
            self.assertEqual(len(formas), 1, formas)

    def test_falas_so_por_codigo_ate_o_fim(self):
        for nivel, contato in itertools.product(range(4), range(4)):
            s = self.srv.post("/api/se/vitima/iniciar", {"dificuldade": nivel})
            for passo in range(3):
                r = self.srv.post_status("/api/se/vitima/responder", {"sessao": s["sessao"], "contato": contato, "slot": passo})[1]
                if "erro" in r or r["fim"]:
                    break
                self.assertNotIn("impostor", r)
                for cod in (r["enviada"], r["resposta"], *(c["mensagem"] for c in r["contatos"])):
                    if cod is not None:
                        self.assertRegex(cod, CODIGO)

    def test_posicao_das_opcoes_nao_da_a_resposta(self):
        """Qualquer opcao do roteiro aparece em qualquer posicao, com o mesmo numero."""
        vezes = collections.Counter()
        for _ in range(150):
            s = self.srv.post("/api/se/invasor/iniciar", {"dificuldade": 0, "persona": 0})
            v = self.srv.post("/api/se/vitima/iniciar", {"dificuldade": 0})
            for opcoes in (s["opcoes"], v["contatos"][0]["opcoes"]):
                self.assertEqual([o["slot"] for o in opcoes], [0, 1, 2])
                vezes.update((o["slot"], interna(o["chave"])[-1]) for o in opcoes)
        self.assertEqual(len(vezes), 9)
        self.assertGreater(min(vezes.values()), 60)   # esperado: 100 cada (5 desvios-padrao)

    def test_idiomas_nao_dizem_quem_e_o_impostor(self):
        """As falas estao nos arquivos so pelo codigo, em ordem que nao separa os papeis."""
        for cod, d in idiomas().items():
            with self.subTest(idioma=cod):
                self.assertEqual([k for k in d if codigo(k) in INTERNA], [])
                falas = [k for k in d if k.startswith("se.c.")]
                self.assertTrue(falas)
                self.assertEqual(falas, sorted(falas))
                self.assertEqual([k for k in falas if k not in INTERNA], [])

    # ------------------------------ textos ------------------------------
    def test_codigos_sem_colisao(self):
        chaves = list(chaves_internas())
        self.assertEqual(len(chaves), 278)
        self.assertEqual(len(INTERNA), len(set(chaves)))
        self.assertEqual({k for k in self.chaves if CODIGO.match(k)} - set(INTERNA), set())

    def test_chaves_existem_em_todos_os_idiomas(self):
        todas = self.chaves | set(INTERNA)
        faltando = {cod: sorted(interna(k) for k in todas if k not in d) for cod, d in idiomas_completos().items()}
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
