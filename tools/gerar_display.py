#!/usr/bin/env python3
"""
Gera as formas dos segmentos do display e o rótulo "Pense Bem".

Os dígitos são levemente inclinados para a direita, como os LEDs do
aparelho. Saídas:

  src/display_dados.c   tabelas lidas por display_asm.asm e o rótulo
  src/display_dados.h   declarações e a posição do rótulo
  build/display.png     prévia do painel (apagado e com "12x6=")

Uso:  python tools/gerar_display.py

Cada célula do display tem 24x32 pixels. Formato de uma tabela de
formas, repetido até um bit 0:

  bit (2 bytes), linha inicial y0, número de linhas n,
  n x 3 bytes com os pixels de cada linha (y0, y0+1, ...)

O segmento aceso é desenhado cheio; o apagado, com um pontilhado ralo
(1 pixel em 4 nas linhas pares, nada nas ímpares), imitando o LED apagado
atrás do filtro vermelho. display_asm.asm faz esse pontilhado.
"""

import os
import struct
import zlib

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

CEL_L, CEL_A = 24, 32

# Bits de display.h
SEG = dict(a=0x0001, b=0x0002, c=0x0004, d=0x0008, e=0x0010, f=0x0020, g=0x0040,
           traco_sup=0x0080, traco_inf=0x0100, vert_sup=0x0200, vert_inf=0x0400,
           diag_no=0x0800, diag_ne=0x1000, diag_so=0x2000, diag_se=0x4000,
           pontos=0x8000)

# Pontilhado do segmento apagado, por (linha & 3); igual em display_asm.asm.
PONTILHADO = (0x88, 0x00, 0x22, 0x00)


def inclinacao(y):
    """Deslocamento para a direita da linha y: dá a inclinação."""
    return (29 - y) // 10


