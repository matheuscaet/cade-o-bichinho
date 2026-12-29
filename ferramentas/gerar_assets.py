#!/usr/bin/env python3
"""
Gera firmware/CadeOBichinho/assets.h e assets.cpp com:
  - desenhos dos bichinhos (Twemoji, CC-BY 4.0) em PNG com paleta
  - falas em português (espeak-ng + voz MBROLA br4) e efeitos sonoros sintetizados,
    em WAV 8 bits mono 11025 Hz

Requisitos (Linux): espeak-ng, mbrola, mbrola-br4, python3-cairosvg, Pillow
    sudo apt install espeak-ng mbrola mbrola-br4
    pip install cairosvg pillow

Uso:  python3 ferramentas/gerar_assets.py
"""
import io, math, os, random, struct, subprocess, sys, tempfile, wave
import cairosvg
from PIL import Image

AQUI = os.path.dirname(os.path.abspath(__file__))
RAIZ = os.path.dirname(AQUI)
SAIDA = os.path.join(RAIZ, "firmware", "CadeOBichinho")
SVG = os.path.join(AQUI, "twemoji")
TAXA = 11025
TAM_IMG = 120
VOZ = os.environ.get("VOZ", "mb-br4")  # sem MBROLA, use VOZ=pt-br+f3

# ---------------------------------------------------------------------
# Bichinhos: id, nome falado, artigo, emoji, onomatopeia (ou sintetizador)
# ---------------------------------------------------------------------
BICHOS = [
    ("leao",       "leão",       "o", "1f981", "synth:rugido"),
    ("gato",       "gato",       "o", "1f431", "miaaau"),
    ("cachorro",   "cachorro",   "o", "1f436", "au au!"),
    ("vaca",       "vaca",       "a", "1f42e", "muuuuuu"),
    ("porco",      "porquinho",  "o", "1f437", "óinc, óinc"),
    ("pato",       "pato",       "o", "1f986", "quá, quá, quá"),
    ("galinha",    "galinha",    "a", "1f414", "có, có, có, có"),
    ("cavalo",     "cavalo",     "o", "1f434", "pocotó, pocotó"),
    ("ovelha",     "ovelha",     "a", "1f411", "méééé"),
    ("macaco",     "macaco",     "o", "1f435", "uh uh, ah ah"),
    ("elefante",   "elefante",   "o", "1f418", "synth:tromba"),
    ("girafa",     "girafa",     "a", "1f992", None),
    ("peixe",      "peixinho",   "o", "1f41f", "synth:bolhas"),
    ("passarinho", "passarinho", "o", "1f426", "synth:piu"),
    ("sapo",       "sapo",       "o", "1f438", "croác, croác"),
    ("coelho",     "coelho",     "o", "1f430", None),
    ("urso",       "urso",       "o", "1f43b", "synth:urso"),
    ("tartaruga",  "tartaruga",  "a", "1f422", None),
    ("borboleta",  "borboleta",  "a", "1f98b", None),
    ("abelha",     "abelha",     "a", "1f41d", "synth:zumbido"),
]

# Letras: letra, como se fala, bichinho que começa com ela
LETRAS = [
    ("A", "á", "abelha"), ("B", "bê", "borboleta"), ("C", "cê", "cachorro"),
    ("E", "é", "elefante"), ("G", "gê", "gato"), ("L", "éle", "leao"),
    ("M", "ême", "macaco"), ("O", "ó", "ovelha"), ("P", "pê", "pato"),
    ("S", "ésse", "sapo"), ("T", "tê", "tartaruga"), ("U", "u", "urso"),
    ("V", "vê", "vaca"),
]

# Imagens extras (cenário e menu)
EXTRAS = [("arbusto", "1f333"), ("estrela", "2b50"), ("lua", "1f319"),
          ("brilho", "1f31f"), ("balao", "1f388"), ("folha", "1f33f")]

