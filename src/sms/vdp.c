/*
 * Preparação do modo 4 e as paletas. Ver vdp.h.
 */

#include "vdp.h"

extern void vdp_registro(uint16_t r_v) __z88dk_fastcall;   /* vdp_asm.asm */

#define REG(r, v)  vdp_registro(((uint16_t)(r) << 8) | (v))

/* Registro 1: interrupção de quadro ligada, sprites 8x8; o bit 6 liga a
 * tela. */
#define R1_APAGADA  0xA0
#define R1_LIGADA   0xE0

#define PALETAS     0xC000              /* endereço da CRAM, já com o comando */

/* Cores do Master System: --BBGGRR. */
#define PRETO      0x00
#define VERMELHO   0x03
#define VERDE      0x08
#define AMARELO    0x0F
#define AZUL_ESC   0x20
#define CINZA      0x2A
#define AZUL       0x30
#define CIANO      0x3C
#define BRANCO     0x3F

/* A segunda paleta troca o papel e a tinta de cada par das teclas (é a
 * tecla apertada) e também é a dos sprites e da borda. */
static const uint8_t paletas[32] = {
    PRETO, VERMELHO, CINZA,
    VERMELHO, BRANCO,   AMARELO, BRANCO,   AZUL, BRANCO,
    VERDE, BRANCO,      AMARELO, PRETO,
    BRANCO, AZUL_ESC, PRETO,

    PRETO, VERMELHO, CINZA,
    BRANCO, VERMELHO,   BRANCO, AMARELO,   BRANCO, AZUL,
    BRANCO, VERDE,      PRETO, AMARELO,
    BRANCO, VERMELHO, CIANO             /* 15: cursor */
};

void vdp_iniciar(void)
{
    uint8_t i;

    REG(1, R1_APAGADA);
    REG(0, 0x06);                       /* modo 4 */
    REG(2, 0xFF);                       /* nomes em 0x3800 */
    REG(3, 0xFF);
    REG(4, 0xFF);
    REG(5, 0xFF);                       /* sprites em 0x3F00 */
    REG(6, 0xFF);                       /* formas dos sprites: 256 em diante */
    REG(7, 0xF0 | COR_CORPO);           /* borda: o corpo do aparelho */
    REG(8, 0);                          /* sem rolagem */
    REG(9, 0);
    REG(10, 0xFF);                      /* sem interrupção de linha */

    vdp_registro(PALETAS);
    for (i = 0; i < 32; ++i)
        vdp_byte(paletas[i]);

    vdp_endereco_escrita(VDP_SPRITES);
    vdp_byte(0xD0);                     /* fim da lista de sprites */
}

void vdp_mostrar(void)
{
    REG(1, R1_LIGADA);
}
