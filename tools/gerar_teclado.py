#!/usr/bin/env python3
"""
Gera o desenho do teclado do Pense Bem para a tela do Spectrum.

O desenho é feito aqui, em pixels coloridos, e depois convertido para o
formato da tela (bitmap + atributos), conferindo que cada bloco de 8x8
tem no máximo duas cores (tinta e papel). Saídas:

  src/teclado_tela_dados.c   bitmap e atributos das linhas 8..23 da tela
                             (comprimidos), retângulos de realce de cada
                             tecla e os nomes das teclas amarelas para a
                             linha de status
  build/teclado.png          prévia (com uma tecla realçada)

Uso:  python tools/gerar_teclado.py

Layout (em células de 8x8), baseado no desenho do simulador JS:
  linhas 0..7    unidade do display (desenhada por display.c)
  linhas 8..20   placa preta com as teclas
  linha  21      nome da tecla amarela apertada (escrito em tempo de execução)
  linhas 22..23  ajuda com o mapa de teclas
"""

import os
import struct
import sys
import zlib

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# ---------------------------------------------------------------------
# Cores do Spectrum: (índice, brilho). O preto não tem brilho.

PRETO = (0, 0)
AZUL = (1, 1)
VERMELHO = (2, 1)
VERDE = (4, 1)
AMARELO = (6, 1)
BRANCO = (7, 1)
CORPO = (7, 0)        # branco sem BRIGHT (cinza claro), como a borda
AZUL_ESCURO = (1, 0)  # texto da linha de status (sem BRIGHT, como o corpo)

LARGURA, ALTURA = 256, 192
LIN0 = 8              # primeira linha de células gerada
LIN1 = 23             # última

# ---------------------------------------------------------------------
# Fonte 3x5 própria. '#' = pixel aceso. Larguras variáveis.

FONTE = {
    'A': ".#.|#.#|###|#.#|#.#",
    'B': "##.|#.#|##.|#.#|##.",
    'C': ".##|#..|#..|#..|.##",
    'D': "##.|#.#|#.#|#.#|##.",
    'E': "###|#..|##.|#..|###",
    'F': "###|#..|##.|#..|#..",
    'G': ".##|#..|#.#|#.#|.##",
    'H': "#.#|#.#|###|#.#|#.#",
    'I': "#|#|#|#|#",
    'J': "..#|..#|..#|#.#|.#.",
    'K': "#.#|#.#|##.|#.#|#.#",
    'L': "#.|#.|#.|#.|##",
    'M': "#...#|##.##|#.#.#|#...#|#...#",
    'N': "#..#|##.#|#.##|#..#|#..#",
    'O': ".#.|#.#|#.#|#.#|.#.",
    'P': "##.|#.#|##.|#..|#..",
    'Q': ".#.|#.#|#.#|##.|.##",
    'R': "##.|#.#|##.|#.#|#.#",
    'S': ".##|#..|.#.|..#|##.",
    'T': "###|.#.|.#.|.#.|.#.",
    'U': "#.#|#.#|#.#|#.#|###",
    'V': "#.#|#.#|#.#|#.#|.#.",
    'W': "#...#|#...#|#.#.#|##.##|#...#",
    'X': "#.#|#.#|.#.|#.#|#.#",
    'Y': "#.#|#.#|.#.|.#.|.#.",
    'Z': "###|..#|.#.|#..|###",
    '0': "###|#.#|#.#|#.#|###",
    '1': ".#|##|.#|.#|.#",
    '2': "##.|..#|.#.|#..|###",
    '3': "##.|..#|.#.|..#|##.",
    '4': "#.#|#.#|###|..#|..#",
    '5': "###|#..|##.|..#|##.",
    '6': ".##|#..|###|#.#|###",
    '7': "###|..#|.#.|.#.|.#.",
    '8': "###|#.#|###|#.#|###",
    '9': "###|#.#|###|..#|##.",
    '-': "...|...|###|...|...",
    '+': "...|.#.|###|.#.|...",
    '.': ".|.|.|.|#",
    ':': ".|#|.|#|.",
    '/': "..#|..#|.#.|#..|#..",
    '?': "##.|..#|.#.|...|.#.",
    '(': ".#|#.|#.|#.|.#",
    ')': "#.|.#|.#|.#|#.",
    '*': "...|#.#|.#.|#.#|...",      # x da multiplicação
    '%': ".#.|...|###|...|.#.",      # ÷
    ' ': "..|..|..|..|..",
    # Variantes estreitas (minúsculas aqui, maiúsculas na tela), para os
    # rótulos que não cabem nos 16 pixels de uma tecla.
    'e': "##|#.|##|#.|##",
    's': "##|#.|##|.#|##",
    'n': "##.|#.#|#.#|#.#|#.#",
    'm': "#.#|###|###|#.#|#.#",
}