# Falas de ligação e frases
FRASES = [
    ("cade_o", "Cadê o"), ("cade_a", "Cadê a"),
    ("esse_e_o", "Esse é o"), ("essa_e_a", "Essa é a"),
    ("e_o", "É o"), ("e_a", "É a"),
    ("cade_letra", "Cadê a letra"), ("de", "de"),
    ("quem_faz", "Quem faz assim?"),
    ("cade_grande", "Cadê o grandão?"), ("cade_pequeno", "Cadê o pequenininho?"),
    ("e_o_grande", "Esse é o grandão!"), ("e_o_pequeno", "Esse é o pequenininho!"),
    ("isso", "Isso!"), ("muito_bem", "Muito bem!"), ("parabens", "Parabéns!"),
    ("oba", "Ôba!"), ("achou", "Achou!"), ("achou_todos", "Achou todos! Muito bem!"),
    ("tchau", "Tchau! Hora de descansar."),
    ("jogo_livre", "Toca e brinca!"), ("jogo_cade", "Cadê o bichinho?"),
    ("jogo_som", "Quem faz esse som?"), ("jogo_esconde", "Esconde-esconde!"),
    ("jogo_letra", "Cadê a letra?"), ("jogo_tamanho", "Grande e pequeno!"),
    ("ola", "Olá! Vamos brincar?"),
]

