#ifndef CONTROLE_H
#define CONTROLE_H

#include <stdint.h>

/*
 * Controle do Master System como teclado do Pense Bem: o direcional leva
 * um cursor de tecla em tecla no teclado desenhado, o botão 1 aperta a
 * tecla sob o cursor e o botão 2 é sempre ENTER. PAUSE, no console, abre
 * a tela Sobre.
 *
 * O controle é lido na interrupção de quadro (controle_asm.asm), então o
 * cursor anda mesmo enquanto uma nota toca. A tecla fica valendo até se
 * soltar o botão, ainda que o cursor já tenha saído dela: dá para ir
 * andando para a próxima, como quem tem dois dedos.
 */

/* Formas do cursor; começa em LIGA. Depois de vdp_iniciar(). */
void controle_iniciar(void);

/* Tecla apertada agora e tecla sob o cursor (códigos de teclado.h). */
extern volatile uint8_t controle_tecla;
extern volatile uint8_t controle_cursor;

/* 1 se o PAUSE foi apertado desde a última chamada. */
uint8_t controle_pause(void);

/* Põe os sprites na tecla sob o cursor, se ele andou. teclado_ler() faz
 * isso a cada quadro; durante as notas é a própria interrupção
 * (cursor_livre, ligado por som_asm.asm enquanto ninguém usa o VDP). */
void cursor_desenhar(void);
void cursor_esconder(void);

#endif
