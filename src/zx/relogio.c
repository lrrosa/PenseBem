#include <im2.h>
#include <intrinsic.h>
#include <string.h>
#include <z80.h>
#include "relogio.h"

/* Endereços da IM2 (ver zpragma.inc). */
#define IM2_TABELA   0x8000
#define IM2_SALTO    0x8181

/*
 * Um quadro dura 69.888 T-states no Spectrum 48K (50 Hz) e cerca de
 * 59.700 no TK90X a 60 Hz. O laço de medida gasta 25 T-states, o que
 * dá ~2.780 e ~2.390 voltas; o limiar fica no meio.
 */
#define LIMIAR_60HZ  2580

volatile uint8_t relogio_quadros;
volatile uint8_t relogio_ticks;
volatile uint8_t relogio_decimo;

uint8_t relogio_hz = 50;
uint16_t relogio_medida;

static uint8_t quadros_por_tick = 5;
static volatile uint8_t sub;

extern uint16_t relogio_medir(void);   /* relogio_asm.asm */

IM2_DEFINE_ISR(rotina_interrupcao)
{
    ++relogio_quadros;
    if (++sub >= quadros_por_tick) {
        sub = 0;
        ++relogio_ticks;
        if (++relogio_decimo >= 10)
            relogio_decimo = 0;
    }
}

void relogio_iniciar(void)
{
    intrinsic_di();
    im2_init((void *)IM2_TABELA);
    memset((void *)IM2_TABELA, IM2_SALTO >> 8, 257);
    z80_bpoke(IM2_SALTO, 0xC3);                       /* JP */
    z80_wpoke(IM2_SALTO + 1, (uint16_t)rotina_interrupcao);
    intrinsic_ei();

    relogio_medir();                    /* a primeira medida é descartada */
    relogio_medida = relogio_medir();
    if (relogio_medida < LIMIAR_60HZ) {
        relogio_hz = 60;
        quadros_por_tick = 6;
    }
}

void relogio_zerar(void)
{
    sub = 0;
    relogio_decimo = 0;
}
