/*
 * Pense Bem para ZX Spectrum 48K / TK90X.
 *
 * Por enquanto este é só o esqueleto: monta a tela, liga a
 * interrupção IM2 e funciona como o modo de diagnóstico do aparelho:
 * cada tecla mostra seu código no display e toca um bipe (as teclas
 * 1-9 tocam a nota correspondente).
 */

#include <arch/zx.h>
#include <im2.h>
#include <intrinsic.h>
#include <string.h>
#include <z80.h>
#include <stdint.h>

#include "display.h"
#include "som.h"
#include "teclado.h"

/* Endereços da IM2 (ver zpragma.inc). */
#define IM2_TABELA   0x8000
#define IM2_SALTO    0x8181

/* Contador de quadros, incrementado a 50 Hz (ou 60 Hz no TK90X). */
volatile uint8_t quadros;

IM2_DEFINE_ISR_8080(rotina_interrupcao)
{
    ++quadros;
}

static void iniciar_interrupcoes(void)
{
    intrinsic_di();
    im2_init((void *)IM2_TABELA);
    memset((void *)IM2_TABELA, IM2_SALTO >> 8, 257);
    z80_bpoke(IM2_SALTO, 0xC3);                       /* JP */
    z80_wpoke(IM2_SALTO + 1, (uint16_t)rotina_interrupcao);
    intrinsic_ei();
}

static const char notas_digitos[10] = { 'p', 'c', 'd', 'e', 'f', 'g', 'a', 'b', 'C', 'D' };

void main(void)
{
    uint8_t tecla, anterior = TECLA_NENHUMA;

    zx_border(INK_BLACK);
    zx_cls(PAPER_WHITE | INK_BLACK);
    iniciar_interrupcoes();
    display_iniciar();

    som_musica(MUSICA_BOAS_VINDAS);

    for (;;) {
        intrinsic_halt();
        tecla = teclado_ler();
        if (tecla != anterior && tecla != TECLA_NENHUMA) {
            display_limpar();
            display_numero(tecla, 7);
            if (TECLA_E_DIGITO(tecla))
                som_nota(notas_digitos[TECLA_DIGITO(tecla)]);
            else
                som_nota('c');
        }
        anterior = tecla;
    }
}
