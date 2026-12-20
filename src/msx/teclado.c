/*
 * Leitura direta da matriz de teclado do MSX (PPI: porta 0xAA escolhe a
 * linha, porta 0xA9 lê as 8 teclas dela), sem a BIOS.
 *
 * Mapeamento (posicional, como no Spectrum):
 *   0-9            dígitos (0 também é PAUSA)
 *   A B C D        respostas
 *   RETURN         ENTER
 *   L              LIVRO
 *   SPACE          LIGA
 *   STOP           DESL
 *   F1 F2 F3 F4    +  -  x  ÷
 *   Q W E R T Y U I O P   as 10 teclas amarelas, na ordem do aparelho
 *   F5             tela Sobre
 *
 * As letras e os dígitos ficam no mesmo lugar da matriz em todos os MSX
 * de teclado QWERTY (internacional, japonês, Expert, Hotbit); os sinais
 * mudam de lugar, por isso as operações ficam nas teclas de função.
 */

#include "teclado.h"

extern uint8_t teclado_linha(uint8_t linha) __z88dk_fastcall;   /* teclado_asm.asm */

#define LINHAS 9

/* Linhas 0..8 da matriz; dentro de cada uma, bit 0 primeiro. */
static const uint8_t mapa[LINHAS][8] = {
    /* 0  1  2  3  4  5  6  7 */
    { TECLA_0, TECLA_1, TECLA_2, TECLA_3, TECLA_4, TECLA_5, TECLA_6, TECLA_7 },
    /* 8  9  -  =  \  [  ]  ; */
    { TECLA_8, TECLA_9, 0, 0, 0, 0, 0, 0 },
    /* '  `  ,  .  /  (acento)  A  B */
    { 0, 0, 0, 0, 0, 0, TECLA_A, TECLA_B },
    /* C  D  E  F  G  H  I  J */
    { TECLA_C, TECLA_D, TECLA_MULTIPLICACAO, 0, 0, 0, TECLA_MEMORIA_TONS, 0 },
    /* K  L  M  N  O  P  Q  R */
    { 0, TECLA_LIVRO, 0, 0, TECLA_NUMERO_DO_MEIO, TECLA_ADIVINHE_O_NUMERO,
      TECLA_ADICAO, TECLA_DIVISAO },
    /* S  T  U  V  W  X  Y  Z */
    { 0, TECLA_ARITMETICA, TECLA_SIGA_ME, 0, TECLA_SUBTRACAO, 0, TECLA_OPERACAO, 0 },
    /* SHIFT  CTRL  GRAPH  CAPS  CODE  F1  F2  F3 */
    { 0, 0, 0, 0, 0, TECLA_MAIS, TECLA_MENOS, TECLA_VEZES },
    /* F4  F5  ESC  TAB  STOP  BS  SELECT  RETURN */
    { TECLA_DIVIDIDO, TECLA_SOBRE, 0, 0, TECLA_DESL, 0, 0, TECLA_ENTER },
    /* SPACE  HOME  INS  DEL  esquerda  cima  baixo  direita */
    { TECLA_LIGA, 0, 0, 0, 0, 0, 0, 0 },
};

uint8_t teclado_ler(void)
{
    uint8_t i, j, bits, tecla;

    /* STOP (DESL) antes de SPACE (LIGA), como o BREAK do Spectrum. */
    for (i = 0; i < LINHAS; ++i) {
        bits = teclado_linha(i);
        for (j = 0; bits; ++j, bits >>= 1) {
            if (bits & 1) {
                tecla = mapa[i][j];
                if (tecla)
                    return tecla;
            }
        }
    }
    return TECLA_NENHUMA;
}

uint8_t teclado_alguma(void)
{
    uint8_t i;

    for (i = 0; i < 11; ++i)            /* 9 e 10: teclado numérico */
        if (teclado_linha(i))
            return 1;
    return 0;
}
