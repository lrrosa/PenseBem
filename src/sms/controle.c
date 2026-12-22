/*
 * Leitura das teclas do Pense Bem pelo controle. Ver controle.h.
 */

#include "controle.h"
#include "teclado.h"
#include "vdp.h"

extern unsigned char pause_flag;        /* do CRT: inverte a cada PAUSE */

#define NADA        TECLA_NENHUMA
#define ADIC        TECLA_ADICAO
#define SUBT        TECLA_SUBTRACAO
#define MULT        TECLA_MULTIPLICACAO
#define DIVI        TECLA_DIVISAO
#define ARIT        TECLA_ARITMETICA
#define OPER        TECLA_OPERACAO
#define SIGA        TECLA_SIGA_ME
#define TONS        TECLA_MEMORIA_TONS
#define MEIO        TECLA_NUMERO_DO_MEIO
#define ADIV        TECLA_ADIVINHE_O_NUMERO

/*
 * Para onde o cursor vai de cada tecla: cima, baixo, esquerda, direita.
 * As fileiras dão a volta nas pontas e as colunas também:
 *
 *   A  B  C  D   ENTER LIVRO DESL LIGA
 *   |  |  |  |     +     -    x    ÷
 *   0  1  2  3  4  5  6  7  8  9
 *   as dez amarelas
 */
const uint8_t controle_vizinhos[33][4] = {
    { NADA, NADA, NADA, NADA },
    { SUBT,    TECLA_0, TECLA_LIGA,  TECLA_B },             /* A */
    { MULT,    TECLA_2, TECLA_A,     TECLA_C },             /* B */
    { DIVI,    TECLA_3, TECLA_B,     TECLA_D },             /* C */
    { ARIT,    TECLA_4, TECLA_C,     TECLA_ENTER },         /* D */
    { SIGA,    TECLA_MAIS,     TECLA_D,     TECLA_LIVRO },  /* ENTER */
    { TONS,    TECLA_MENOS,    TECLA_ENTER, TECLA_DESL },   /* LIVRO */
    { MEIO,    TECLA_VEZES,    TECLA_LIVRO, TECLA_LIGA },   /* DESL */
    { ADIV,    TECLA_DIVIDIDO, TECLA_DESL,  TECLA_A },      /* LIGA */
    { TECLA_ENTER, TECLA_6, TECLA_D,     TECLA_MENOS },     /* + */
    { TECLA_LIVRO, TECLA_7, TECLA_MAIS,  TECLA_VEZES },     /* - */
    { TECLA_DESL,  TECLA_8, TECLA_MENOS, TECLA_DIVIDIDO },  /* x */
    { TECLA_LIGA,  TECLA_9, TECLA_VEZES, TECLA_A },         /* ÷ */
    { TECLA_A,        ADIC, TECLA_9, TECLA_1 },             /* 0 */
    { TECLA_A,        SUBT, TECLA_0, TECLA_2 },
    { TECLA_B,        MULT, TECLA_1, TECLA_3 },
    { TECLA_C,        DIVI, TECLA_2, TECLA_4 },
    { TECLA_D,        ARIT, TECLA_3, TECLA_5 },
    { TECLA_MAIS,     OPER, TECLA_4, TECLA_6 },
    { TECLA_MAIS,     SIGA, TECLA_5, TECLA_7 },
    { TECLA_MENOS,    TONS, TECLA_6, TECLA_8 },
    { TECLA_VEZES,    MEIO, TECLA_7, TECLA_9 },
    { TECLA_DIVIDIDO, ADIV, TECLA_8, TECLA_0 },             /* 9 */
    { TECLA_0, TECLA_A,     ADIV, SUBT },                   /* amarelas */
    { TECLA_1, TECLA_A,     ADIC, MULT },
    { TECLA_2, TECLA_B,     SUBT, DIVI },
    { TECLA_3, TECLA_C,     MULT, ARIT },
    { TECLA_4, TECLA_D,     DIVI, OPER },
    { TECLA_5, TECLA_D,     ARIT, SIGA },
    { TECLA_6, TECLA_ENTER, OPER, TONS },
    { TECLA_7, TECLA_LIVRO, SIGA, MEIO },
    { TECLA_8, TECLA_DESL,  TONS, ADIV },
    { TECLA_9, TECLA_LIGA,  MEIO, ADIC }
};

/* Cantos do cursor: esquerda e direita em cima, esquerda e direita em
 * baixo. */
static const uint8_t cantos[4][8] = {
    { 0xFF, 0xFF, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0 },
    { 0xFF, 0xFF, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03 },
    { 0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xFF, 0xFF },
    { 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0xFF, 0xFF }
};

#define COR_CURSOR  15

static uint8_t pause_visto;

void controle_iniciar(void)
{
    uint8_t i;

    vdp_cores = CORES(COR_CURSOR, 0);   /* 0 = transparente nos sprites */
    vdp_endereco_escrita(VDP_LADRILHO(LAD_CURSOR));
    for (i = 0; i < 4; ++i)
        vdp_ladrilho(cantos[i]);
    controle_cursor = TECLA_LIGA;
    pause_visto = pause_flag;
}

uint8_t controle_pause(void)
{
    if (pause_flag == pause_visto)
        return 0;
    pause_visto ^= 1;
    return 1;
}

uint8_t teclado_ler(void)
{
    cursor_desenhar();
    if (controle_pause())
        return TECLA_SOBRE;
    return controle_tecla;
}
