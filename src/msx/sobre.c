/*
 * Tela "Sobre" no MSX: cartão branco nas linhas do teclado (8..20), com o
 * texto na fonte da BIOS (a variável CGPNT aponta para ela; a BIOS está
 * sempre na página 0 com o cartucho rodando). A fonte do MSX não tem o
 * (c), que vai desenhado aqui; o 'é' é o 'e' com um acento nas duas
 * linhas de cima, que no 'e' são vazias. Assim não depende do conjunto de
 * caracteres de cada modelo (internacional, japonês, brasileiro).
 */

#include <intrinsic.h>
#include "display.h"
#include "sobre.h"
#include "teclado_tela.h"
#include "vdp.h"

#define LIN0    8
#define LIN1   20
#define COR_TEXTO  CORES(COR_AZUL, COR_BRANCO)
#define COR_DICA   CORES(COR_VERMELHO, COR_BRANCO)

#define COPYRIGHT  "\x7F"
#define E_AGUDO    "\x80"
#define CGPNT      ((const uint8_t **)0xF920)

extern uint8_t teclado_alguma(void);    /* teclado.c */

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

static const uint8_t copyright[8] = {
    0x3C, 0x42, 0x99, 0xA1, 0xA1, 0x99, 0x42, 0x3C
};

static void letra(uint8_t col, uint8_t lin, uint8_t c)
{
    static uint8_t g[8];
    const uint8_t *f;
    uint8_t y;

    if (c == 0x7F) {
        f = copyright;
    } else {
        f = *CGPNT + ((uint16_t)(c == 0x80 ? 'e' : c) << 3);
    }
    for (y = 0; y < 8; ++y)
        g[y] = f[y];
    if (c == 0x80) {
        g[0] |= 0x10;
        g[1] |= 0x20;
    }
    vdp_quantos = 8;
    vdp_endereco_escrita(VDP_PADRAO(col, lin));
    vdp_escrever(g);
}

/* Espera o teclado mudar de estado, mantendo o display em dia. */
static void esperar_teclado(uint8_t apertada)
{
    while (!teclado_alguma() != !apertada) {
        intrinsic_halt();
        display_atualizar();
    }
}

void sobre_mostrar(void)
{
    const char *s = texto;
    const char *fim;
    uint8_t lin, col;

    for (lin = LIN0; lin <= LIN1; ++lin) {
        vdp_quantos = 256;
        vdp_endereco_escrita(VDP_PADRAO(0, lin));
        vdp_preencher(0);
        vdp_endereco_escrita(VDP_COR(0, lin));
        vdp_preencher(lin == LINHA_DICA ? COR_DICA : COR_TEXTO);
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

    esperar_teclado(0);         /* solta o F5 */
    esperar_teclado(1);
    esperar_teclado(0);
    teclado_tela_desenhar();
}
