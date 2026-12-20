/*
 * Preparação do Screen 2 e descompressão para a VRAM. Ver vdp.h.
 */

#include "vdp.h"

extern void vdp_registro(uint16_t r_v) __z88dk_fastcall;   /* vdp_asm.asm */

#define REG(r, v)  vdp_registro(((uint16_t)(r) << 8) | (v))

/* Registro 1: 16 KB de VRAM, interrupção ligada, sprites 8x8; o bit 6
 * liga a tela. */
#define R1_APAGADA  0xA0
#define R1_LIGADA   0xE0

void vdp_iniciar(void)
{
    uint16_t i;

    REG(1, R1_APAGADA);
    REG(0, 0x02);                       /* Graphics II */
    REG(2, VDP_NOMES >> 10);
    REG(3, 0xFF);                       /* cores em 0x2000 */
    REG(4, 0x03);                       /* padrões em 0x0000 */
    REG(5, VDP_SPRITES >> 7);
    REG(6, 0x07);                       /* formas dos sprites em 0x3800 */
    REG(7, CORES(COR_BRANCO, COR_CINZA));   /* borda: o corpo do aparelho */

    vdp_endereco_escrita(VDP_PADROES);
    vdp_quantos = 0x1800;
    vdp_preencher(0);

    vdp_endereco_escrita(VDP_CORES);
    vdp_preencher(CORES(COR_PRETO, COR_CINZA));

    vdp_endereco_escrita(VDP_NOMES);
    for (i = 0; i < 768; ++i) {
        vdp_quantos = 1;
        vdp_preencher((uint8_t)i);
    }

    vdp_endereco_escrita(VDP_SPRITES);
    vdp_quantos = 1;
    vdp_preencher(0xD0);                /* fim da lista de sprites */
}

void vdp_mostrar(void)
{
    REG(1, R1_LIGADA);
}

/* PackBits: c < 128 -> c+1 bytes literais; c >= 128 -> o próximo byte
 * repetido c-126 vezes. */
void vdp_descomprimir(const uint8_t *orig, uint16_t endereco, uint16_t n)
{
    uint8_t c;

    vdp_endereco_escrita(endereco);
    while (n) {
        c = *orig++;
        if (c < 128) {
            ++c;
            vdp_quantos = c;
            vdp_escrever(orig);
            orig += c;
        } else {
            c -= 126;
            vdp_quantos = c;
            vdp_preencher(*orig++);
        }
        n -= c;
    }
}