# Acentos: desenhados nas duas linhas acima da letra (ou na de baixo).
ACENTOS = {
    'Á': ('A', "..#|.#."), 'É': ('E', "..#|.#."), 'Í': ('I', "#|."),
    'Ó': ('O', "..#|.#."), 'Ú': ('U', "..#|.#."),
    'Â': ('A', ".#.|#.#"), 'Ê': ('E', ".#.|#.#"), 'Ô': ('O', ".#.|#.#"),
    'Ã': ('A', ".##|##."), 'Õ': ('O', ".##|##."),
}
CEDILHA = {'Ç': 'C'}


def glifo(c):
    """Devolve (linhas de cima [2], corpo [5], linha de baixo [1])."""
    vazio = None
    if c in ACENTOS:
        base, ac = ACENTOS[c]
        corpo = FONTE[base].split('|')
        acima = ac.split('|')
        larg = len(corpo[0])
        acima = [a.ljust(larg, '.')[:larg] for a in acima]
        return acima, corpo, '.' * larg
    if c in CEDILHA:
        corpo = FONTE[CEDILHA[c]].split('|')
        larg = len(corpo[0])
        return ['.' * larg] * 2, corpo, '.#.'[:larg]
    corpo = FONTE[c].split('|')
    larg = len(corpo[0])
    return ['.' * larg] * 2, corpo, '.' * larg


def largura_texto(s, espacos=None):
    larg = sum(len(glifo(c)[1][0]) for c in s)
    if espacos is None:
        espacos = [1] * (len(s) - 1)
    return larg + sum(espacos)


# ---------------------------------------------------------------------
# Tela em pixels coloridos

tela = [[PRETO] * LARGURA for _ in range(ALTURA)]


def retangulo(x, y, w, h, cor):
    for yy in range(y, y + h):
        for xx in range(x, x + w):
            tela[yy][xx] = cor


def texto(x, y, s, cor, espacos=None, escala=1):
    """Escreve s com o topo das letras (sem acento) na linha y."""
    if espacos is None:
        espacos = [1] * (len(s) - 1)
    for i, c in enumerate(s):
        acima, corpo, abaixo = glifo(c)
        linhas = [(-2, acima[0]), (-1, acima[1])]
        linhas += [(j, r) for j, r in enumerate(corpo)] + [(5, abaixo)]
        for dy, row in linhas:
            for dx, p in enumerate(row):
                if p == '#':
                    for sy in range(escala):
                        for sx in range(escala):
                            tela[y + dy * escala + sy][x + dx * escala + sx] = cor
        x += (len(corpo[0]) + (espacos[i] if i < len(s) - 1 else 0)) * escala


