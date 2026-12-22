/*
 * Display de LEDs na tela do Master System: painel, barrinhas, rótulo e
 * a cópia de cada célula montada por display.c (display_tela_asm.asm).
 * Mesmo desenho e mesmas posições do Spectrum.
 *
 * Cada célula do display (24x32 pixels) tem 3 colunas de 5 ladrilhos
 * próprios, numerados de cima para baixo: assim as linhas de uma coluna
 * ficam seguidas na VRAM. São 5 e não 4 porque o topo da célula fica no
 * meio de um ladrilho.
 */

#include "display_dados.h"
#include "display_tela.h"
#include "vdp.h"

/* Posição do display na tela. */
#define TOPO_PX        12      /* linha de pixel do topo das células */
#define COLUNA_DIG1     6      /* coluna (em células) do dígito 1 */
#define DIGITOS         7
#define LAD_ALTURA      5      /* ladrilhos por coluna */

/* Painel preto em volta dos dígitos (em células de 8x8); a última linha
 * tem o rótulo "Pense Bem" e as quatro barrinhas coloridas do aparelho. */
#define PAINEL_LIN0     1
#define PAINEL_LIN1     6
#define PAINEL_COL0     3
#define PAINEL_COL1    28

uint16_t da_vram;               /* 1a linha da célula na VRAM (para o asm) */

extern void copiar_celula(void);

void tela_celula(uint8_t pos)
{
    da_vram = VDP_LADRILHO(LAD_DISPLAY + (pos - 1) * (CEL_BYTES * LAD_ALTURA)) +
              (TOPO_PX & 7) * 4;
    copiar_celula();
}

/* Barrinhas vermelha, amarela, azul e verde: 12x2 pixels cada, começando
 * no meio da coluna dada (nunca duas na mesma célula). */
static const uint8_t barra_coluna[4] = { 16, 19, 22, 25 };
static const uint8_t barra_cor[4] = { COR_VERMELHO, COR_AMARELO, COR_AZUL, COR_VERDE };
static const uint8_t barra_mascara[2][8] = {
    { 0, 0, 0x0F, 0x0F, 0, 0, 0, 0 },
    { 0, 0, 0xFF, 0xFF, 0, 0, 0, 0 }
};

static void desenhar_barras(void)
{
    uint8_t i;

    vdp_endereco_escrita(VDP_LADRILHO(LAD_BARRAS));
    for (i = 0; i < 4; ++i) {
        vdp_cores = CORES(barra_cor[i], COR_PRETO);
        vdp_ladrilho(barra_mascara[0]);
        vdp_ladrilho(barra_mascara[1]);
    }
    for (i = 0; i < 4; ++i) {
        vdp_endereco_escrita(VDP_NOME(barra_coluna[i], PAINEL_LIN1));
        vdp_nome(LAD_BARRAS + 2 * i);
        vdp_nome(LAD_BARRAS + 2 * i + 1);
    }
}

/* "Pense Bem" no lugar do "TECTOY" do aparelho: dd_rotulo tem
 * ROTULO_LINHAS linhas de ROTULO_BYTES bytes. */
static void desenhar_rotulo(void)
{
    static uint8_t mascara[8];
    uint8_t col, y;

    vdp_cores = CORES(COR_CORPO, COR_PRETO);
    vdp_endereco_escrita(VDP_LADRILHO(LAD_ROTULO));
    for (col = 0; col < ROTULO_BYTES; ++col) {
        for (y = 0; y < ROTULO_LINHAS; ++y)
            mascara[(ROTULO_Y & 7) + y] = dd_rotulo[y * ROTULO_BYTES + col];
        vdp_ladrilho(mascara);
    }
    vdp_endereco_escrita(VDP_NOME(ROTULO_COLUNA, ROTULO_Y / 8));
    for (col = 0; col < ROTULO_BYTES; ++col)
        vdp_nome(LAD_ROTULO + col);
}

void tela_painel(void)
{
    uint8_t lin, col;

    for (lin = PAINEL_LIN0; lin <= PAINEL_LIN1; ++lin) {
        vdp_endereco_escrita(VDP_NOME(PAINEL_COL0, lin));
        for (col = PAINEL_COL0; col <= PAINEL_COL1; ++col)
            vdp_nome(LAD_PRETO);
    }
    for (lin = 0; lin < LAD_ALTURA; ++lin) {
        vdp_endereco_escrita(VDP_NOME(COLUNA_DIG1, TOPO_PX / 8 + lin));
        for (col = 0; col < DIGITOS * CEL_BYTES; ++col)
            vdp_nome(LAD_DISPLAY + (uint16_t)col * LAD_ALTURA + lin);
    }
    desenhar_barras();
    desenhar_rotulo();
}
