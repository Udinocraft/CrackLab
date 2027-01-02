"""Engenharia social: conversas coerentes, ajustes respeitados e impostor em segredo.

Joga, pela API, as conversas dos dois lados, em todos os niveis e com
todos os contatos, alvos e tamanhos de dialogo: a resposta do bot tem que
ser a da opcao escolhida, e nada do que chega ao navegador pode dizer quem
e o impostor antes da hora. Rodar da raiz do repositorio, com o servidor
ja compilado:

    python3 -m unittest discover -s CrackLab/tests
"""
import collections
import itertools
import json
import random
import re
import unittest

from conversas import CONTATOS, INTERNA, PERSONAS, chaves_internas, codigo
from servidor import Servidor, idiomas, idiomas_completos

SUFIXOS_IMPOSTOR = {"desvia", "responde", "pressiona", "obrigado"}
CODIGO = re.compile(r"^se\.c\.[0-9a-f]{8}$")

# Etapas das conversas com pouco, normal e muito dialogo (p0 e p1 = conversa fiada)
ETAPAS_IMPOSTOR = (["0", "2"], ["0", "1", "2"], ["0", "p0", "1", "p1", "2"])
ETAPAS_VERDADEIRO = (["0"], ["0", "1"], ["0", "p0", "1", "p1"])
ETAPAS_INVASOR = ({"primo": ["0", "2", "3"], "suporte": ["0", "1", "3"], "colega": ["0", "2", "3"]},
                  dict.fromkeys(PERSONAS, ["0", "1", "2", "3"]),
                  dict.fromkeys(PERSONAS, ["0", "1", "p0", "2", "p1", "3"]))


def interna(cod):
    """Chave interna de um codigo da API (ele mesmo, se nao for um codigo conhecido)."""
    return INTERNA.get(cod, cod)


def opcao(opcoes, k):
    """Posicao na tela (o 'slot' da API) da opcao k do roteiro."""
    return next(o["slot"] for o in opcoes if interna(o["chave"]).endswith(f".op{k}"))


def achar_impostor(contatos):
    """Posicao do impostor: so o teste, que sabe a chave interna de cada codigo, consegue."""
    return next(i for i, c in enumerate(contatos) if interna(c["mensagem"]).startswith("se.v.imp."))


def etapa(chave):
    """"se.v.imp.mae.1.s" -> "1"; "se.v.papo.mae.0" -> "p0"; "se.i.primo.p0.op2" -> "p0"."""
    partes = interna(chave).split(".")
    return partes[3] if partes[1] == "i" else ("p" if partes[2] == "papo" else "") + partes[4]


