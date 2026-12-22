#ifndef VDP_H
#define VDP_H

#include <stdint.h>

/*
 * VDP do Master System no modo 4 (o nativo):
 *   0x0000  ladrilhos de 8x8 com 16 cores (32 bytes: 4 planos por linha)
 *   0x3800  nomes: 2 bytes por célula da tela, número do ladrilho mais
 *           NOME_PALETA2 para usar a segunda paleta
 *   0x3F00  sprites (só o cursor)
 *
 * A tela inteira em ladrilhos próprios não caberia (24 KB para 14), mas
 * as células do teclado se repetem muito: 226 ladrilhos bastam. Já o
 * display tem os seus, reescritos a cada mudança.
 *
 * Todos os desenhos têm duas cores por ladrilho, guardados como uma
 * máscara de 8 bytes (1 = tinta); vdp_ladrilho() monta os 4 planos.
 *
 * As rotinas de dados esperam pelo menos 29 T-states entre acessos, o
 * que o VDP pede com a tela ligada. O endereço é escrito com as
 * interrupções desligadas: a interrupção lê o status do VDP, o que
 * desencontraria os dois bytes.
 */

#define VDP_LADRILHO(n)     ((uint16_t)(n) * 32)
#define VDP_NOMES           0x3800
#define VDP_NOME(col, lin)  (VDP_NOMES + (uint16_t)(lin) * 64 + (col) * 2)
#define VDP_SPRITES         0x3F00

#define NOME_PALETA2        0x0800

/* Ladrilhos. Os do teclado (tools/gerar_teclado.py) são no máximo 255, e
 * os dois primeiros são lisos. Os sprites usam a metade de cima. */
#define LAD_CORPO       0
#define LAD_PRETO       1
#define LAD_DISPLAY   256               /* 7 dígitos x 3 colunas x 5 */
#define LAD_ROTULO    361               /* 8 */
#define LAD_BARRAS    369               /* 4 barras x 2 */
#define LAD_STATUS    377               /* 9: o nome mais largo */
#define LAD_CURSOR    386               /* 4 cantos */
#define LAD_LETRAS    390               /* fonte da tela Sobre */
#define LAD_LIMITE    448               /* aqui começam os nomes */

/* Índices de cor (paletas em vdp.c). Os de 3 a 12 são os pares papel/tinta
 * das teclas, escolhidos em tools/gerar_teclado.py. */
#define COR_PRETO       0
#define COR_LED         1
#define COR_CORPO       2
#define COR_VERMELHO    3
#define COR_AMARELO     5
#define COR_AZUL        7
#define COR_VERDE       9
#define COR_CARTAO     13               /* branco nas duas paletas */
#define COR_TEXTO      14               /* azul; vermelho na segunda */
#define CORES(tinta, papel)  ((uint8_t)(((tinta) << 4) | (papel)))

/* Modo 4 com a tela apagada, paletas e fundo na cor do corpo. O CRT já
 * zerou a VRAM: todos os nomes apontam para LAD_CORPO. */
void vdp_iniciar(void);

/* Liga a tela (depois de desenhar tudo). */
void vdp_mostrar(void);

/* Próximas escritas a partir deste endereço. */
void vdp_endereco_escrita(uint16_t endereco) __z88dk_fastcall;

/* Escreve um byte, ou um nome (2 bytes), e avança. */
void vdp_byte(uint8_t valor) __z88dk_fastcall;
void vdp_nome(uint16_t nome) __z88dk_fastcall;

/* Escreve um ladrilho a partir da máscara de 8 bytes, nas cores de
 * vdp_cores (CORES). */
extern uint8_t vdp_cores;
void vdp_ladrilho(const uint8_t *mascara) __z88dk_fastcall;

#endif
