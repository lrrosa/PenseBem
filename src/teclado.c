/*
 * Leitura direta da matriz de teclado do Spectrum (porta 0xFE),
 * sem usar a ROM: funciona igual no ZX Spectrum 48K e no TK90X.
 *
 * Mapeamento (posicional):
 *   0-9            dígitos (0 também é PAUSA)
 *   A B C D        respostas
 *   ENTER          ENTER
 *   L              LIVRO
 *   SPACE          LIGA
 *   CAPS+SPACE     DESL (BREAK)
 *   SYM+K / J      +  /  -
 *   SYM+B / V      x  /  ÷
 *   Q W E R T Y U I O P   as 10 teclas amarelas, na ordem do aparelho
 *   SYM+C (?)      tela Sobre
 */

#include <z80.h>
#include "teclado.h"

/* Meias-fileiras na ordem 0xFE, 0xFD, 0xFB, 0xF7, 0xEF, 0xDF, 0xBF, 0x7F;
 * dentro de cada uma, bit 0 = tecla mais à esquerda/externa. */
static const uint8_t mapa[8][5] = {
    /* CAPS  Z  X  C  V */
    { 0, 0, 0, TECLA_C, 0 },
    /* A  S  D  F  G */
    { TECLA_A, 0, TECLA_D, 0, 0 },
    /* Q  W  E  R  T */
    { TECLA_ADICAO, TECLA_SUBTRACAO, TECLA_MULTIPLICACAO, TECLA_DIVISAO, TECLA_ARITMETICA },
    /* 1  2  3  4  5 */
    { TECLA_1, TECLA_2, TECLA_3, TECLA_4, TECLA_5 },
    /* 0  9  8  7  6 */
    { TECLA_0, TECLA_9, TECLA_8, TECLA_7, TECLA_6 },
    /* P  O  I  U  Y */
    { TECLA_ADIVINHE_O_NUMERO, TECLA_NUMERO_DO_MEIO, TECLA_MEMORIA_TONS, TECLA_SIGA_ME, TECLA_OPERACAO },
    /* ENTER  L  K  J  H */
    { TECLA_ENTER, TECLA_LIVRO, 0, 0, 0 },
    /* SPACE  SYM  M  N  B */
    { TECLA_LIGA, 0, 0, 0, TECLA_B },
};

/* Com SYMBOL SHIFT apertado só valem os operadores e o ?, como
 * impressos nas teclas do Spectrum. */
static const uint8_t mapa_sym[8][5] = {
    { 0, 0, 0, TECLA_SOBRE, TECLA_DIVIDIDO },   /* SYM+C = ?, SYM+V = / */
    { 0 }, { 0 }, { 0 }, { 0 }, { 0 },
    { 0, 0, TECLA_MAIS, TECLA_MENOS, 0 }, /* SYM+K = +, SYM+J = - */
    { 0, 0, 0, 0, TECLA_VEZES },      /* SYM+B = * */
};

uint8_t teclado_ler(void)
{
    uint8_t linhas[8];
    uint8_t i, j, bits, caps, sym, tecla;
    uint8_t alto = 0xFE;

    for (i = 0; i < 8; ++i) {
        linhas[i] = ~z80_inp(((uint16_t)alto << 8) | 0xFE) & 0x1F;
        alto = (alto << 1) | 1;
    }

    caps = linhas[0] & 0x01;
    sym = linhas[7] & 0x02;
    linhas[0] &= ~0x01;
    linhas[7] &= ~0x02;

    if (caps && (linhas[7] & 0x01))
        return TECLA_DESL;

    for (i = 0; i < 8; ++i) {
        bits = linhas[i];
        for (j = 0; bits; ++j, bits >>= 1) {
            if (bits & 1) {
                tecla = sym ? mapa_sym[i][j] : mapa[i][j];
                if (tecla)
                    return tecla;
            }
        }
    }
    return TECLA_NENHUMA;
}
