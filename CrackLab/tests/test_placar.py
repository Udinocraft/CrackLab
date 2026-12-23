"""Historico em cracklab_historico.txt: tamanho limitado, sem perder partidas."""
import os
import unittest

from servidor import Servidor

LIMITE = 1024 * 1024
LINHA = "v3|1790000000|0|0|0|1|0|12.3456|jogador antigo\n"


class TestHistorico(unittest.TestCase):
    def jogar(self, historico, partidas):
        """Registra 'partidas' partidas a partir do historico dado; devolve {arquivo: texto}."""
        with Servidor(historico=historico) as srv:
            for i in range(partidas):
                srv.post("/api/adm/partida", {"usuario": f"novo {i}", "site": 0, "linguagem": 0, "ataques": [0], "aposta": -1})
            arquivos = [n for n in os.listdir(srv.pasta) if n.startswith("cracklab_historico")]
            textos = {}
            for nome in arquivos:
                with open(os.path.join(srv.pasta, nome), encoding="utf-8") as f:
                    textos[nome] = f.read()
            return textos

    def test_partidas_entram_no_fim_do_arquivo(self):
        textos = self.jogar(LINHA * 3, 2)
        self.assertEqual(list(textos), ["cracklab_historico.txt"])
        linhas = textos["cracklab_historico.txt"].splitlines()
        self.assertEqual(linhas[:3], [LINHA.strip()] * 3)
        self.assertEqual([l.split("|")[0] + l.split("|")[8] for l in linhas[3:]], ["v3novo 0", "v3novo 1"])

    def test_ao_chegar_ao_limite_continua_em_outro_arquivo(self):
        antigas = (LIMITE - 200) // len(LINHA)
        textos = self.jogar(LINHA * antigas, 20)
        self.assertEqual(sorted(textos), ["cracklab_historico.1.txt", "cracklab_historico.txt"])
        for nome, texto in textos.items():
            self.assertLessEqual(len(texto.encode()), LIMITE + 200, nome)
        # nenhuma partida se perde, e a ordem continua: arquivo anterior + arquivo atual
        linhas = (textos["cracklab_historico.1.txt"] + textos["cracklab_historico.txt"]).splitlines()
        self.assertEqual(linhas[:antigas], [LINHA.strip()] * antigas)
        self.assertEqual([l.split("|")[8] for l in linhas[antigas:]], [f"novo {i}" for i in range(20)])

    def test_arquivo_antigo_ja_enorme_e_guardado_inteiro(self):
        antigas = 3 * LIMITE // len(LINHA)
        textos = self.jogar(LINHA * antigas, 1)
        self.assertEqual(textos["cracklab_historico.1.txt"], LINHA * antigas)
        self.assertEqual(textos["cracklab_historico.txt"].count("\n"), 1)


if __name__ == "__main__":
    unittest.main()