# ---------------------------------------------------------------------
# Áudio
# ---------------------------------------------------------------------
def tts(texto, velocidade=112, tom=65):
    with tempfile.NamedTemporaryFile(suffix=".wav", delete=False) as f:
        nome = f.name
    subprocess.run(["espeak-ng", "-v", VOZ, "-s", str(velocidade), "-p", str(tom), "-w", nome, texto],
                   check=True, stderr=subprocess.DEVNULL)
    w = wave.open(nome)
    taxa, n, larg, canais = w.getframerate(), w.getnframes(), w.getsampwidth(), w.getnchannels()
    bruto = w.readframes(n)
    w.close()
    os.unlink(nome)
    assert larg == 2
    amostras = struct.unpack("<%dh" % (len(bruto) // 2), bruto)[::canais]
    return reamostrar([a / 32768 for a in amostras], taxa)


def reamostrar(x, taxa):
    if taxa == TAXA:
        return list(x)
    passo = taxa / TAXA
    out, i = [], 0.0
    while i < len(x) - 1:
        j = int(i)
        f = i - j
        # média simples como filtro passa-baixa antes de reduzir
        a = sum(x[max(0, j - 1):j + 2]) / len(x[max(0, j - 1):j + 2])
        b = sum(x[j:j + 3]) / len(x[j:j + 3])
        out.append(a * (1 - f) + b * f)
        i += passo
    return out


def aparar(x, limiar=0.01):
    ini = next((i for i, v in enumerate(x) if abs(v) > limiar), 0)
    fim = len(x) - next((i for i, v in enumerate(reversed(x)) if abs(v) > limiar), 0)
    ini = max(0, ini - 80)
    fim = min(len(x), fim + 300)
    return x[ini:fim]


def normalizar(x, pico=0.92):
    m = max((abs(v) for v in x), default=0)
    return [v * pico / m for v in x] if m > 0 else x


def envelope(n, ataque=0.01, soltura=0.08):
    a, s = int(ataque * TAXA), int(soltura * TAXA)
    return [min(1, i / max(1, a), (n - i) / max(1, s)) for i in range(n)]


def onda(freq_fn, dur, forma="sen", vol=1.0):
    n = int(dur * TAXA)
    fase, out = 0.0, []
    for i in range(n):
        t = i / TAXA
        fase += 2 * math.pi * freq_fn(t) / TAXA
        if forma == "sen":
            v = math.sin(fase)
        elif forma == "quad":
            v = 1 if math.sin(fase) >= 0 else -1
        elif forma == "serra":
            v = (fase / math.pi) % 2 - 1
        else:
            v = 2 * abs((fase / math.pi) % 2 - 1) - 1
        out.append(v * vol)
    return out


def mix(*partes):
    n = max(len(p) for p in partes)
    return [sum(p[i] for p in partes if i < len(p)) for i in range(n)]


def concat(*partes):
    out = []
    for p in partes:
        out += p
    return out


def silencio(dur):
    return [0.0] * int(dur * TAXA)


def aplicar_env(x, ataque=0.01, soltura=0.08):
    return [a * b for a, b in zip(x, envelope(len(x), ataque, soltura))]


random.seed(42)


def ruido(dur):
    return [random.uniform(-1, 1) for _ in range(int(dur * TAXA))]


def passa_baixa(x, a=0.1):
    y, out = 0.0, []
    for v in x:
        y += a * (v - y)
        out.append(y)
    return out


SINT = {
    "rugido": lambda: aplicar_env(mix(
        [v * 0.9 for v in passa_baixa(ruido(1.2), 0.08)],
        onda(lambda t: 95 + 25 * math.sin(t * 9) - 30 * t, 1.2, "serra", 0.45)), 0.15, 0.4),
    "tromba": lambda: aplicar_env(mix(
        onda(lambda t: 330 + 160 * min(1, t * 3) + 18 * math.sin(t * 40), 1.0, "serra", 0.6),
        onda(lambda t: 660 + 320 * min(1, t * 3), 1.0, "quad", 0.15)), 0.05, 0.3),
    "piu": lambda: concat(*[concat(aplicar_env(onda(lambda t: 2600 + 1800 * math.sin(t * 60), 0.12, "sen", 0.8), 0.005, 0.04),
                                    silencio(0.09)) for _ in range(3)]),
    "zumbido": lambda: aplicar_env(onda(lambda t: 210 + 15 * math.sin(t * 30), 1.1, "serra", 0.5), 0.1, 0.3),
    "bolhas": lambda: concat(*[concat(aplicar_env(onda(lambda t, f=f: f + 2500 * t, 0.06, "sen", 0.8), 0.005, 0.03),
                                       silencio(0.08)) for f in (500, 700, 450, 800)]),
    "urso": lambda: aplicar_env(mix(
        onda(lambda t: 85 + 10 * math.sin(t * 6), 1.0, "serra", 0.6),
        [v * 0.6 for v in passa_baixa(ruido(1.0), 0.05)]), 0.2, 0.3),
}

# Efeitos de jogo
def efeito_pop():
    return aplicar_env(onda(lambda t: 600 + 2400 * t * 8, 0.08, "sen", 0.9), 0.002, 0.04)

def efeito_boing():
    return aplicar_env(onda(lambda t: 320 - 180 * t + 40 * math.sin(t * 50), 0.45, "tri", 0.8), 0.005, 0.2)

def efeito_festa():
    notas = [523, 659, 784, 1047, 784, 1047]
    out = []
    for i, f in enumerate(notas):
        d = 0.11 if i < 5 else 0.35
        out += aplicar_env(mix(onda(lambda t: f, d, "quad", 0.35), onda(lambda t: f * 2, d, "sen", 0.25)), 0.005, 0.05)
    return out

def efeito_brilho():
    out = []
    for f in (1568, 2093, 2637, 3136):
        out += aplicar_env(onda(lambda t: f, 0.07, "sen", 0.7), 0.003, 0.05)
    return out

def efeito_whoosh():
    r = passa_baixa(ruido(0.35), 0.25)
    return aplicar_env([v * (0.3 + 2 * i / len(r)) for i, v in enumerate(r)], 0.05, 0.15)

def efeito_menu():
    return concat(aplicar_env(onda(lambda t: 880, 0.06, "sen", 0.8)), aplicar_env(onda(lambda t: 1320, 0.1, "sen", 0.8)))

EFEITOS = [("fx_pop", efeito_pop), ("fx_boing", efeito_boing), ("fx_festa", efeito_festa),
           ("fx_brilho", efeito_brilho), ("fx_whoosh", efeito_whoosh), ("fx_menu", efeito_menu)]


def para_wav8(x):
    x = [max(-1, min(1, v)) for v in x]
    dados = bytes(int(128 + v * 127) for v in x)
    buf = io.BytesIO()
    w = wave.open(buf, "wb")
    w.setnchannels(1)
    w.setsampwidth(1)
    w.setframerate(TAXA)
    w.writeframes(dados)
    w.close()
    return buf.getvalue()


# ---------------------------------------------------------------------
# Imagens
# ---------------------------------------------------------------------
CORES_LETRA = [(232, 74, 95), (42, 157, 244), (59, 178, 115), (242, 158, 31), (142, 92, 217), (242, 92, 154)]
FONTE_LETRA = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"


def otimizar_png(im):
    q = im.quantize(colors=255, method=Image.Quantize.FASTOCTREE, dither=Image.Dither.NONE)
    b1, b2 = io.BytesIO(), io.BytesIO()
    q.save(b1, "PNG", optimize=True)
    im.save(b2, "PNG", optimize=True)
    return min(b1.getvalue(), b2.getvalue(), key=len)


def png_letra(letra, cor, tam=TAM_IMG):
    from PIL import ImageDraw, ImageFont
    esc = 4  # desenha grande e reduz: bordas suaves
    im = Image.new("RGBA", (tam * esc, tam * esc), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    f = ImageFont.truetype(FONTE_LETRA, int(tam * esc * 0.92))
    cx = cy = tam * esc // 2
    sombra = 4 * esc
    d.text((cx + sombra, cy + sombra), letra, font=f, anchor="mm", fill=(255, 255, 255, 255))
    d.text((cx, cy), letra, font=f, anchor="mm", fill=cor + (255,))
    return otimizar_png(im.resize((tam, tam), Image.LANCZOS))


def png_de_svg(codigo, tam=TAM_IMG):
    with open(os.path.join(SVG, codigo + ".svg"), "rb") as f:
        png = cairosvg.svg2png(bytestring=f.read(), output_width=tam, output_height=tam)
    im = Image.open(io.BytesIO(png)).convert("RGBA")
    # paleta de 255 cores + transparência: PNGs bem menores
    q = im.quantize(colors=255, method=Image.Quantize.FASTOCTREE, dither=Image.Dither.NONE)
    buf = io.BytesIO()
    q.save(buf, "PNG", optimize=True)
    dados = buf.getvalue()
    # se a paleta ficar maior que o RGBA otimizado, usa o RGBA
    buf2 = io.BytesIO()
    im.save(buf2, "PNG", optimize=True)
    return min(dados, buf2.getvalue(), key=len)


# ---------------------------------------------------------------------
# Saída C++
# ---------------------------------------------------------------------
def c_array(nome, dados):
    linhas = []
    for i in range(0, len(dados), 24):
        linhas.append("  " + ",".join("0x%02x" % b for b in dados[i:i + 24]) + ",")
    return "static const uint8_t %s[%d] PROGMEM = {\n%s\n};\n" % (nome, len(dados), "\n".join(linhas))


def main():
    imagens = []  # (id, dados)
    for bid, _, _, cod, _ in BICHOS:
        imagens.append((bid, png_de_svg(cod)))
    for eid, cod in EXTRAS:
        imagens.append((eid, png_de_svg(cod, 64 if eid in ("estrela", "brilho", "folha") else TAM_IMG)))
    for i, (letra, _, _) in enumerate(LETRAS):
        imagens.append(("letra_" + letra.lower(), png_letra(letra, CORES_LETRA[i % len(CORES_LETRA)])))

    sons = []  # (id, amostras)
    print("Gerando falas com a voz", VOZ)
    for bid, nome, _, _, ono in BICHOS:
        sons.append((bid, aparar(tts(nome))))
        if ono:
            if ono.startswith("synth:"):
                sons.append(("som_" + bid, SINT[ono[6:]]()))
            else:
                sons.append(("som_" + bid, aparar(tts(ono, 120, 75))))
    for letra, fala, _ in LETRAS:
        sons.append(("letra_" + letra.lower(), aparar(tts(fala, 110))))
    for fid, texto in FRASES:
        sons.append((fid, aparar(tts(texto))))
    for eid, fn in EFEITOS:
        sons.append((eid, fn()))
    sons = [(i, para_wav8(normalizar(x) if not i.startswith("fx_") else x)) for i, x in sons]

    ids_som = [i for i, _ in sons]
    ids_img = [i for i, _ in imagens]

    h = ["// ARQUIVO GERADO por ferramentas/gerar_assets.py: não edite à mão.",
         "#pragma once", "#include <stdint.h>", "#include <stddef.h>", "",
         "struct Recurso { const uint8_t* dados; uint32_t tamanho; const char* nome; };", "",
         "enum Img : uint8_t {"]
    h += ["  IMG_%s," % i.upper() for i in ids_img] + ["  IMG_TOTAL", "};", ""]
    h += ["enum Som : uint8_t {"] + ["  SOM_%s," % i.upper() for i in ids_som] + ["  SOM_TOTAL,", "  SOM_NENHUM = 255", "};", ""]
    h += ["struct Bicho { const char* nome; bool feminino; Img img; Som somNome; Som somBicho; };",
          "struct Letra { char letra; Som som; uint8_t bicho; Img img; };", "",
          "constexpr int NUM_BICHOS = %d;" % len(BICHOS),
          "constexpr int NUM_LETRAS = %d;" % len(LETRAS),
          "extern const Bicho BICHOS[NUM_BICHOS];",
          "extern const Letra LETRAS[NUM_LETRAS];",
          "extern const Recurso IMAGENS[IMG_TOTAL];",
          "extern const Recurso SONS[SOM_TOTAL];", ""]
    h += ["enum IdBicho : uint8_t {"] + ["  B_%s," % b[0].upper() for b in BICHOS] + ["};", ""]

    c = ["// ARQUIVO GERADO por ferramentas/gerar_assets.py: não edite à mão.",
         "// Desenhos: Twemoji (c) Twitter/X e colaboradores, CC-BY 4.0, https://github.com/jdecked/twemoji",
         '#include "assets.h"',
         "#if defined(ARDUINO)", "#include <pgmspace.h>", "#else", "#define PROGMEM", "#endif", ""]
    for i, d in imagens:
        c.append(c_array("img_" + i, d))
    for i, d in sons:
        c.append(c_array("snd_" + i, d))
    c.append("const Recurso IMAGENS[IMG_TOTAL] = {")
    c += ['  {img_%s, sizeof(img_%s), "%s"},' % (i, i, i) for i in ids_img]
    c.append("};\n")
    c.append("const Recurso SONS[SOM_TOTAL] = {")
    for i in ids_som:
        var = "snd_" + i
        c.append('  {%s, sizeof(%s), "%s"},' % (var, var, i))
    c.append("};\n")
    c.append("const Bicho BICHOS[NUM_BICHOS] = {")
    for bid, nome, art, _, ono in BICHOS:
        c.append('  {"%s", %s, IMG_%s, SOM_%s, %s},' % (
            nome, "true" if art == "a" else "false", bid.upper(), bid.upper(),
            "SOM_SOM_%s" % bid.upper() if ono else "SOM_NENHUM"))
    c.append("};\n")
    c.append("const Letra LETRAS[NUM_LETRAS] = {")
    for letra, _, bicho in LETRAS:
        c.append("  {'%s', SOM_LETRA_%s, B_%s, IMG_LETRA_%s}," % (letra, letra, bicho.upper(), letra))
    c.append("};")

    with open(os.path.join(SAIDA, "assets.h"), "w") as f:
        f.write("\n".join(h) + "\n")
    with open(os.path.join(SAIDA, "assets.cpp"), "w") as f:
        f.write("\n".join(c) + "\n")

    ti = sum(len(d) for _, d in imagens)
    ts = sum(len(d) for _, d in sons)
    print("Imagens: %d (%d KB) | Sons: %d (%d KB, %.0f s)" % (len(imagens), ti // 1024, len(sons), ts // 1024, ts / TAXA))


if __name__ == "__main__":
    main()
