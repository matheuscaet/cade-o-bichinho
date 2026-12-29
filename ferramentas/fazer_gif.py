#!/usr/bin/env python3
"""
Monta o GIF de demonstração a partir dos quadros do simulador.
Mostra embaixo uma legenda com o que o jogo está falando e um círculo onde o "dedo" toca.

    cd simulador && ./sim demo saida
    python3 ../ferramentas/fazer_gif.py saida ../docs/demo.gif [quadro_inicial quadro_final]
"""
import os, sys
from PIL import Image, ImageDraw, ImageFont

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gerar_assets as g

TEXTO = {}
for bid, nome, art, _, ono in g.BICHOS:
    TEXTO[bid] = nome
    TEXTO["som_" + bid] = ("(" + ono[6:] + ")") if ono and ono.startswith("synth:") else (ono or "")
for letra, _, _ in g.LETRAS:
    TEXTO["letra_" + letra.lower()] = letra
for fid, t in g.FRASES:
    TEXTO[fid] = t
TEXTO.update({"fx_pop": "♪", "fx_boing": "(boing)", "fx_festa": "♪♫", "fx_brilho": "✨", "fx_whoosh": "(vush)", "fx_menu": "♪"})
TEXTO["som_leao"] = "(rugido)"
TEXTO["som_elefante"] = "(tromba)"
TEXTO["som_passarinho"] = "piu piu piu"
TEXTO["som_abelha"] = "zzzzz"
TEXTO["som_peixe"] = "(bolhas)"
TEXTO["som_urso"] = "(urro)"


def legenda(frase):
    if frase == "-":
        return ""
    partes = [TEXTO.get(p, p) for p in frase.split("+")]
    partes = [p for p in partes if p and p not in ("♪", "♪♫", "✨")]
    s = " ".join(partes)
    return s.replace("? ", "? ").replace(" ,", ",")


def main():
    pasta, saida = sys.argv[1], sys.argv[2]
    ini = int(sys.argv[3]) if len(sys.argv) > 3 else 0
    fim = int(sys.argv[4]) if len(sys.argv) > 4 else 10 ** 9
    ESC = float(os.environ.get("ESCALA", "1.25"))
    PULO = int(os.environ.get("PULO", "2"))  # usa 1 de cada PULO quadros
    W, H = int(320 * ESC), int(240 * ESC)
    BARRA = int(36 * ESC)
    fonte = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", int(15 * ESC))
    quadros = []
    for linha in open(os.path.join(pasta, "quadros.txt")):
        n, estado, frase, tx, ty, bril = linha.split()
        n = int(n)
        if n < ini or n > fim or n % PULO:
            continue
        im = Image.open(os.path.join(pasta, "q%05d.ppm" % n)).resize((W, H), Image.LANCZOS)
        tela = Image.new("RGB", (W, H + BARRA), (40, 34, 52))
        tela.paste(im, (0, 0))
        d = ImageDraw.Draw(tela, "RGBA")
        tx, ty = int(tx), int(ty)
        if tx >= 0:
            x, y = tx * ESC, ty * ESC
            d.ellipse([x - 14 * ESC, y - 14 * ESC, x + 14 * ESC, y + 14 * ESC], fill=(255, 255, 255, 110), outline=(80, 60, 110, 220), width=3)
        t = legenda(frase)
        if t:
            d.text((W // 2, H + BARRA // 2), t, font=fonte, fill=(255, 255, 255), anchor="mm")
        quadros.append(tela.convert("P", palette=Image.ADAPTIVE, colors=96))
    quadros[0].save(saida, save_all=True, append_images=quadros[1:], duration=66 * PULO, loop=0, optimize=True)
    print("%d quadros -> %s (%.1f MB)" % (len(quadros), saida, os.path.getsize(saida) / 1e6))


if __name__ == "__main__":
    main()
