#ifndef RELOGIO_H
#define RELOGIO_H

#include <stdint.h>

/*
 * Relógio do jogo, movido pela interrupção do vídeo (IM2 própria).
 *
 * O Pense Bem (e o simulador JS) contam o tempo em passos de 100 ms.
 * Aqui um passo vale 5 quadros a 50 Hz (Spectrum, TK90X em PAL) ou
 * 6 quadros a 60 Hz (TK90X em PAL-M); relogio_iniciar() descobre qual
 * é o caso medindo a duração de um quadro.
 */

extern volatile uint8_t relogio_quadros;   /* +1 a cada interrupção */
extern volatile uint8_t relogio_ticks;     /* +1 a cada 100 ms, nunca zera */
extern volatile uint8_t relogio_decimo;    /* 0..9, ciclo de 1 s do piscar */

extern uint8_t relogio_hz;                 /* 50 ou 60 */
extern uint16_t relogio_medida;            /* laços de 25 T-states por quadro */

/* Instala a IM2, liga as interrupções e detecta 50/60 Hz. */
void relogio_iniciar(void);

/* Recomeça o ciclo de 1 s do piscar (ao trocar de atividade e ao começar
 * a piscar). */
void relogio_zerar(void);

#endif