class TestEngenhariaSocial(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.chaves = set()
        cls.erros_invasor = []
        cls.erros_vitima = []
        cls.srv = Servidor().__enter__()
        cls.addClassCleanup(cls.srv.__exit__, None, None, None)
        cls.social = cls.srv.get("/api/estado")["social"]
        cls.dificuldades = cls.srv.get("/api/estado")["dificuldades"]
        cls._jogar_invasor(cls.srv)
        cls._jogar_vitima(cls.srv)
        cls._jogar_vitima_com_ajustes(cls.srv)

    # ------------------------------ INVASOR ------------------------------
    @classmethod
    def _jogar_invasor(cls, srv):
        longos = random.Random(2027).sample(list(itertools.product(range(3), repeat=6)), 60)
        caminhos = [({"contatos": 10, "dialogo": 0}, list(itertools.product(range(3), repeat=3))),
                    ({}, list(itertools.product(range(3), repeat=4))),
                    ({"contatos": 10, "dialogo": 2}, longos + [(k,) * 6 for k in range(3)])]
        for (dialogo, (ajustes, lista)), persona, nivel in itertools.product(enumerate(caminhos), range(3), range(4)):
            for caminho in lista:
                s = srv.post("/api/se/invasor/iniciar", {"dificuldade": nivel, "persona": persona, **ajustes})
                cls._conversar_invasor(srv, s, caminho, ETAPAS_INVASOR[dialogo][PERSONAS[persona]])

    @classmethod
    def _conversar_invasor(cls, srv, s, caminho, etapas):
        """Joga ate o fim; devolve a ultima resposta."""
        sessao = s["sessao"]
        if s["totalPassos"] != len(etapas):
            cls.erros_invasor.append(("total de passos", s["totalPassos"], etapas))
        for k, esperada in zip(caminho, etapas):
            if s["fim"]:
                break
            cls.chaves.update(o["chave"] for o in s["opcoes"])
            if {etapa(o["chave"]) for o in s["opcoes"]} != {esperada}:
                cls.erros_invasor.append(("etapa errada", esperada, [interna(o["chave"]) for o in s["opcoes"]]))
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
        if not s["fim"]:
            cls.erros_invasor.append(("nao acabou", caminho, etapas))
        return s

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
                impostor = achar_impostor(s["contatos"])
                for c in range(4):
                    if c != impostor and faltam_verdadeiro[c]:
                        s = cls._conversar(srv, sessao, s, c, faltam_verdadeiro[c].pop())
                if faltam_impostor[impostor]:
                    cls._conversar(srv, sessao, s, impostor, faltam_impostor[impostor].pop())

    @classmethod
    def _jogar_vitima_com_ajustes(cls, srv):
        """Os dez contatos, com pouco e com muito dialogo: cada um e o impostor tres vezes
        em cada nivel e responde com a 1a, com a 2a e com a 3a opcao do comeco ao fim."""
        for dialogo, nivel in itertools.product((0, 2), range(4)):
            faltam_impostor = {nome: [0, 1, 2] for nome in CONTATOS}
            faltam_verdadeiro = {nome: [0, 1, 2] for nome in CONTATOS}
            while any(faltam_impostor.values()):
                s = srv.post("/api/se/vitima/iniciar", {"dificuldade": 0, "contatos": 10, "inteligencia": nivel, "dialogo": dialogo})
                sessao, nomes, impostor = s["sessao"], [c["nome"] for c in s["contatos"]], achar_impostor(s["contatos"])
                for c, nome in enumerate(nomes):
                    if c != impostor and faltam_verdadeiro[nome]:
                        s = cls._conversar(srv, sessao, s, c, [faltam_verdadeiro[nome].pop()] * 4)
                if faltam_impostor[nomes[impostor]]:
                    cls._conversar(srv, sessao, s, impostor, [faltam_impostor[nomes[impostor]].pop()] * 5)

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
        for i in range(240):
            ajustes = {"contatos": i % 11, "inteligencia": i % 5 - 1, "dialogo": i % 3} if i % 2 else {}
            s = self.srv.post("/api/se/vitima/iniciar", {"dificuldade": i % 4, **ajustes})
            self.assertNotIn("impostor", s)
            formas = set()
            for c in s["contatos"]:
                for cod in (c["mensagem"], *(o["chave"] for o in c["opcoes"])):
                    self.assertRegex(cod, CODIGO)
                self.assertEqual([o["slot"] for o in c["opcoes"]], [0, 1, 2])
                formas.add(json.dumps({**c, "id": 0, "nome": "", "mensagem": "", "opcoes": [sorted(o) for o in c["opcoes"]]}))
            self.assertEqual(len(formas), 1, formas)

    def test_falas_so_por_codigo_ate_o_fim(self):
        for nivel, contato, ajustes in itertools.product(range(4), range(4), ({}, {"contatos": 10, "dialogo": 2})):
            s = self.srv.post("/api/se/vitima/iniciar", {"dificuldade": nivel, **ajustes})
            for passo in range(5):
                r = self.srv.post_status("/api/se/vitima/responder", {"sessao": s["sessao"], "contato": contato, "slot": passo % 3})[1]
                if "erro" in r or r["fim"]:
                    break
                self.assertNotIn("impostor", r)
                for cod in (r["enviada"], r["resposta"], *(c["mensagem"] for c in r["contatos"])):
                    if cod is not None:
                        self.assertRegex(cod, CODIGO)

    def test_conversa_fiada_nao_entrega_o_impostor(self):
        """Enquanto nada vazou, ela corre igual com ele e com os outros: as mesmas falas, sem aviso."""
        for opcao_papo in range(3):
            s = self.srv.post("/api/se/vitima/iniciar", {"dificuldade": 0, "contatos": 10, "dialogo": 2})
            sessao, r = s["sessao"], s
            for c, contato in enumerate(s["contatos"]):
                for passo in range(4):   # 0, p0, 1, p1
                    papo = passo % 2 == 1
                    opcoes = r["contatos"][c]["opcoes"]
                    self.assertEqual(interna(r["contatos"][c]["mensagem"]).startswith(f"se.v.papo.{contato['nome']}."), papo)
                    r = self.srv.post("/api/se/vitima/responder",
                                      {"sessao": sessao, "contato": c, "slot": opcao(opcoes, opcao_papo if papo else 1)})
                    if papo:
                        self.assertEqual((r["efeito"], r["vazamentos"], r["fim"]), ("ok", 0, False))
                        self.assertEqual(interna(r["resposta"]), f"{interna(r['enviada'])}.r")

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

    # ------------------------------ ajustes: Vitima ------------------------------
    def vitima(self, dificuldade=0, **ajustes):
        return self.srv.post("/api/se/vitima/iniciar", {"dificuldade": dificuldade, **{"contatos": 10, **ajustes}})

    def test_pagina_anterior_joga_como_antes(self):
        """Sem os campos novos (pagina aberta antes da atualizacao): os quatro contatos de sempre e a Marina."""
        for dif in range(4):
            v = self.srv.post("/api/se/vitima/iniciar", {"dificuldade": dif})
            self.assertEqual(([c["nome"] for c in v["contatos"]], v["nivel"]), (["mae", "irmao", "amiga", "suporte"], dif))
            i = self.srv.post("/api/se/invasor/iniciar", {"dificuldade": dif, "alvo": 3})
            self.assertEqual((i["alvo"], i["sorteado"], i["totalPassos"], i["nivel"]), ("marina", False, 4, dif))

    def test_quantos_contatos(self):
        padrao = [d["contatos"] for d in self.dificuldades]
        self.assertEqual(padrao, sorted(set(padrao)))   # quanto mais dificil, mais contatos
        self.assertEqual((self.social["contatosMin"], self.social["contatosMax"]), (3, len(CONTATOS)))
        for dif in range(4):
            for pedido, vem in ((0, padrao[dif]), (-5, padrao[dif]), (1, 3), (3, 3), (7, 7), (10, 10), (11, 10), (2**40, 10)):
                with self.subTest(dificuldade=dif, pedido=pedido):
                    nomes = [c["nome"] for c in self.vitima(dif, contatos=pedido)["contatos"]]
                    self.assertEqual((len(nomes), len(set(nomes))), (vem, vem))
                    self.assertLessEqual(set(nomes), set(CONTATOS))

    def test_contatos_e_impostor_sorteados(self):
        nomes, lugares = collections.Counter(), collections.Counter()
        for _ in range(300):
            contatos = self.vitima(contatos=3)["contatos"]
            nomes.update(c["nome"] for c in contatos)
            lugares[achar_impostor(contatos)] += 1
        self.assertEqual((len(nomes), len(lugares)), (len(CONTATOS), 3))
        self.assertGreater(min(nomes.values()), 50)     # esperado: 90 cada (5 desvios-padrao)
        self.assertGreater(min(lugares.values()), 59)   # esperado: 100 cada

    def test_contato_que_nao_esta_na_partida(self):
        s = self.vitima(contatos=3)
        for rota, contato in itertools.product(("responder", "verificar", "denunciar"), (-1, 3, 9, 10, 2**40)):
            with self.subTest(rota=rota, contato=contato):
                r = self.srv.post_status(f"/api/se/vitima/{rota}", {"sessao": s["sessao"], "contato": contato, "slot": 0})
                self.assertEqual(r, (400, {"erro": "contato"}))

    def test_inteligencia_e_dificuldade_sao_independentes(self):
        """A dificuldade da as chances do jogador; a inteligencia, o capricho do golpista."""
        for dif, pedida in itertools.product(range(4), range(-1, 5)):
            with self.subTest(dificuldade=dif, inteligencia=pedida):
                s = self.vitima(dif, inteligencia=pedida)
                nivel = pedida if 0 <= pedida <= 3 else dif
                self.assertEqual((s["nivel"], s["verificacoes"], s["vidas"]), (nivel, (3, 2, 1, 1)[dif], (2, 2, 1, 1)[dif]))
                for c in s["contatos"]:
                    chave = interna(c["mensagem"])
                    if chave.startswith("se.v.imp."):
                        self.assertTrue(chave.endswith(".s" if nivel > 0 else ".o"), chave)
                    else:
                        self.assertEqual(chave.endswith(".0.u"), nivel == 3, chave)   # pista falsa

    def test_dialogo_muda_o_tamanho_das_conversas(self):
        for pedido, nivel in itertools.product((-1, 0, 1, 2, 3), range(4)):
            dialogo = pedido if 0 <= pedido <= 2 else 1
            s = self.vitima(dialogo=pedido, inteligencia=nivel)
            sessao, impostor = s["sessao"], achar_impostor(s["contatos"])
            for c in range(10):
                etapas = []
                while not s["contatos"][c]["acabou"]:
                    contato = s["contatos"][c]
                    etapas.append(etapa(contato["mensagem"]))
                    if c == impostor and etapas[-1] in "012":   # o nivel medio so e convincente no comeco
                        sutil = nivel >= 2 or (nivel == 1 and etapas[-1] == "0")
                        self.assertTrue(interna(contato["mensagem"]).endswith(".s" if sutil else ".o"))
                    s = self.srv.post("/api/se/vitima/responder",
                                      {"sessao": sessao, "contato": c, "slot": opcao(contato["opcoes"], 1)})
                self.assertEqual(etapas, (ETAPAS_IMPOSTOR if c == impostor else ETAPAS_VERDADEIRO)[dialogo])
                self.assertIsNone(s["contatos"][c]["mensagem"])

    def test_contar_demais_ao_impostor_derruba(self):
        """Com muito dialogo: depois do e-mail do painel, um habito contado na conversa fiada basta."""
        for entrega_email in (True, False):
            s = self.vitima(dialogo=2)
            impostor = achar_impostor(s["contatos"])
            r = s
            for k in (0, 0, 0 if entrega_email else 2, 0):   # 0, p0, 1 (pede o e-mail), p1 (sonda um habito)
                self.assertFalse(r["fim"])
                r = self.srv.post("/api/se/vitima/responder", {"sessao": s["sessao"], "contato": impostor,
                                                               "slot": opcao(r["contatos"][impostor]["opcoes"], k)})
            self.assertEqual((r["fim"], r["vazamentos"], r["efeito"]), (True, 2, "vaza_info") if entrega_email else (False, 0, "ok"))
            if entrega_email:
                self.assertEqual((r["venceu"], r["motivo"], r["impostor"]), (False, "info", impostor))

    # ------------------------------ ajustes: Invasor ------------------------------
    def invasor(self, dificuldade=0, **ajustes):
        return self.srv.post("/api/se/invasor/iniciar", {"dificuldade": dificuldade, **{"contatos": 10, **ajustes}})

    def test_alvo_escolhido_em_easy_e_ok(self):
        nomes = [a["nome"] for a in self.social["alvos"]]
        self.assertEqual(len(set(nomes)), 10)
        for dif, contatos in itertools.product((0, 1), (0, 3, 10)):
            n = contatos or self.dificuldades[dif]["contatos"]
            self.assertFalse(self.dificuldades[dif]["sorteiaAlvo"])
            for pedido in (*range(n), -1, n, 99):
                s = self.invasor(dif, contatos=contatos, alvo=pedido)
                self.assertEqual((s["alvo"], s["sorteado"]), (nomes[pedido] if 0 <= pedido < n else "marina", False))

    def test_alvo_sorteado_em_hard_e_ultra_hard(self):
        """O pedido nao escolhe: qualquer um dos que participam pode sair, com a mesma chance."""
        nomes = [a["nome"] for a in self.social["alvos"]]
        for dif, contatos in ((2, 0), (3, 0), (2, 3), (3, 5)):
            with self.subTest(dificuldade=dif, contatos=contatos):
                n = contatos or self.dificuldades[dif]["contatos"]
                self.assertTrue(self.dificuldades[dif]["sorteiaAlvo"])
                saiu = collections.Counter()
                for _ in range(40 * n):
                    s = self.invasor(dif, contatos=contatos, alvo=1)
                    self.assertTrue(s["sorteado"])
                    saiu[s["alvo"]] += 1
                self.assertEqual(set(saiu), set(nomes[:n]))
                self.assertGreater(min(saiu.values()), 10)   # esperado: 40 cada (5 desvios-padrao)

    def test_alvo_mais_dificil_desconfia_mais(self):
        """O ranking da tela vale: a mesma mensagem pesa mais com quem esta acima nele."""
        alvos = sorted(enumerate(self.social["alvos"]), key=lambda a: a[1]["resistencia"])
        self.assertEqual(len({a["resistencia"] for _, a in alvos}), 10)
        for nivel, peso in enumerate((0.6, 1.0, 1.4, 1.8)):
            suspeitas = {}
            for i, alvo in alvos:
                s = self.invasor(alvo=i, inteligencia=nivel)
                self.assertEqual((s["alvo"], s["nivel"]), (alvo["nome"], nivel))
                r = self.srv.post("/api/se/invasor/responder", {"sessao": s["sessao"], "slot": opcao(s["opcoes"], 1)})
                suspeitas[alvo["nome"]] = r["suspeita"]
            self.assertEqual(list(suspeitas.values()), sorted(set(suspeitas.values())))
            self.assertAlmostEqual(suspeitas["marina"], 16 * peso, 3)   # a Marina e a referencia: como antes dos outros alvos

    def test_conversa_natural_ganha_confianca(self):
        """Em qualquer dialogo, com qualquer alvo, quem so e natural nunca ouve um "nao confio em voce"."""
        for dialogo, persona, nivel, alvo in itertools.product(range(3), range(3), range(4), range(10)):
            s = self.invasor(persona=persona, inteligencia=nivel, alvo=alvo, dialogo=dialogo)
            r = self._conversar_invasor(self.srv, s, (0,) * 6, ETAPAS_INVASOR[dialogo][PERSONAS[persona]])
            with self.subTest(dialogo=dialogo, persona=persona, nivel=nivel, alvo=alvo):
                self.assertIn(r["motivo"], ("sucesso",) if r["suspeita"] < 45 else ("sucesso", "verificou"))
        self.assertEqual(self.erros_invasor[:10], [])

    def test_conversa_descuidada_nao_convence(self):
        """Nem o alvo mais facil, com o bot iniciante, entrega o codigo a quem so se descuida."""
        for dialogo, persona in itertools.product(range(3), range(3)):
            s = self.invasor(persona=persona, alvo=1, dialogo=dialogo)
            r = self._conversar_invasor(self.srv, s, (2,) * 6, ETAPAS_INVASOR[dialogo][PERSONAS[persona]])
            self.assertEqual((r["venceu"], r["motivo"]), (False, "recusou"))

    # ------------------------------ textos ------------------------------
    def test_codigos_sem_colisao(self):
        chaves = list(chaves_internas())
        self.assertEqual(len(chaves), 754)
        self.assertEqual(len(INTERNA), len(set(chaves)))
        self.assertEqual({k for k in self.chaves if CODIGO.match(k)} - set(INTERNA), set())

    def test_toda_fala_escrita_aparece_no_jogo(self):
        """Menos a desconfianca logo na 1a mensagem educada ou apressada: uma so nao chega ao limite."""
        cedo = {f"se.i.{p}.0.op{k}.desconfia" for p in PERSONAS for k in (0, 1)}
        self.assertEqual(sorted(set(INTERNA.values()) - {interna(k) for k in self.chaves} - cedo), [])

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
