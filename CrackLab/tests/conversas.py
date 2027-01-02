"""Falas do modo Engenharia Social: codigo neutro <-> chave interna.

O servidor monta cada fala com uma chave interna ("se.v.imp.mae.0.o" = 1a
mensagem do impostor que se passa pela mae), mas ela diria ao navegador quem
e o impostor. Por isso a API manda, e os arquivos de idioma tem, so o codigo:
"se.c." + FNV-1a de 32 bits da chave interna.

Para traduzir ou revisar as falas, liste-as com a chave ao lado:

    python3 CrackLab/tests/conversas.py pt-BR
"""
import sys

CONTATOS = ("mae", "irmao", "amiga", "suporte", "pai", "socia", "cliente", "contador", "banco", "entrega")
PERSONAS = ("primo", "suporte", "colega")


def codigo(chave):
    h = 0x811C9DC5
    for b in chave.encode():
        h = ((h ^ b) * 0x01000193) & 0xFFFFFFFF
    return f"se.c.{h:08x}"


def chaves_internas():
    """Todas as falas do jogo, na ordem das conversas."""
    # respostas do impostor a cada opcao: [passo][opcao]; o verdadeiro responde sempre ".r"
    impostor = ((("",), ("desvia", "responde"), ("pressiona",)),
                (("obrigado",), ("desvia", "responde"), ("pressiona",)),
                (("obrigado",), ("pressiona",), ("desvia", "responde")))
    for c in CONTATOS:
        for passo, opcoes in enumerate(impostor):
            base = f"se.v.imp.{c}.{passo}"
            yield from (f"{base}.o", f"{base}.s")   # mensagem obvia (niveis baixos) e sutil
            for i, respostas in enumerate(opcoes):
                yield f"{base}.op{i}"
                yield from (f"{base}.op{i}.{r}" for r in respostas if r)
        # .u = pista falsa dos bots experientes; papo = conversa fiada, igual para o impostor e o verdadeiro
        for base in (f"se.v.gen.{c}.0", f"se.v.gen.{c}.0.u", f"se.v.gen.{c}.1", f"se.v.papo.{c}.0", f"se.v.papo.{c}.1"):
            yield base
            for i in range(3):
                yield from (f"{base}.op{i}", f"{base}.op{i}.r")
    for p in PERSONAS:
        for passo in ("0", "1", "p0", "2", "p1", "3"):   # p0 e p1 = conversa fiada (muito dialogo)
            for i in range(3):
                yield f"se.i.{p}.{passo}.op{i}"
                if passo != "3":   # depois do ultimo pedido vem o desfecho (se.i.fim.*)
                    yield from (f"se.i.{p}.{passo}.op{i}.calma", f"se.i.{p}.{passo}.op{i}.desconfia")


INTERNA = {codigo(k): k for k in chaves_internas()}   # codigo -> chave interna


if __name__ == "__main__":
    from servidor import idiomas
    textos = idiomas()[sys.argv[1] if len(sys.argv) > 1 else "pt-BR"]
    for chave in chaves_internas():
        if codigo(chave) in textos:   # as variantes (pt-PT, en-GB, es) so tem o que muda
            print(codigo(chave), chave, textos[codigo(chave)], sep="\t")
