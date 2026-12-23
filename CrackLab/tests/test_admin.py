"""Modo Administrador: bot vitima x bot invasor, com aposta.

Rodar da raiz do repositorio, com o servidor ja compilado:

    python3 -m unittest discover -s CrackLab/tests
"""
import itertools
import re
import unittest

from conversas import INTERNA
from servidor import Servidor, idiomas_completos

ROTA = "/api/adm/partida"
FORCA, SQLI, DOS, SOCIAL = range(4)
BANCO = 0
RUST, JS = 3, 6
CHAVE = re.compile(r"^(se|ad)\.[a-z0-9_.]+$")


def chaves_em(valor, saida):
    """Junta toda string do roteiro que tem cara de chave de idioma."""
    if isinstance(valor, dict):
        for v in valor.values():
            chaves_em(v, saida)
    elif isinstance(valor, list):
        for v in valor:
            chaves_em(v, saida)
    elif isinstance(valor, str) and CHAVE.match(valor):
        saida.add(valor)


class TestAdministrador(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.srv = Servidor().__enter__()

    @classmethod
    def tearDownClass(cls):
        cls.srv.__exit__(None, None, None)

    def jogar(self, site=BANCO, linguagem=RUST, ataques=(SQLI,), aposta=-1):
        return self.srv.post(ROTA, {"usuario": "teste", "site": site, "linguagem": linguagem,
                                    "ataques": list(ataques), "aposta": aposta})

    def test_rejeita_configuracao_invalida(self):
        base = {"usuario": "teste", "site": 0, "linguagem": 0, "ataques": [SQLI], "aposta": -1}
        ruins = [
            {"site": 6}, {"site": -1}, {"linguagem": 9}, {"linguagem": -1},
            {"ataques": []}, {"ataques": [0, 1, 2]}, {"ataques": [SQLI, SQLI]}, {"ataques": [4]},
            {"aposta": 2},
        ]
        for mudanca in ruins:
            with self.subTest(mudanca=mudanca):
                status, corpo = self.srv.post_status(ROTA, {**base, **mudanca})
                self.assertEqual(status, 400, corpo)
        sem_ataques = {k: v for k, v in base.items() if k != "ataques"}
        self.assertEqual(self.srv.post_status(ROTA, sem_ataques)[0], 400)
        self.assertEqual(self.srv.post_status(ROTA, base)[0], 200)

    def test_vencedor_e_aposta(self):
        pares = [(a,) for a in range(4)] + list(itertools.combinations(range(4), 2))
        for i, (ataques, aposta) in enumerate(itertools.product(pares, (-1, 0, 1))):
            site, ling = i % 6, (i * 5) % 9
            with self.subTest(site=site, ling=ling, ataques=ataques, aposta=aposta):
                r = self.jogar(site, ling, ataques, aposta)
                self.assertEqual([a["tipo"] for a in r["ataques"]], list(ataques))
                self.assertEqual(r["invasorVenceu"], any(a["sucesso"] for a in r["ataques"]))
                if aposta == -1:
                    self.assertIsNone(r["acertou"])
                else:
                    self.assertEqual(r["acertou"], (aposta == 1) == r["invasorVenceu"])
                p = r["partida"]
                self.assertEqual(p["modo"], 2)
                self.assertEqual(p["dificuldade"], -1)
                self.assertEqual(p["ataque"], ataques[0])
                self.assertEqual(p["ataques"], list(ataques))
                self.assertEqual(p["aposta"], aposta)
                self.assertEqual(p["ataqueVenceu"], r["invasorVenceu"])
                self.assertEqual(p["venceu"], r["acertou"])
                self.assertLessEqual(r["gasto"], r["orcamento"])

    def test_conversa_social_coerente(self):
        for i in range(60):
            r = self.jogar(i % 6, i % 9, (SOCIAL,))
            a = r["ataques"][0]
            conversa = a["conversa"]
            self.assertTrue(conversa)
            for passo, m in enumerate(conversa):
                enviada = INTERNA.get(m["enviada"], m["enviada"])
                self.assertTrue(enviada.startswith(f"se.i.{a['persona']}.{passo}.op"), m)
                if passo == len(conversa) - 1:
                    self.assertEqual(m["resposta"], f"se.i.fim.{a['motivo']}")
                else:
                    humor = "desconfia" if m["desconfiada"] else "calma"
                    self.assertEqual(INTERNA.get(m["resposta"]), f"{enviada}.{humor}")
            self.assertEqual(a["sucesso"], a["motivo"] == "sucesso")

    def test_chaves_existem(self):
        chaves = set()
        for i, ataques in enumerate(itertools.combinations(range(4), 2)):
            for k in range(8):
                chaves_em(self.jogar(k % 6, (i + k) % 9, ataques, k % 3 - 1), chaves)
        self.assertTrue(any(c.startswith("se.c.") for c in chaves))
        for codigo, textos in idiomas_completos().items():
            faltam = sorted(c for c in chaves if c not in textos)
            with self.subTest(idioma=codigo):
                self.assertEqual(faltam, [])

    def test_linguagem_com_banco_seguro_ganha_consultas_parametrizadas(self):
        r = self.jogar(BANCO, RUST, (SQLI,))
        gratis = [d for d in r["defesas"] if d["gratis"]]
        self.assertIn({"familia": SQLI, "id": 0, "custo": 0, "gratis": True}, gratis)
        r = self.jogar(BANCO, 1, (SQLI,))  # C: sem acesso seguro ao banco por padrao
        self.assertFalse(any(d["familia"] == SQLI and d["gratis"] for d in r["defesas"]))

    def test_2fa_barra_forca_bruta(self):
        vistos = 0
        for i in range(80):
            r = self.jogar(i % 6, i % 9, (FORCA,))
            a = r["ataques"][0]
            tem2fa = any(d["familia"] == FORCA and d["id"] == 2 for d in r["defesas"])
            self.assertEqual(a["doisFatores"], tem2fa)
            if tem2fa:
                vistos += 1
                self.assertFalse(a["sucesso"])
        self.assertGreater(vistos, 0)

    def test_catalogo_bate_com_a_partida(self):
        c = self.srv.get("/api/adm/catalogo")
        self.assertEqual(len(c["adequacao"]), 6)
        self.assertTrue(all(len(linha) == 9 and set(linha) <= {0, 1, 2} for linha in c["adequacao"]))
        self.assertEqual(len(c["tracos"]), 9)
        for site in range(6):
            for ling in range(9):
                with self.subTest(site=site, ling=ling):
                    r = self.jogar(site, ling, (DOS,))
                    self.assertEqual(r["adequacao"], c["adequacao"][site][ling])
                    self.assertEqual(r["tracos"], c["tracos"][ling])
        self.assertEqual(c["maxAtaques"], 2)

    def test_textos_da_tela_em_todos_os_idiomas(self):
        """Os textos da interface do modo (ad.*) existem em cada idioma completo."""
        completos = idiomas_completos()
        chaves = sorted(k for k in completos["pt-BR"]
                        if k.startswith("ad.") or k.startswith("lado.admin") or k == "placar.semAposta")
        self.assertGreater(len(chaves), 100)
        for codigo, textos in completos.items():
            with self.subTest(idioma=codigo):
                self.assertEqual([c for c in chaves if c not in textos], [])
                params = re.compile(r"\{(\w+)\}")
                trocados = [c for c in chaves if c in textos
                            and set(params.findall(textos[c])) != set(params.findall(completos["pt-BR"][c]))]
                self.assertEqual(trocados, [])

    def test_linguagem_ideal_ajuda(self):
        def vitorias_vitima(ling):
            return sum(not self.jogar(BANCO, ling, (SQLI,))["invasorVenceu"] for _ in range(300)) / 300
        rust, js = vitorias_vitima(RUST), vitorias_vitima(JS)
        self.assertGreaterEqual(rust, js + 0.10, f"Rust {rust:.2f} x JavaScript {js:.2f}")


if __name__ == "__main__":
    unittest.main()
