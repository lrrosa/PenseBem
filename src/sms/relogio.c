/*
 * Relógio do jogo no Master System, contado na interrupção de quadro do
 * VDP (relogio_asm.asm).
 *
 * O Z80 roda a 3,58 MHz e a tela a 60 Hz (Brasil, EUA, Japão) ou 50 Hz
 * (Europa). Como nas outras máquinas, a frequência é descoberta medindo
 * um quadro: o laço de medida gasta 28 T-states, o que dá ~2.130 voltas a
 * 60 Hz e ~2.550 a 50 Hz, menos o tempo da interrupção. A mesma medida
 * acerta a duração das notas (som.c).
 */

#include "relogio.h"

#define LIMIAR_50HZ  2300

volatile uint8_t relogio_quadros;
volatile uint8_t relogio_ticks;
volatile uint8_t relogio_decimo;

uint8_t relogio_hz = 60;
uint16_t relogio_medida;

uint8_t relogio_quadros_por_tick = 6;      /* usado por relogio_asm.asm */
extern volatile uint8_t relogio_sub;

extern void relogio_instalar(void);        /* relogio_asm.asm */
extern uint16_t relogio_medir(void);

void relogio_iniciar(void)
{
    relogio_instalar();

    relogio_medir();                    /* a primeira medida é descartada */
    relogio_medida = relogio_medir();
    if (relogio_medida > LIMIAR_50HZ) {
        relogio_hz = 50;
        relogio_quadros_por_tick = 5;
    }
}

void relogio_zerar(void)
{
    relogio_sub = 0;
    relogio_decimo = 0;
}
