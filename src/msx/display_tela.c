/*
 * Display de LEDs na tela do MSX (Screen 2): painel, barrinhas, rótulo e
 * a cópia de cada célula montada por display.c (display_tela_asm.asm).
 * Mesmo desenho e mesmas posições do Spectrum.
 */

#include "display_dados.h"
#include "display_tela.h"
#include "vdp.h"

/* Posição do display na tela. */
#define TOPO_PX        12      /* linha de pixel do topo das células */
#define COLUNA_DIG1     6      /* coluna (em células) do dígito 1 */

/* Painel preto em volta dos dígitos (em células de 8x8); a última linha
 * tem o rótulo "Pense Bem" e as quatro barrinhas coloridas do aparelho. */
#define PAINEL_LIN0     1
#define PAINEL_LIN1     6
#define PAINEL_COL0     3
#define PAINEL_COL1    28

#define COR_PAINEL     CORES(COR_VERMELHO, COR_PRETO)
#define COR_ROTULO     CORES(COR_CINZA, COR_PRETO)

uint16_t da_vram;               /* byte da 1a linha da célula (para o asm) */

extern void copiar_celula(void);

void tela_celula(uint8_t pos)
{
    da_vram = VDP_PADRAO(COLUNA_DIG1 + (pos - 1) * CEL_BYTES, TOPO_PX / 8) + (TOPO_PX & 7);
    copiar_celula();
}

/* Barrinhas vermelha, amarela, azul e verde: 12x2 pixels cada, começando
 * no meio da coluna dada (nunca duas na mesma célula). */
static const uint8_t barra_coluna[4] = { 16, 19, 22, 25 };
static const uint8_t barra_cor[4] = { COR_VERMELHO, COR_AMARELO, COR_AZUL, COR_VERDE };
static const uint8_t barra_padrao[2] = { 0x0F, 0xFF };
#define BARRA_Y  (PAINEL_LIN1 * 8 + 2)

static void desenhar_barras(void)
{
    uint8_t i, j;

    for (i = 0; i < 4; ++i) {
        for (j = 0; j < 2; ++j) {
            vdp_quantos = 2;
            vdp_endereco_escrita(VDP_PADRAO(barra_coluna[i] + j, PAINEL_LIN1) + (BARRA_Y & 7));
            vdp_preencher(barra_padrao[j]);
            vdp_quantos = 8;
            vdp_endereco_escrita(VDP_COR(barra_coluna[i] + j, PAINEL_LIN1));
            vdp_preencher(CORES(barra_cor[i], COR_PRETO));
        }
    }
}

/* "Pense Bem" no lugar do "TECTOY" do aparelho: dd_rotulo tem
 * ROTULO_LINHAS linhas de ROTULO_BYTES bytes. */
static void desenhar_rotulo(void)
{
    uint8_t col, y;
    uint8_t linha0 = ROTULO_Y & 7;

    for (col = 0; col < ROTULO_BYTES; ++col) {
        vdp_quantos = 1;
        vdp_endereco_escrita(VDP_PADRAO(ROTULO_COLUNA + col, ROTULO_Y / 8) + linha0);
        for (y = 0; y < ROTULO_LINHAS; ++y)
            vdp_escrever(dd_rotulo + y * ROTULO_BYTES + col);
        vdp_quantos = 8;
        vdp_endereco_escrita(VDP_COR(ROTULO_COLUNA + col, PAINEL_LIN1));
        vdp_preencher(COR_ROTULO);
    }
}

void tela_painel(void)
{
    uint8_t lin;

    vdp_quantos = (PAINEL_COL1 - PAINEL_COL0 + 1) * 8;
    for (lin = PAINEL_LIN0; lin <= PAINEL_LIN1; ++lin) {
        vdp_endereco_escrita(VDP_COR(PAINEL_COL0, lin));
        vdp_preencher(COR_PAINEL);
    }
    desenhar_barras();
    desenhar_rotulo();
}
