#ifndef DISPLAY_TELA_H
#define DISPLAY_TELA_H

#include <stdint.h>

/*
 * Parte do display que depende da máquina (display_tela.c em src/zx,
 * src/msx e src/sms). O display.c monta cada dígito numa célula de 24x32 pixels
 * (celula[], 3 bytes por linha de pixels) e pede à máquina para
 * copiá-la para a tela.
 */

#define CEL_ALT    32
#define CEL_BYTES   3

extern uint8_t celula[CEL_ALT * CEL_BYTES];

/* Desenha o painel preto do display, as barrinhas coloridas e o rótulo. */
void tela_painel(void);

/* Copia celula[] para o lugar do dígito 'pos' (1..7). */
void tela_celula(uint8_t pos);

#endif
