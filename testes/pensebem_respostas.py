#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Simulador do gerador de respostas do Pense Bem (TecToy) / Smart Start (VTech).

Você digita o código de 3 dígitos (o "seed") no formato BBS:
    BB = numero do livro  (01 a 99)
    S  = secao            (1 a 6)
...e o programa devolve as respostas corretas (A, B, C ou D).

Como funciona o algoritmo (reconstruido por engenharia reversa, confere 100%
com as amostras do aparelho real):

  - Existe um "gabarito base" = as 150 respostas do livro #1  (PATTERN1).
  - Cada livro seguinte e gerado a partir do anterior por uma ROTACAO CICLICA
    de 1 posicao a esquerda sobre as 150 respostas (a resposta da pergunta q
    vem da pergunta q+1 do livro anterior; a 150a "da a volta" para a 1a).
  - EXCETO em 6 posicoes fixas por livro (a 15a pergunta de cada uma das 5
    secoes + a ultima), onde se soma um pequeno deslocamento 0..3 lido de uma
    segunda tabela (PATTERN2). Tudo em aritmetica modulo 4 (A=0, B=1, C=2, D=3).

  A secao apenas escolhe QUAL janela de 30 perguntas das 150 e usada; ela nao
  altera as respostas:
        secao 1 -> perguntas 1..30      secao 4 -> perguntas 91..120
        secao 2 -> perguntas 31..60     secao 5 -> perguntas 121..150
        secao 3 -> perguntas 61..90     secao 6 -> revisao (30 sorteadas)
