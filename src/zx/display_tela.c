/*
 * Display de LEDs na tela do Spectrum: painel, barrinhas, rótulo e a
 * cópia de cada célula montada por display.c (display_tela_asm.asm).
 */

#include <arch/zx.h>
#include <string.h>
#include "display_dados.h"
#include "display_tela.h"

/* Posição do display na tela. */
#define TOPO_PX        12      /* linha de pixel do topo das células */
#define COLUNA_DIG1     6      /* coluna (em bytes) do dígito 1 */

/* Painel preto em volta dos dígitos (em células de 8x8); a última linha
 * tem o rótulo "Pense Bem" e as quatro barrinhas coloridas do aparelho. */
#define PAINEL_LIN0     1
#define PAINEL_LIN1     6
#define PAINEL_COL0     3
#define PAINEL_COL1    28

#define ATTR_PAINEL    (PAPER_BLACK | INK_RED | BRIGHT)
#define ATTR_ROTULO    (PAPER_BLACK | INK_WHITE)

uint8_t *da_tela;               /* canto da célula na tela (para o asm) */

extern void copiar_celula(void);

void tela_celula(uint8_t pos)
{
    da_tela = zx_pxy2saddr((COLUNA_DIG1 + (pos - 1) * CEL_BYTES) * 8, TOPO_PX);
    copiar_celula();
}

/* Barrinhas vermelha, amarela, azul e verde: 12x2 pixels cada, começando
 * no meio da coluna dada (nunca duas na mesma célula). */
static const uint8_t barra_coluna[4] = { 16, 19, 22, 25 };
static const uint8_t barra_cor[4] = { INK_RED, INK_YELLOW, INK_BLUE, INK_GREEN };
#define BARRA_Y  (PAINEL_LIN1 * 8 + 2)

static void desenhar_barras(void)
{
    uint8_t i, y, c;
    uint8_t *p;

    for (i = 0; i < 4; ++i) {
        c = barra_coluna[i];
        for (y = BARRA_Y; y < BARRA_Y + 2; ++y) {
            p = zx_pxy2saddr(c * 8, y);
            p[0] = 0x0F;
            p[1] = 0xFF;
        }
        p = zx_cxy2aaddr(c, PAINEL_LIN1);
        p[0] = p[1] = PAPER_BLACK | barra_cor[i] | BRIGHT;
    }
}

/* "Pense Bem" no lugar do "TECTOY" do aparelho. */
static void desenhar_rotulo(void)
{
    uint8_t y;
    const uint8_t *r = dd_rotulo;

    for (y = 0; y < ROTULO_LINHAS; ++y, r += ROTULO_BYTES)
        memcpy(zx_pxy2saddr(ROTULO_COLUNA * 8, ROTULO_Y + y), r, ROTULO_BYTES);
    memset(zx_cxy2aaddr(ROTULO_COLUNA, PAINEL_LIN1), ATTR_ROTULO, ROTULO_BYTES);
}

void tela_painel(void)
{
    uint8_t lin;

    for (lin = PAINEL_LIN0; lin <= PAINEL_LIN1; ++lin)
        memset(zx_cxy2aaddr(PAINEL_COL0, lin), ATTR_PAINEL,
               PAINEL_COL1 - PAINEL_COL0 + 1);
    desenhar_barras();
    desenhar_rotulo();
}