def forma(y0, y1, xi, xf, largura):
    """Nas linhas y0..y1 acende 'largura' pixels a partir de x, que vai de
    xi (na linha y0) a xf (na linha y1), arredondado; depois inclina."""
    p = set()
    dx, dy = xf - xi, y1 - y0
    for y in range(y0, y1 + 1):
        x = xi
        if dy and dx:
            passo = y - y0
            x += (dx * passo + dy // 2) // dy if dx > 0 else -((-dx * passo + dy // 2) // dy)
        p |= {(x + i + inclinacao(y), y) for i in range(largura)}
    return p


# Os 7 segmentos, iguais em todas as células (coordenadas sem inclinação).
DIGITO = [
    ('a', forma(1, 3, 3, 3, 9)),
    ('b', forma(4, 13, 12, 12, 3)),
    ('c', forma(17, 26, 12, 12, 3)),
    ('d', forma(27, 29, 3, 3, 9)),
    ('e', forma(17, 26, 0, 0, 3)),
    ('f', forma(4, 13, 0, 0, 3)),
    ('g', forma(14, 16, 3, 3, 9)),
]

# Dígito 3 (especial): barras do centro, diagonais finas que saem dos
# cantos e convergem no centro (x = 7), formando o x e os raios do *, e os
# pontos do ÷.
ESPECIAL = [
    ('vert_sup', forma(4, 12, 6, 6, 3)),
    ('vert_inf', forma(18, 26, 6, 6, 3)),
    ('diag_no', forma(5, 13, 1, 5, 2)),
    ('diag_ne', forma(5, 13, 12, 8, 2)),
    ('diag_so', forma(17, 25, 5, 1, 2)),
    ('diag_se', forma(17, 25, 8, 12, 2)),
    ('pontos', forma(7, 9, 6, 6, 3)),
    ('pontos', forma(21, 23, 6, 6, 3)),
]

# Traços no vão à direita do dígito: o '-' entre os dígitos 2 e 3 e o '='
# depois do dígito 4.
TRACO = [('traco_sup', forma(9, 11, 17, 17, 5))]
IGUAL = TRACO + [('traco_inf', forma(19, 21, 17, 17, 5))]

TABELAS = [
    ('dd_digito', 'os 7 segmentos (todas as células)', DIGITO),
    ('dd_traco', "o '-' depois do dígito 2", TRACO),
    ('dd_especial', 'os sinais do dígito 3', ESPECIAL),
    ('dd_igual', "o '=' depois do dígito 4", IGUAL),
]


def bytes_tabela(formas):
    saida = []
    for nome, pixels in formas:
        assert all(0 <= x < CEL_L and 0 <= y < CEL_A for x, y in pixels), nome
        ys = sorted({y for _, y in pixels})
        y0, n = ys[0], ys[-1] - ys[0] + 1
        saida += list(struct.pack('<H', SEG[nome])) + [y0, n]
        for y in range(y0, y0 + n):
            linha = [0, 0, 0]
            for x, yy in pixels:
                if yy == y:
                    linha[x >> 3] |= 0x80 >> (x & 7)
            saida += linha
    return saida + [0, 0]


# ---------------------------------------------------------------------
# Rótulo "Pense Bem", no lugar do "TECTOY" do aparelho (branco, à esquerda
# das barrinhas coloridas). Letras de traço duplo, como o logotipo.

LETRAS = {
    'P': ["#####.", "##..##", "##..##", "#####.", "##....", "##....", "##...."],
    'B': ["#####.", "##..##", "##..##", "#####.", "##..##", "##..##", "#####."],
    'e': ["......", "......", ".####.", "##..##", "######", "##....", ".####."],
    'n': ["......", "......", "#####.", "##..##", "##..##", "##..##", "##..##"],
    's': [".....", ".....", ".####", "##...", ".###.", "...##", "####."],
    'm': ["........", "........", "#######.", "##.##.##", "##.##.##", "##.##.##",
          "##.##.##"],
    ' ': ["...", "...", "...", "...", "...", "...", "..."],
}
ROTULO = "Pense Bem"
ROTULO_X, ROTULO_Y = 33, 48     # pixel do canto (dentro do painel, linha 6)


def bitmap_rotulo():
    linhas = [""] * 7
    for i, c in enumerate(ROTULO):
        for k in range(7):
            linhas[k] += LETRAS[c][k] + ("." if i < len(ROTULO) - 1 else "")
    return linhas


ROTULO_PIX = bitmap_rotulo()
ROTULO_DESLOC = ROTULO_X & 7
ROTULO_BYTES = (ROTULO_DESLOC + len(ROTULO_PIX[0]) + 7) // 8


def bytes_rotulo():
    saida = []
    for linha in ROTULO_PIX:
        b = [0] * ROTULO_BYTES
        for x, p in enumerate(linha):
            if p == '#':
                xx = x + ROTULO_DESLOC
                b[xx >> 3] |= 0x80 >> (xx & 7)
        saida += b
    return saida


# ---------------------------------------------------------------------
# Saída em C

def bytes_c(dados, recuo="    ", por_linha=12):
    linhas = []
    for i in range(0, len(dados), por_linha):
        linhas.append(recuo + ", ".join(f"0x{b:02X}" for b in dados[i:i + por_linha]) + ",")
    return "\n".join(linhas)


def gerar_c():
    partes = [
        "/* Gerado por tools/gerar_display.py: não edite. */",
        "",
        '#include "display_dados.h"',
        "",
    ]
    total = 0
    for nome, desc, formas in TABELAS:
        dados = bytes_tabela(formas)
        total += len(dados)
        partes += [f"/* {desc} */", f"const uint8_t {nome}[] = {{", bytes_c(dados), "};", ""]
    rot = bytes_rotulo()
    partes += [
        f'/* "{ROTULO}": {len(ROTULO_PIX)} linhas de {ROTULO_BYTES} bytes, a partir da',
        f" * coluna {ROTULO_X >> 3} e da linha de pixels {ROTULO_Y}. */",
        f"const uint8_t dd_rotulo[] = {{",
        bytes_c(rot, por_linha=ROTULO_BYTES),
        "};",
        "",
    ]
    with open(os.path.join(RAIZ, "src", "display_dados.c"), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(partes))
    cab = [
        "/* Gerado por tools/gerar_display.py: não edite. */",
        "",
        "#ifndef DISPLAY_DADOS_H",
        "#define DISPLAY_DADOS_H",
        "",
        "#include <stdint.h>",
        "",
    ]
    cab += [f"extern const uint8_t {nome}[];" for nome, _, _ in TABELAS]
    cab += [
        "extern const uint8_t dd_rotulo[];",
        "",
        f"#define ROTULO_LINHAS   {len(ROTULO_PIX)}",
        f"#define ROTULO_BYTES    {ROTULO_BYTES}",
        f"#define ROTULO_COLUNA   {ROTULO_X >> 3}",
        f"#define ROTULO_Y        {ROTULO_Y}",
        "",
        "#endif",
        "",
    ]
    with open(os.path.join(RAIZ, "src", "display_dados.h"), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(cab))
    return total, len(rot)


# ---------------------------------------------------------------------
# Prévia: as linhas 0..7 da tela, como display.c as desenha.

COLUNA_DIG1, TOPO_PX = 6, 12
VERMELHO, BRANCO, CORPO, PRETO = (255, 0, 0), (205, 205, 205), (205, 205, 205), (0, 0, 0)
BARRAS = [(16, (255, 0, 0)), (19, (255, 255, 0)), (22, (0, 0, 255)), (25, (0, 255, 0))]


def celulas(pos):
    extra = {2: TRACO, 3: ESPECIAL, 4: IGUAL}.get(pos, [])
    return DIGITO + extra


def previa(conteudos, caminho, escala=3):
    larg, alt = 256, 64 * len(conteudos) + 4 * (len(conteudos) - 1)
    img = [[CORPO] * larg for _ in range(alt)]
    for k, conteudo in enumerate(conteudos):
        oy = k * 68
        for y in range(8, 56):
            for x in range(24, 232):
                img[oy + y][x] = PRETO
        for pos in range(1, 8):
            ox = (COLUNA_DIG1 + (pos - 1) * 3) * 8
            for nome, pixels in celulas(pos):
                aceso = nome in conteudo.get(pos, ())
                fantasma = SEG[nome] & 0x7F         # só os 7 segmentos (display.c)
                for x, y in pixels:
                    sy = TOPO_PX + y
                    if aceso or (fantasma and PONTILHADO[y & 3] & (0x80 >> ((ox + x) & 7))):
                        img[oy + sy][ox + x] = VERMELHO
        for col, cor in BARRAS:
            for y in (50, 51):
                for x in range(col * 8 + 4, col * 8 + 16):
                    img[oy + y][x] = cor
        for j, linha in enumerate(ROTULO_PIX):
            for i, p in enumerate(linha):
                if p == '#':
                    img[oy + ROTULO_Y + j][ROTULO_X + i] = BRANCO
    cru = b"".join(b"\0" + bytes(c for x in range(larg) for _ in range(escala) for c in img[y][x])
                   for y in range(alt) for _ in range(escala))

    def bloco(tipo, dados):
        return struct.pack(">I", len(dados)) + tipo + dados + struct.pack(">I", zlib.crc32(tipo + dados))

    png = b"\x89PNG\r\n\x1a\n" + bloco(b"IHDR", struct.pack(">IIBBBBB", larg * escala, alt * escala, 8, 2, 0, 0, 0))
    png += bloco(b"IDAT", zlib.compress(cru, 9)) + bloco(b"IEND", b"")
    os.makedirs(os.path.dirname(caminho), exist_ok=True)
    with open(caminho, "wb") as f:
        f.write(png)


if __name__ == "__main__":
    total, rot = gerar_c()
    print(f"src/display_dados.c: formas {total} bytes, rotulo {rot} bytes")
    dig = {'1': 'bc', '2': 'abged', '6': 'afgedc'}
    previa([
        {},
        {1: dig['1'], 2: dig['2'], 3: ('diag_no', 'diag_ne', 'diag_so', 'diag_se'),
         4: tuple(dig['6']) + ('traco_sup', 'traco_inf'), 7: ('g',)},
    ], os.path.join(RAIZ, "build", "display.png"))
    print("build/display.png")