def texto_centrado(cx, y, s, cor, espacos=None, escala=1, maximo=None):
    w = largura_texto(s, espacos) * escala
    if maximo is not None and w > maximo:
        print(f"aviso: '{s}' tem {w} pixels (cabem {maximo})", file=sys.stderr)
    texto(cx - w // 2, y, s, cor, espacos, escala)


def desenho(x, y, linhas, cor):
    for dy, row in enumerate(linhas):
        for dx, p in enumerate(row):
            if p == '#':
                tela[y + dy][x + dx] = cor


# ---------------------------------------------------------------------
# Corpo e placa

retangulo(0, LIN0 * 8, LARGURA, (LIN1 - LIN0 + 1) * 8, CORPO)
retangulo(0, 8 * 8, LARGURA, 13 * 8, PRETO)          # placa: linhas 8..20

# Cada tecla: código, retângulo de células que acende (lin, col, w, h),
# cor do papel e cor do texto (a tinta das células de dentro da tecla).
#
# As teclas ocupam células inteiras e mais 1 pixel da célula do vão de
# cada lado (esq/dir), para o texto não encostar na placa. A célula do vão
# só aceita a cor de uma tecla além do preto: entre teclas de cores
# diferentes, só uma delas avança. Essa beirada não inverte no realce.
teclas = []


def tecla(codigo, lin, col, w, h, papel, tinta, esq=1, dir=1):
    teclas.append((codigo, lin, col, w, h, papel, tinta))
    retangulo(col * 8 - esq, lin * 8, w * 8 + esq + dir, h * 8, papel)


# A, B, C, D: paralelogramos inclinados, 4 células de largura e 5 de altura.
LETRAS = [(1, 'A', VERMELHO), (2, 'B', AMARELO), (3, 'C', AZUL), (4, 'D', VERDE)]
for i, (cod, letra, cor) in enumerate(LETRAS):
    col = 2 + 4 * i
    y0, h = 9 * 8, 5 * 8
    for dy in range(h):
        esq = col * 8 + 7 - (7 * dy) // (h - 1)
        retangulo(esq, y0 + dy, 25, 1, cor)
    teclas.append((cod, 9, col + 1, 2, 5, cor, BRANCO))
    texto_centrado(col * 8 + 16, y0 + 15, letra, BRANCO, escala=2)

# Teclas pequenas, alinhadas com as teclas numéricas 6..9.
PEQUENAS = [
    # Texto azul, como no simulador. DESL. e LIGA só avançam para a
    # direita: o vão à esquerda é da tecla de outra cor.
    (5, "enTeR", BRANCO, AZUL, [1, 1, 0, 1], 1),   # "Te" encostados
    (6, "LIVRO", BRANCO, AZUL, None, 1),
    (7, "DeSL.", VERMELHO, BRANCO, None, 0),
    (8, "LIGA", VERDE, BRANCO, None, 0),
]
for i, (cod, nome, papel, tinta, esp, esq) in enumerate(PEQUENAS):
    col = 20 + 3 * i
    tecla(cod, 9, col, 2, 2, papel, tinta, esq=esq)
    texto_centrado(col * 8 + 8, 9 * 8 + 6, nome, tinta, esp, maximo=16)

# Operações, alinhadas com as teclas amarelas 6..9.
SIMBOLOS = {
    9: ["...##...", "...##...", "...##...", "########", "########",
        "...##...", "...##...", "...##..."],
    10: ["........", "........", "........", "########", "########",
         "........", "........", "........"],
    11: ["##....##", ".##..##.", "..####..", "...##...", "..####..",
         ".##..##.", "##....##", "........"],
    12: ["...##...", "...##...", "........", "########", "########",
         "........", "...##...", "...##..."],
}
for i, cod in enumerate((9, 10, 11, 12)):
    col = 19 + 3 * i
    tecla(cod, 12, col, 2, 2, AZUL, BRANCO)   # vãos azul/azul: avança dos dois lados
    desenho(col * 8 + 4, 12 * 8 + 4, SIMBOLOS[cod], BRANCO)

# Teclas numéricas: metade de cima branca com o dígito, de baixo vermelha
# com a nota. 8 e 9 são as notas da oitava de cima (traço em cima).
# PAUSA (18 pixels) sai 1 pixel de cada lado da tecla 0, em branco sobre a
# placa; por isso a parte vermelha da tecla 0 não avança, nem a da tecla 1
# do lado esquerdo.
NOTAS = ["PAUsA", "DO", "RE", "MI", "FA", "SOL", "LA", "SI", "DO", "RE"]
for k in range(10):
    col = 2 + 3 * k
    cod = 13 + k
    teclas.append((cod, 15, col, 2, 2, None, None))   # duas cores: tratado abaixo
    retangulo(col * 8 - 1, 15 * 8, 18, 8, BRANCO)
    esq, dir = (0, 0) if k == 0 else (0, 1) if k == 1 else (1, 1)
    retangulo(col * 8 - esq, 16 * 8, 16 + esq + dir, 8, VERMELHO)
    texto_centrado(col * 8 + 8, 15 * 8 + 2, str(k), AZUL)
    texto_centrado(col * 8 + 8, 16 * 8 + 3, NOTAS[k], BRANCO, maximo=18)
    if k >= 8:
        retangulo(col * 8 + 5, 16 * 8 + 1, 7, 1, BRANCO)

# Teclas amarelas (atividades), com abreviações.
ABREV = ["ADIÇ", "SUBT", "MULT", "DIVI", "ARIT", "OPER", "SIGA", "TONS",
         "MEIO", "ADIV"]
NOMES = ["ADIÇÃO", "SUBTRAÇÃO", "MULTIPLICAÇÃO", "DIVISÃO", "ARITMÉTICA",
         "OPERAÇÃO", "SIGA-ME", "MEMÓRIA TONS", "NÚMERO DO MEIO",
         "ADIVINHE O NÚMERO"]
for k in range(10):
    col = 1 + 3 * k
    tecla(23 + k, 18, col, 2, 2, AMARELO, PRETO)
    texto_centrado(col * 8 + 8, 18 * 8 + 5, ABREV[k], PRETO, maximo=16)

# Ajuda nas duas últimas linhas.
AJUDA = [
    "0-9 A-D ENTER: IGUAIS   L: LIVRO   Q-P: ATIVIDADES   ?: SOBRE",
    "SYMBOL+K J B V: + - * %   SPACE: LIGA   CAPS+SPACE: DESL.",
]
for i, linha in enumerate(AJUDA):
    texto_centrado(128, (22 + i) * 8 + 2, linha, PRETO, maximo=LARGURA - 4)

# ---------------------------------------------------------------------
# Conversão para bitmap + atributos, conferindo o conflito de cores.

FORCADO = {}          # (lin, col) -> (papel, tinta) dentro das teclas
for cod, lin, col, w, h, papel, tinta in teclas:
    for dl in range(h):
        for dc in range(w):
            if papel is None:       # tecla numérica
                FORCADO[(lin + dl, col + dc)] = (BRANCO, AZUL) if dl == 0 else (VERMELHO, BRANCO)
            else:
                FORCADO[(lin + dl, col + dc)] = (papel, tinta)


# Linha de status: tinta azul, escrita em tempo de execução.
for col in range(32):
    FORCADO[(21, col)] = (CORPO, AZUL_ESCURO)


def atributo(papel, tinta):
    brilhos = {c[1] for c in (papel, tinta) if c != PRETO}
    if len(brilhos) > 1:
        return None
    brilho = brilhos.pop() if brilhos else 0
    return (brilho << 6) | (papel[0] << 3) | tinta[0]


erros = []
bitmap = {}           # (y, coluna) -> byte
atributos = {}        # (lin, col) -> byte
for lin in range(LIN0, LIN1 + 1):
    for col in range(32):
        cores = {}
        for y in range(lin * 8, lin * 8 + 8):
            for x in range(col * 8, col * 8 + 8):
                cores[tela[y][x]] = cores.get(tela[y][x], 0) + 1
        if (lin, col) in FORCADO:
            papel, tinta = FORCADO[(lin, col)]
            if not set(cores) <= {papel, tinta}:
                erros.append(f"célula ({lin},{col}): cores {sorted(cores)} fora de {papel}/{tinta}")
        else:
            ordem = sorted(cores, key=lambda c: -cores[c])
            if len(ordem) > 2:
                erros.append(f"célula ({lin},{col}): {len(ordem)} cores {ordem}")
            papel = ordem[0]
            tinta = ordem[1] if len(ordem) > 1 else (PRETO if papel != PRETO else BRANCO)
        a = atributo(papel, tinta)
        if a is None:
            erros.append(f"célula ({lin},{col}): brilho diferente em {papel}/{tinta}")
            a = 0
        atributos[(lin, col)] = a
        for y in range(lin * 8, lin * 8 + 8):
            b = 0
            for x in range(col * 8, col * 8 + 8):
                b = (b << 1) | (1 if tela[y][x] == tinta and tinta != papel else 0)
            bitmap[(y, col)] = b

if erros:
    print("Conflitos de cor:", file=sys.stderr)
    for e in erros:
        print("  " + e, file=sys.stderr)
    sys.exit(1)


def endereco_tela(y, col):
    return 0x4000 | ((y & 0xC0) << 5) | ((y & 7) << 8) | ((y & 0x38) << 2) | col


# Bitmap na ordem da memória de vídeo (0x4800..0x57FF = linhas 8..23).
memoria = {endereco_tela(y, col): b for (y, col), b in bitmap.items()}
bytes_tela = bytes(memoria[a] for a in range(0x4800, 0x5800))
bytes_atrib = bytes(atributos[(lin, col)] for lin in range(LIN0, LIN1 + 1) for col in range(32))


def comprimir(dados):
    """PackBits: c < 128 -> c+1 bytes literais; c >= 128 -> repete o
    próximo byte c-126 vezes (2..129)."""
    saida = bytearray()
    i, n = 0, len(dados)
    while i < n:
        j = i
        while j + 1 < n and dados[j + 1] == dados[i] and j - i < 128:
            j += 1
        rep = j - i + 1
        if rep >= 2:
            saida += bytes([rep + 126, dados[i]])
            i = j + 1
            continue
        lit = bytearray()
        while i < n and len(lit) < 128:
            if i + 1 < n and dados[i + 1] == dados[i]:
                break
            lit.append(dados[i])
            i += 1
        saida.append(len(lit) - 1)
        saida += lit
    return bytes(saida)


def descomprimir(dados, n):
    saida = bytearray()
    i = 0
    while len(saida) < n:
        c = dados[i]
        if c < 128:
            saida += dados[i + 1:i + 2 + c]
            i += 2 + c
        else:
            saida += bytes([dados[i + 1]]) * (c - 126)
            i += 2
    return bytes(saida)


rle_tela = comprimir(bytes_tela)
rle_atrib = comprimir(bytes_atrib)
assert descomprimir(rle_tela, len(bytes_tela)) == bytes_tela
assert descomprimir(rle_atrib, len(bytes_atrib)) == bytes_atrib

# Nomes das teclas amarelas para a linha de status: 8 linhas de pixels,
# largura em bytes mínima.
nomes_bits = []
for nome in NOMES:
    w = largura_texto(nome)
    wb = (w + 7) // 8
    img = [[0] * (wb * 8) for _ in range(8)]
    x = (wb * 8 - w) // 2
    for i, c in enumerate(nome):
        acima, corpo, abaixo = glifo(c)
        linhas = [(0, acima[0]), (1, acima[1])] + [(2 + j, r) for j, r in enumerate(corpo)] + [(7, abaixo)]
        for yy, row in linhas:
            for dx, p in enumerate(row):
                if p == '#':
                    img[yy][x + dx] = 1
        x += len(corpo[0]) + 1
    dados = bytearray()
    for yy in range(8):
        for b in range(wb):
            v = 0
            for k in range(8):
                v = (v << 1) | img[yy][b * 8 + k]
            dados.append(v)
    nomes_bits.append((wb, bytes(dados)))

# ---------------------------------------------------------------------
# Arquivo C


def bytes_c(dados, recuo="    "):
    linhas = []
    for i in range(0, len(dados), 16):
        linhas.append(recuo + ", ".join(f"0x{b:02X}" for b in dados[i:i + 16]) + ",")
    return "\n".join(linhas)


realce = {cod: (lin, col, w, h) for cod, lin, col, w, h, _, _ in teclas}
saida = []
saida.append("/* Gerado por tools/gerar_teclado.py; não edite à mão. */\n")
saida.append("#include <stdint.h>\n")
saida.append("/* Linhas 8..23 da tela (0x4800..0x57FF), comprimidas (PackBits). */")
saida.append(f"const uint8_t tt_tela[{len(rle_tela)}] = {{\n{bytes_c(rle_tela)}\n}};\n")
saida.append("/* Atributos das linhas 8..23 (0x5900..0x5AFF), comprimidos. */")
saida.append(f"const uint8_t tt_atributos[{len(rle_atrib)}] = {{\n{bytes_c(rle_atrib)}\n}};\n")
saida.append("/* Células que acendem em cada tecla: linha, coluna, largura, altura. */")
saida.append("const uint8_t tt_realce[33][4] = {")
for cod in range(33):
    r = realce.get(cod, (0, 0, 0, 0))
    saida.append(f"    {{ {r[0]:2d}, {r[1]:2d}, {r[2]}, {r[3]} }},")
saida.append("};\n")
saida.append("/* Nomes das teclas amarelas (8 linhas de pixels cada). */")
offs, todos = [], bytearray()
for wb, d in nomes_bits:
    offs.append(len(todos))
    todos += d
saida.append("const uint8_t tt_nome_largura[10] = { " + ", ".join(str(wb) for wb, _ in nomes_bits) + " };")
saida.append("const uint16_t tt_nome_inicio[10] = { " + ", ".join(str(o) for o in offs) + " };")
saida.append(f"const uint8_t tt_nomes[{len(todos)}] = {{\n{bytes_c(todos)}\n}};")
destino = os.path.join(RAIZ, "src", "teclado_tela_dados.c")
with open(destino, "w", encoding="utf-8", newline="\n") as f:
    f.write("\n".join(saida) + "\n")

# ---------------------------------------------------------------------
# Prévia em PNG (3x), com a borda e a tecla do argumento realçada.

PALETA = {0: (0, 0, 0), 1: (0, 0, 0xD7), 2: (0xD7, 0, 0), 3: (0xD7, 0, 0xD7),
          4: (0, 0xD7, 0), 5: (0, 0xD7, 0xD7), 6: (0xD7, 0xD7, 0), 7: (0xD7, 0xD7, 0xD7)}


def rgb(indice, brilho):
    r, g, b = PALETA[indice]
    if brilho:
        r, g, b = (0xFF if r else 0, 0xFF if g else 0, 0xFF if b else 0)
    return r, g, b


def gravar_png(caminho, realcar=None):
    acesa = set()
    if realcar in realce:
        lin, col, w, h = realce[realcar]
        acesa = {(lin + dl, col + dc) for dl in range(h) for dc in range(w)}
    escala, borda = 3, 8
    largura = (LARGURA + 2 * borda) * escala
    altura = ((LIN1 - LIN0 + 1) * 8 + 2 * borda) * escala
    fundo = rgb(7, 0)
    linhas = []
    for py in range(altura // escala):
        linha = []
        for px in range(largura // escala):
            x, y = px - borda, py - borda + LIN0 * 8
            if 0 <= x < LARGURA and LIN0 * 8 <= y < (LIN1 + 1) * 8:
                lin, col = y // 8, x // 8
                a = atributos[(lin, col)]
                bit = (bitmap[(y, col)] >> (7 - (x & 7))) & 1
                if (lin, col) in acesa:
                    bit ^= 1
                c = rgb(a & 7 if bit else (a >> 3) & 7, (a >> 6) & 1)
            else:
                c = fundo
            linha.extend(c * escala)
        for _ in range(escala):
            linhas.append(bytes(linha))
    cru = b"".join(b"\x00" + l for l in linhas)

    def bloco(tipo, dados):
        return struct.pack(">I", len(dados)) + tipo + dados + struct.pack(">I", zlib.crc32(tipo + dados))
    png = b"\x89PNG\r\n\x1a\n" + bloco(b"IHDR", struct.pack(">IIBBBBB", largura, altura, 8, 2, 0, 0, 0))
    png += bloco(b"IDAT", zlib.compress(cru, 9)) + bloco(b"IEND", b"")
    with open(caminho, "wb") as f:
        f.write(png)


os.makedirs(os.path.join(RAIZ, "build"), exist_ok=True)
realcar = int(sys.argv[1]) if len(sys.argv) > 1 else None
gravar_png(os.path.join(RAIZ, "build", "teclado.png"), realcar)
print(f"tela {len(rle_tela)} bytes, atributos {len(rle_atrib)} bytes, "
      f"nomes {len(todos)} bytes -> {os.path.relpath(destino, RAIZ)}")
