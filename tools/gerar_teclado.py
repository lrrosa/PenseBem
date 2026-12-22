#!/usr/bin/env python3
"""
Gera o desenho do teclado do Pense Bem para a tela do Spectrum, do MSX e
do Master System.

O desenho é feito aqui, em pixels coloridos, e depois convertido para o
formato da tela (bitmap + atributos), conferindo que cada bloco de 8x8
tem no máximo duas cores (tinta e papel). O MSX (Screen 2 do TMS9918)
aceita duas cores por linha de 8 pixels, então a mesma conversão serve;
só a ajuda das duas últimas linhas e a paleta mudam. No Master System
(modo 4) cada célula aponta para um ladrilho de 8x8, então as repetidas
são guardadas uma vez só. Saídas:

  src/zx/teclado_tela_dados.c   bitmap e atributos das linhas 8..23 da
                                tela (comprimidos), retângulos de realce
                                de cada tecla e os nomes das teclas
                                amarelas para a linha de status
  src/msx/teclado_tela_dados.c  o mesmo, com padrões e cores na ordem
                                da VRAM do Screen 2
  src/sms/teclado_tela_dados.c  ladrilhos diferentes, o mapa deles na tela
                                e os cantos do cursor em cada tecla
  build/teclado_zx.png          prévias (com uma tecla realçada)
  build/teclado_msx.png
  build/teclado_sms.png

Uso:  python tools/gerar_teclado.py [código da tecla realçada na prévia]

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

# Cor do TMS9918 (MSX) que substitui cada cor do Spectrum. O 0 é
# transparente (mostra a borda), por isso o preto é o 1.
MSX = {
    PRETO: 1,
    AZUL: 4,           # azul escuro (o azul claro é lilás)
    VERMELHO: 8,       # vermelho médio
    VERDE: 2,          # verde médio
    AMARELO: 11,       # amarelo claro (o escuro é mostarda)
    BRANCO: 15,
    CORPO: 14,         # cinza
    AZUL_ESCURO: 4,
}

# Cor do Master System (--BBGGRR, 2 bits por componente).
SMS = {
    PRETO: 0x00,
    AZUL: 0x30,
    VERMELHO: 0x03,
    VERDE: 0x08,
    AMARELO: 0x0F,
    BRANCO: 0x3F,
    CORPO: 0x2A,
    AZUL_ESCURO: 0x20,
}

# Índices da paleta do Master System para o papel e a tinta das teclas.
# Cada par de cores tem os seus: na paleta 2 do modo 4 os dois aparecem
# trocados, e a tecla acende só mudando o bit de paleta das células dela.
# Têm de bater com as paletas de src/sms/vdp.c.
SMS_PARES = [
    ((VERMELHO, 3), (BRANCO, 4)),
    ((AMARELO, 5), (BRANCO, 6)),
    ((AZUL, 7), (BRANCO, 8)),
    ((VERDE, 9), (BRANCO, 10)),
    ((AMARELO, 11), (PRETO, 12)),
]
# Fora das teclas (o que não acende).
SMS_FUNDO = {PRETO: 0, CORPO: 2, VERMELHO: 3, AMARELO: 5, AZUL: 7,
             AZUL_ESCURO: 7, BRANCO: 8, VERDE: 9}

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

tela = None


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
# Ajuda com o mapa de teclas de cada máquina (duas últimas linhas).

AJUDA = {
    'zx': [
        "0-9 A-D ENTER: IGUAIS   L: LIVRO   Q-P: ATIVIDADES   ?: SOBRE",
        "SYMBOL+K J B V: + - * %   SPACE: LIGA   CAPS+SPACE: DESL.",
    ],
    'msx': [
        "0-9 A-D: IGUAIS   RETURN: ENTER   L: LIVRO   Q-P: ATIVIDADES",
        "F1-F4: + - * %   F5: SOBRE   SPACE: LIGA   STOP: DESL.",
    ],
    'sms': [
        "DIRECIONAL: ESCOLHE A TECLA   BOTÃO 1: APERTA",
        "BOTÃO 2: ENTER   PAUSE: SOBRE",
    ],
}

# Nomes completos das teclas amarelas, para a linha de status.
NOMES = ["ADIÇÃO", "SUBTRAÇÃO", "MULTIPLICAÇÃO", "DIVISÃO", "ARITMÉTICA",
         "OPERAÇÃO", "SIGA-ME", "MEMÓRIA TONS", "NÚMERO DO MEIO",
         "ADIVINHE O NÚMERO"]

# Teclas desenhadas: código, retângulo de células que acende
# (lin, col, w, h), cor do papel e cor do texto.
teclas = []


def desenhar(ajuda):
    global tela
    tela = [[PRETO] * LARGURA for _ in range(ALTURA)]
    teclas.clear()

    # ---------------------------------------------------------------------
    # Corpo e placa

    retangulo(0, LIN0 * 8, LARGURA, (LIN1 - LIN0 + 1) * 8, CORPO)
    retangulo(0, 8 * 8, LARGURA, 13 * 8, PRETO)          # placa: linhas 8..20

    # Cada tecla acende um retângulo de células com o papel e a tinta
    # (a cor do texto) dados.
    #
    # As teclas ocupam células inteiras e mais 1 pixel da célula do vão de
    # cada lado (esq/dir), para o texto não encostar na placa. A célula do vão
    # só aceita a cor de uma tecla além do preto: entre teclas de cores
    # diferentes, só uma delas avança. Essa beirada não inverte no realce.
    def tecla(codigo, lin, col, w, h, papel, tinta, esq=1, dir=1):
        teclas.append((codigo, lin, col, w, h, papel, tinta))
        retangulo(col * 8 - esq, lin * 8, w * 8 + esq + dir, h * 8, papel)


    # A, B, C, D: paralelogramos inclinados, 4 células de largura e 5 de altura.
    # A beirada desce em 8 degraus iguais de 5 linhas (7 pixels de inclinação),
    # o que deixa a forma simétrica: girada meia volta, fica igual.
    LETRAS = [(1, 'A', VERMELHO), (2, 'B', AMARELO), (3, 'C', AZUL), (4, 'D', VERDE)]
    for i, (cod, letra, cor) in enumerate(LETRAS):
        col = 2 + 4 * i
        y0, h = 9 * 8, 5 * 8
        for dy in range(h):
            esq = col * 8 + 7 - dy // 5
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
    # do lado esquerdo. A parte vermelha também desce 1 pixel no vão de baixo,
    # para o nome da nota não encostar na placa.
    NOTAS = ["PAUsA", "DO", "RE", "MI", "FA", "SOL", "LA", "SI", "DO", "RE"]
    for k in range(10):
        col = 2 + 3 * k
        cod = 13 + k
        teclas.append((cod, 15, col, 2, 2, None, None))   # duas cores: tratado abaixo
        retangulo(col * 8 - 1, 15 * 8, 18, 8, BRANCO)
        esq, dir = (0, 0) if k == 0 else (0, 1) if k == 1 else (1, 1)
        retangulo(col * 8 - esq, 16 * 8, 16 + esq + dir, 9, VERMELHO)
        texto_centrado(col * 8 + 8, 15 * 8 + 2, str(k), AZUL)
        texto_centrado(col * 8 + 8, 16 * 8 + 3, NOTAS[k], BRANCO, maximo=18)
        if k >= 8:
            retangulo(col * 8 + 5, 16 * 8 + 1, 7, 1, BRANCO)

    # Teclas amarelas (atividades), com abreviações.
    ABREV = ["ADIÇ", "SUBT", "MULT", "DIVI", "ARIT", "OPER", "SIGA", "TONS",
             "MEIO", "ADIV"]
    for k in range(10):
        col = 1 + 3 * k
        tecla(23 + k, 18, col, 2, 2, AMARELO, PRETO)
        texto_centrado(col * 8 + 8, 18 * 8 + 5, ABREV[k], PRETO, maximo=16)

    # Ajuda nas duas últimas linhas.
    for i, linha in enumerate(ajuda):
        texto_centrado(128, (22 + i) * 8 + 2, linha, PRETO, maximo=LARGURA - 4)


# ---------------------------------------------------------------------
# Conversão para bitmap + atributos, conferindo o conflito de cores.


def atributo(papel, tinta):
    brilhos = {c[1] for c in (papel, tinta) if c != PRETO}
    if len(brilhos) > 1:
        return None
    brilho = brilhos.pop() if brilhos else 0
    return (brilho << 6) | (papel[0] << 3) | tinta[0]


def converter():
    """Devolve bitmap {(y, col): byte}, cores {(lin, col): (papel, tinta)}
    e atributos do Spectrum {(lin, col): byte}."""
    forcado = {}          # (lin, col) -> (papel, tinta) dentro das teclas
    for cod, lin, col, w, h, papel, tinta in teclas:
        for dl in range(h):
            for dc in range(w):
                if papel is None:       # tecla numérica
                    forcado[(lin + dl, col + dc)] = (BRANCO, AZUL) if dl == 0 else (VERMELHO, BRANCO)
                else:
                    forcado[(lin + dl, col + dc)] = (papel, tinta)

    # Linha de status: tinta azul, escrita em tempo de execução.
    for col in range(32):
        forcado[(21, col)] = (CORPO, AZUL_ESCURO)

    erros = []
    bitmap = {}
    cores = {}
    atributos = {}
    for lin in range(LIN0, LIN1 + 1):
        for col in range(32):
            conta = {}
            for y in range(lin * 8, lin * 8 + 8):
                for x in range(col * 8, col * 8 + 8):
                    conta[tela[y][x]] = conta.get(tela[y][x], 0) + 1
            if (lin, col) in forcado:
                papel, tinta = forcado[(lin, col)]
                if not set(conta) <= {papel, tinta}:
                    erros.append(f"célula ({lin},{col}): cores {sorted(conta)} fora de {papel}/{tinta}")
            else:
                ordem = sorted(conta, key=lambda c: -conta[c])
                if len(ordem) > 2:
                    erros.append(f"célula ({lin},{col}): {len(ordem)} cores {ordem}")
                papel = ordem[0]
                tinta = ordem[1] if len(ordem) > 1 else (PRETO if papel != PRETO else BRANCO)
            a = atributo(papel, tinta)
            if a is None:
                erros.append(f"célula ({lin},{col}): brilho diferente em {papel}/{tinta}")
                a = 0
            atributos[(lin, col)] = a
            cores[(lin, col)] = (papel, tinta)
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
    return bitmap, cores, atributos


def endereco_tela(y, col):
    return 0x4000 | ((y & 0xC0) << 5) | ((y & 7) << 8) | ((y & 0x38) << 2) | col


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


def rle(dados):
    r = comprimir(dados)
    assert descomprimir(r, len(dados)) == dados
    return r


def nomes_status(por_coluna=False):
    """Nomes das teclas amarelas para a linha de status: 8 linhas de
    pixels, largura em bytes mínima. Com por_coluna, os 8 bytes de cada
    coluna vêm seguidos (um ladrilho por vez)."""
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
        ordem = [(yy, b) for yy in range(8) for b in range(wb)]
        if por_coluna:
            ordem.sort(key=lambda p: (p[1], p[0]))
        dados = bytearray()
        for yy, b in ordem:
            v = 0
            for k in range(8):
                v = (v << 1) | img[yy][b * 8 + k]
            dados.append(v)
        nomes_bits.append((wb, bytes(dados)))
    return nomes_bits


# ---------------------------------------------------------------------
# Arquivo C


def bytes_c(dados, recuo="    "):
    linhas = []
    for i in range(0, len(dados), 16):
        linhas.append(recuo + ", ".join(f"0x{b:02X}" for b in dados[i:i + 16]) + ",")
    return "\n".join(linhas)


def realces():
    return {cod: (lin, col, w, h) for cod, lin, col, w, h, _, _ in teclas}


def gravar_c(maquina, tabelas, nomes_por_coluna=False, constantes=()):
    """tabelas: lista de (comentário, nome, bytes prontos)."""
    realce = realces()
    saida = []
    saida.append("/* Gerado por tools/gerar_teclado.py; não edite à mão. */\n")
    saida.append("#include <stdint.h>\n")
    for nome, valor in constantes:
        saida.append(f"const uint8_t {nome} = {valor};\n")
    for comentario, nome, dados in tabelas:
        saida.append(comentario)
        saida.append(f"const uint8_t {nome}[{len(dados)}] = {{\n{bytes_c(dados)}\n}};\n")
    saida.append("/* Células que acendem em cada tecla: linha, coluna, largura, altura. */")
    saida.append("const uint8_t tt_realce[33][4] = {")
    for cod in range(33):
        r = realce.get(cod, (0, 0, 0, 0))
        saida.append(f"    {{ {r[0]:2d}, {r[1]:2d}, {r[2]}, {r[3]} }},")
    saida.append("};\n")
    if nomes_por_coluna:
        saida.append("/* Nomes das teclas amarelas (8 bytes de cada coluna, em seguida). */")
    else:
        saida.append("/* Nomes das teclas amarelas (8 linhas de pixels cada). */")
    offs, todos = [], bytearray()
    nomes_bits = nomes_status(nomes_por_coluna)
    for wb, d in nomes_bits:
        offs.append(len(todos))
        todos += d
    saida.append("const uint8_t tt_nome_largura[10] = { " + ", ".join(str(wb) for wb, _ in nomes_bits) + " };")
    saida.append("const uint16_t tt_nome_inicio[10] = { " + ", ".join(str(o) for o in offs) + " };")
    saida.append(f"const uint8_t tt_nomes[{len(todos)}] = {{\n{bytes_c(todos)}\n}};")
    destino = os.path.join(RAIZ, "src", maquina, "teclado_tela_dados.c")
    with open(destino, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(saida) + "\n")
    tamanhos = ", ".join(f"{nome} {len(dados)}" for _, nome, dados in tabelas)
    print(f"{tamanhos}, nomes {len(todos)} bytes -> {os.path.relpath(destino, RAIZ)}")


def gerar_zx(bitmap, atributos):
    # Bitmap na ordem da memória de vídeo (0x4800..0x57FF = linhas 8..23).
    memoria = {endereco_tela(y, col): b for (y, col), b in bitmap.items()}
    bytes_tela = bytes(memoria[a] for a in range(0x4800, 0x5800))
    bytes_atrib = bytes(atributos[(lin, col)] for lin in range(LIN0, LIN1 + 1) for col in range(32))
    gravar_c("zx", [
        ("/* Linhas 8..23 da tela (0x4800..0x57FF), comprimidas (PackBits). */",
         "tt_tela", rle(bytes_tela)),
        ("/* Atributos das linhas 8..23 (0x5900..0x5AFF), comprimidos. */",
         "tt_atributos", rle(bytes_atrib)),
    ])


def gerar_msx(bitmap, cores):
    # Screen 2 com a tabela de nomes 0..255 em cada terço: o byte da linha
    # y da célula (lin, col) fica em lin * 256 + col * 8 + (y & 7), nas
    # tabelas de padrões (0x0000) e de cores (0x2000).
    padroes = bytearray()
    cor_bytes = bytearray()
    for lin in range(LIN0, LIN1 + 1):
        for col in range(32):
            papel, tinta = cores[(lin, col)]
            cor = (MSX[tinta] << 4) | MSX[papel]
            for y in range(8):
                padroes.append(bitmap[(lin * 8 + y, col)])
                cor_bytes.append(cor)
    gravar_c("msx", [
        ("/* Padrões das linhas 8..23 (VRAM 0x0800..0x17FF), comprimidos (PackBits). */",
         "tt_padroes", rle(bytes(padroes))),
        ("/* Cores das linhas 8..23 (VRAM 0x2800..0x37FF), comprimidas. */",
         "tt_cores", rle(bytes(cor_bytes))),
    ])


def indices_sms(papel, tinta, acende):
    if acende:
        for (c1, i1), (c2, i2) in SMS_PARES:
            if (papel, tinta) == (c1, c2):
                return i1, i2
            if (papel, tinta) == (c2, c1):
                return i2, i1
        raise ValueError(f"par sem paleta: {papel}/{tinta}")
    return SMS_FUNDO[papel], SMS_FUNDO[tinta]


def cantos_cursor():
    """Cantos do cursor em volta de cada tecla: topo e base (já com o -1
    dos sprites do modo 4) e o x dos quatro cantos. O cursor fica 4 pixels
    para fora; em A, B, C e D ele acompanha a inclinação da tecla."""
    fora, canto = 4, 8
    cantos = {}
    for cod, (lin, col, w, h) in realces().items():
        x0 = x1 = col * 8                     # esquerda em cima e embaixo
        largura = w * 8
        if cod <= 4:
            x0, x1, largura = col * 8 - 1, col * 8 - 8, 25
        cantos[cod] = [lin * 8 - fora - 1, (lin + h) * 8 + fora - canto - 1,
                       x0 - fora, x0 + largura + fora - canto,
                       x1 - fora, x1 + largura + fora - canto]
    return cantos


def gerar_sms(bitmap, cores):
    # Um ladrilho é uma máscara de 8 bytes (1 = tinta) e um byte com os
    # índices de cor (tinta << 4 | papel). O 0 é o corpo do aparelho e o 1 é
    # o preto do painel: display_tela.c conta com isso.
    def pixels(mascara, papel, tinta):
        return tuple(tinta if (b >> (7 - x)) & 1 else papel for b in mascara for x in range(8))

    acende = {(lin + dl, col + dc) for lin, col, w, h in realces().values()
              for dl in range(h) for dc in range(w)}
    numero, mascaras, cor_bytes = {}, bytearray(), bytearray()

    def ladrilho(mascara, papel, tinta):
        chave = pixels(mascara, papel, tinta)
        if chave not in numero:
            numero[chave] = len(numero)
            mascaras.extend(mascara)
            cor_bytes.append((tinta << 4) | papel)
        return numero[chave]

    ladrilho([0] * 8, SMS_FUNDO[CORPO], SMS_FUNDO[PRETO])
    ladrilho([0] * 8, SMS_FUNDO[PRETO], SMS_FUNDO[BRANCO])
    mapa = bytearray()
    for lin in range(LIN0, LIN1 + 1):
        for col in range(32):
            papel, tinta = indices_sms(*cores[(lin, col)], (lin, col) in acende)
            n = ladrilho([bitmap[(lin * 8 + y, col)] for y in range(8)], papel, tinta)
            if n > 254:        # o total também tem de caber num byte
                sys.exit("mais de 255 ladrilhos no teclado do Master System")
            mapa.append(n)
    cantos = cantos_cursor()
    gravar_c("sms", [
        ("/* Ladrilhos do teclado: máscara de 8 bytes de cada um (1 = tinta)... */",
         "tt_mascaras", bytes(mascaras)),
        ("/* ... e as cores (tinta << 4 | papel), índices da paleta. */",
         "tt_cores", bytes(cor_bytes)),
        ("/* Ladrilho de cada célula das linhas 8..23. */",
         "tt_mapa", bytes(mapa)),
        ("/* Cursor em cada tecla (6 bytes): y de cima, y de baixo, x dos cantos\n"
         " * de cima (esquerda, direita) e de baixo. */",
         "tt_cursor", bytes(b for cod in range(33) for b in cantos.get(cod, [0] * 6))),
    ], nomes_por_coluna=True, constantes=[("tt_total", len(numero))])
    print(f"Master System: {len(numero)} ladrilhos")


# ---------------------------------------------------------------------
# Prévia em PNG (3x), com a borda e a tecla do argumento realçada.

PALETA_ZX = {0: (0, 0, 0), 1: (0, 0, 0xD7), 2: (0xD7, 0, 0), 3: (0xD7, 0, 0xD7),
             4: (0, 0xD7, 0), 5: (0, 0xD7, 0xD7), 6: (0xD7, 0xD7, 0), 7: (0xD7, 0xD7, 0xD7)}

# TMS9918, como no openMSX.
PALETA_MSX = [(0, 0, 0), (0, 0, 0), (33, 200, 66), (94, 220, 120), (84, 85, 237),
              (125, 118, 252), (212, 82, 77), (66, 235, 245), (252, 85, 84),
              (255, 121, 120), (212, 193, 84), (230, 206, 128), (33, 176, 59),
              (201, 91, 186), (204, 204, 204), (255, 255, 255)]


def rgb_zx(cor):
    indice, brilho = cor
    r, g, b = PALETA_ZX[indice]
    if brilho:
        r, g, b = (0xFF if r else 0, 0xFF if g else 0, 0xFF if b else 0)
    return r, g, b


def rgb_msx(cor):
    return PALETA_MSX[MSX[cor]]


def rgb_sms(cor):
    c = SMS[cor]
    return tuple(((c >> k) & 3) * 85 for k in (0, 2, 4))


def gravar_png(caminho, bitmap, cores, rgb, realcar=None):
    realce = realces()
    acesa = set()
    if realcar in realce:
        lin, col, w, h = realce[realcar]
        acesa = {(lin + dl, col + dc) for dl in range(h) for dc in range(w)}
    escala, borda = 3, 8
    largura = (LARGURA + 2 * borda) * escala
    altura = ((LIN1 - LIN0 + 1) * 8 + 2 * borda) * escala
    fundo = rgb(CORPO)
    linhas = []
    for py in range(altura // escala):
        linha = []
        for px in range(largura // escala):
            x, y = px - borda, py - borda + LIN0 * 8
            if 0 <= x < LARGURA and LIN0 * 8 <= y < (LIN1 + 1) * 8:
                lin, col = y // 8, x // 8
                papel, tinta = cores[(lin, col)]
                bit = (bitmap[(y, col)] >> (7 - (x & 7))) & 1
                if (lin, col) in acesa:
                    bit ^= 1
                c = rgb(tinta if bit else papel)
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


# ---------------------------------------------------------------------

os.makedirs(os.path.join(RAIZ, "build"), exist_ok=True)
realcar = int(sys.argv[1]) if len(sys.argv) > 1 else None

desenhar(AJUDA['zx'])
bitmap, cores, atributos = converter()
gerar_zx(bitmap, atributos)
gravar_png(os.path.join(RAIZ, "build", "teclado_zx.png"), bitmap, cores, rgb_zx, realcar)

desenhar(AJUDA['msx'])
bitmap, cores, atributos = converter()
gerar_msx(bitmap, cores)
gravar_png(os.path.join(RAIZ, "build", "teclado_msx.png"), bitmap, cores, rgb_msx, realcar)

desenhar(AJUDA['sms'])
bitmap, cores, atributos = converter()
gerar_sms(bitmap, cores)
gravar_png(os.path.join(RAIZ, "build", "teclado_sms.png"), bitmap, cores, rgb_sms, realcar)
