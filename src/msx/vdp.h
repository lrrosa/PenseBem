#ifndef VDP_H
#define VDP_H

#include <stdint.h>

/*
 * VDP do MSX1 (TMS9918) no Screen 2 (Graphics II), com as tabelas onde o
 * BASIC as põe:
 *   0x0000  padrões (3 terços de 256 caracteres de 8 bytes)
 *   0x1800  nomes: 0..255 em cada terço, então cada posição da tela tem
 *           um padrão próprio, como um bitmap
 *   0x2000  cores: um byte por linha de 8 pixels (tinta << 4 | papel)
 * O byte da linha y da célula (col, lin) fica em VDP_PADRAO(col, lin) + y
 * e VDP_COR(col, lin) + y.
 *
 * As rotinas de dados esperam ~30 T-states entre acessos, o mínimo do
 * TMS9918 com a tela ligada. O endereço é escrito com as interrupções
 * desligadas: a interrupção da BIOS lê o status do VDP, o que
 * desencontraria os dois bytes do endereço.
 */

#define VDP_PADROES  0x0000
#define VDP_NOMES    0x1800
#define VDP_CORES    0x2000
#define VDP_SPRITES  0x1B00

#define VDP_PADRAO(col, lin)  (VDP_PADROES + (uint16_t)(lin) * 256 + (col) * 8)
#define VDP_COR(col, lin)     (VDP_CORES + (uint16_t)(lin) * 256 + (col) * 8)

/* Cores do TMS9918 (o 0 é transparente: mostra a borda). */
#define COR_PRETO          1
#define COR_VERDE          2
#define COR_AZUL           4
#define COR_VERMELHO_ESC   6
#define COR_VERMELHO       8
#define COR_AMARELO       11
#define COR_CINZA         14
#define COR_BRANCO        15
#define CORES(tinta, papel)  ((uint8_t)(((tinta) << 4) | (papel)))

/* Screen 2 com a tela apagada, padrões zerados e tudo na cor do corpo
 * do aparelho; sem sprites. */
void vdp_iniciar(void);

/* Liga a tela (depois de desenhar tudo). */
void vdp_mostrar(void);

/* Próximas escritas/leituras de dados a partir deste endereço. */
void vdp_endereco_escrita(uint16_t endereco) __z88dk_fastcall;
void vdp_endereco_leitura(uint16_t endereco) __z88dk_fastcall;

/* Quantidade de bytes para as três rotinas seguintes. */
extern uint16_t vdp_quantos;

void vdp_escrever(const uint8_t *orig) __z88dk_fastcall;
void vdp_ler(uint8_t *dest) __z88dk_fastcall;
void vdp_preencher(uint8_t valor) __z88dk_fastcall;

/* PackBits (como em tools/gerar_teclado.py) direto para a VRAM. */
void vdp_descomprimir(const uint8_t *orig, uint16_t endereco, uint16_t n);

#endif