"""

import sys
import random

# ---------------------------------------------------------------------------
# Tabelas extraidas da reconstrucao (PATTERN1 = 150 simbolos, PATTERN2 = 588)
# ---------------------------------------------------------------------------
PATTERN1 = ("dbaadcbdaadcbbc"
            "bdddbdababdacac"
            "cbdababdacaccbd"
            "bbcdcdddacaabca"
            "abadbbbcdcdddac"
            "cbadbadbbddccba"
            "dbadbbdcccbadba"
            "bbdabbdabdabccd"
            "dccddaacdbbddbb"
            "cdcbbbdabdddcdc")

PATTERN2 = ("22221202301023123110332032313302"
            "03022121320233203323333220221221"
            "30303330010113102300312222030031"
            "22201303322312111332102302332023"
            "12033033201101201022100330112212"
            "31101032132131211313212111330313"
            "23120203032010023131303302312120"
            "03233301131332001130130102322321"
            "00101020113320201200223033300200"
            "20332303233320232301303322112030"
            "33000131223323032222211303211222"
            "01022012130321201023122111120300"
            "31213021320123211301301322230130"
            "22030130333312012220221103001133"
            "10031131131230212010110223103300"
            "32322123132020333001212020032303"
            "10302221221023033011310303012012"
            "12012031321213323020123321303210"
            "013020120331")

# As 6 posicoes (0-indexadas) que "quebram" a rotacao em cada livro
OFFSET_POS = (14, 44, 74, 104, 134, 149)

QUESTIONS_PER_BOOK = 150
SECTION_SIZE = 30


# ---------------------------------------------------------------------------
# Reconstrucao da matriz completa (99 livros x 150 respostas)
# ---------------------------------------------------------------------------
def build_books():
    """Devolve uma lista de 99 livros; cada livro = lista de 150 ints (0..3)."""
    p = [ord(c) - ord('a') for c in PATTERN1]      # livro #1
    books = [p[:]]
    offs = iter(int(c) for c in PATTERN2)
    for _ in range(1, 99):                          # gera livros #2 .. #99
        first = p[0]
        for q in range(QUESTIONS_PER_BOOK):
            v = next(offs) if q in OFFSET_POS else 0
            prev = first if q == QUESTIONS_PER_BOOK - 1 else p[q + 1]
            p[q] = (prev + v) % 4
        books.append(p[:])
    return books


BOOKS = build_books()


def _letters(int_list):
    return [chr(ord('A') + n) for n in int_list]


# ---------------------------------------------------------------------------
# Auto-teste silencioso: garante que o algoritmo nao foi corrompido.
# (valores conferidos contra as amostras do aparelho real)
# ---------------------------------------------------------------------------
_SELFTEST = {
    "031": list("AADCBDAADCBBCDDDDBDABABDACACCB"),   # livro 03, secao 1
    "035": list("CDDAACDBBDDBBDACBBBDABDDDCDCBB"),   # livro 03, secao 5
}
for _code, _expected in _SELFTEST.items():
    _bb, _s = int(_code[:2]), int(_code[2])
    _slice = BOOKS[_bb - 1][(_s - 1) * SECTION_SIZE:_s * SECTION_SIZE]
    assert _letters(_slice) == _expected, "Falha no auto-teste: tabelas corrompidas!"


# ---------------------------------------------------------------------------
# Logica de consulta a partir do codigo de 3 digitos
# ---------------------------------------------------------------------------
class CodeError(ValueError):
    pass


def parse_code(code):
    """Valida o codigo BBS e devolve (book, section). Levanta CodeError."""
    code = code.strip()
    if len(code) != 3 or not code.isdigit():
        raise CodeError("O codigo deve ter exatamente 3 digitos (ex.: 031).")
    book = int(code[:2])
    section = int(code[2])
    if section < 1 or section > 6:
        raise CodeError(f"Secao invalida ({section}). Use de 1 a 6.")
    if book < 1:
        raise CodeError("Numero de livro invalido (00). Use de 01 a 99.")
    return book, section


def answers_for_code(code, count=None, seed=None):
    """
    Devolve uma lista de tuplas (numero_da_pergunta, letra) para o codigo dado.

    - Secoes 1..5: a janela fixa de 30 perguntas (ou as primeiras `count`).
    - Secao 6 (revisao): sorteia 1 pergunta de cada "pagina" de 5, como o
      aparelho faz. Passe `seed` para resultado reproduzivel.
    """
    book, section = parse_code(code)
    vec = BOOKS[book - 1]

    if section == 6:
        rng = random.Random(seed)
        pairs = []
        for page in range(SECTION_SIZE):          # 150 / 5 = 30 paginas
            q = page * 5 + rng.randint(0, 4)
            pairs.append((q + 1, chr(ord('A') + vec[q])))
    else:
        start = (section - 1) * SECTION_SIZE
        pairs = [(start + i + 1, chr(ord('A') + vec[start + i]))
                 for i in range(SECTION_SIZE)]

    if count is not None:
        pairs = pairs[:count]
    return book, section, pairs


# ---------------------------------------------------------------------------
# Apresentacao
# ---------------------------------------------------------------------------
def warn_quirks(book, section):
    """Avisos sobre peculiaridades do aparelho real (nao impedem o calculo)."""
    notes = []
    if book in (17, 18, 19):
        notes.append(f"o aparelho real REJEITAVA o livro {book:02d} "
                     f"(mostro as respostas mesmo assim).")
    if section == 6:
        notes.append("secao 6 e modo REVISAO: as 30 perguntas sao sorteadas "
                     "a cada jogada (rode de novo para outro sorteio).")
    return notes


def format_answers(book, section, pairs):
    out = []
    out.append(f"Livro {book:02d}, secao {section}  ->  {len(pairs)} respostas")
    for note in warn_quirks(book, section):
        out.append(f"  (nota: {note})")
    out.append("")
    # sequencia compacta
    out.append("  " + " ".join(letter for _, letter in pairs))
    out.append("")
    # lista numerada, em linhas de 10
    line = []
    for i, (qnum, letter) in enumerate(pairs, 1):
        line.append(f"P{qnum:>3}:{letter}")
        if i % 10 == 0:
            out.append("  " + "   ".join(line))
            line = []
    if line:
        out.append("  " + "   ".join(line))
    return "\n".join(out)


def run_one(code, count=None):
    try:
        book, section, pairs = answers_for_code(code, count=count)
    except CodeError as e:
        print(f"  [codigo invalido] {e}")
        return
    print(format_answers(book, section, pairs))


def interactive():
    print(__doc__.strip())
    print("\n" + "=" * 60)
    print("Digite o codigo de 3 digitos (ex.: 031). ENTER vazio ou 'q' sai.")
    print("Para limitar a quantidade, digite 'codigo qtd' (ex.: 031 16).")
    print("=" * 60)
    while True:
        try:
            raw = input("\nCodigo > ").strip()
        except (EOFError, KeyboardInterrupt):
            print()
            break
        if raw == "" or raw.lower() in ("q", "sair", "exit", "quit"):
            break
        parts = raw.split()
        code = parts[0]
        count = None
        if len(parts) > 1:
            try:
                count = int(parts[1])
            except ValueError:
                print("  [aviso] quantidade ignorada (nao e um numero).")
        print()
        run_one(code, count=count)


def main(argv):
    # Uso em linha de comando:  python3 pensebem_respostas.py 031 [qtd]
    if len(argv) > 1:
        code = argv[1]
        count = int(argv[2]) if len(argv) > 2 else None
        run_one(code, count=count)
    else:
        interactive()


if __name__ == "__main__":
    try:
        main(sys.argv)
    except BrokenPipeError:
        # ex.: saida canalizada para 'head'; encerra sem traceback
        try:
            sys.stdout.close()
        except Exception:
            pass
