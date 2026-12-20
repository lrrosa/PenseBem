/*
 * Tela "Sobre": cartão branco nas linhas do teclado (8..20), com o texto
 * na fonte da ROM (a variável CHARS aponta para ela, no Spectrum e no
 * TK90X). Na fonte da ROM, 0x7F é o (c); o 'é' é o 'e' com um acento
 * desenhado nas duas linhas de cima, que no 'e' são vazias.
 */

#include <arch/zx.h>
#include <intrinsic.h>
#include <string.h>
#include <z80.h>
#include "display.h"
#include "sobre.h"
#include "teclado_tela.h"

#define LIN0    8
#define LIN1   20
#define ATTR_TEXTO  (PAPER_WHITE | INK_BLUE | BRIGHT)
#define ATTR_DICA   (PAPER_WHITE | INK_RED | BRIGHT)

#define COPYRIGHT  "\x7F"
#define E_AGUDO    "\x80"
#define CHARS      ((const uint8_t **)23606)

/* Uma linha da tela por '\n', a partir da linha LIN0. */
static const char texto[] =
    "\n"
    COPYRIGHT " 2026 - Leonardo Roman da Rosa\n"
    "GPL v.3\n"
    "\n"
    "Baseado no trabalho de\n"
    "L. Pereira e Felipe Sanches\n"
    "\n"
    "\"Pense Bem\" " E_AGUDO " marca registrada\n"
    "da Tectoy.\n"
    "\n"
    "\n"
    "Aperte uma tecla";

#define LINHA_DICA 19

static void letra(uint8_t col, uint8_t lin, uint8_t c)
{
    const uint8_t *g;
    uint8_t *p = zx_cxy2saddr(col, lin);
    uint8_t y;

    g = *CHARS + ((uint16_t)(c == 0x80 ? 'e' : c) << 3);
    for (y = 0; y < 8; ++y, p += 256)
        *p = *g++;
    if (c == 0x80) {
        p -= 8 * 256;
        p[0] |= 0x08;
        p[256] |= 0x10;
    }
}

/* Alguma tecla do Spectrum apertada, mapeada ou não. */
static uint8_t alguma_tecla(void)
{
    return ~z80_inp(0x00FE) & 0x1F;
}

/* Espera a tecla mudar de estado, mantendo o display em dia. */
static void esperar_teclado(uint8_t apertada)
{
    while (!alguma_tecla() != !apertada) {
        intrinsic_halt();
        display_atualizar();
    }
}

void sobre_mostrar(void)
{
    const char *s = texto;
    const char *fim;
    uint8_t *p;
    uint8_t lin, y, col;

    for (lin = LIN0; lin <= LIN1; ++lin) {
        /* Numa variável antes de somar: o sccz80 multiplica por 2 a soma
         * feita direto no retorno de zx_cxy2saddr(). */
        p = zx_cxy2saddr(0, lin);
        for (y = 0; y < 8; ++y, p += 256)
            memset(p, 0, 32);
        memset(zx_cxy2aaddr(0, lin), lin == LINHA_DICA ? ATTR_DICA : ATTR_TEXTO, 32);
    }

    for (lin = LIN0; *s; ++lin) {
        for (fim = s; *fim && *fim != '\n'; ++fim)
            ;
        col = (32 - (uint8_t)(fim - s)) / 2;
        while (s != fim)
            letra(col++, lin, *s++);
        if (*s)
            ++s;
    }

    esperar_teclado(0);         /* solta o ? */
    esperar_teclado(1);
    esperar_teclado(0);
    teclado_tela_desenhar();
}
