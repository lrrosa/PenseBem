/*
 * Pense Bem para ZX Spectrum 48K / TK90X.
 *
 * Começa desligado. SPACE (LIGA) liga e toca as boas-vindas; segurar
 * SPACE por 2 s entra no diagnóstico; BREAK (DESL) desliga.
 */

#include <arch/zx.h>

#include "display.h"
#include "nucleo.h"
#include "relogio.h"
#include "teclado_tela.h"

void main(void)
{
    /* A borda e o fundo branco sem BRIGHT fazem o corpo do aparelho. */
    zx_border(INK_WHITE);
    zx_cls(PAPER_WHITE | INK_BLACK);
    relogio_iniciar();
    display_iniciar();
    teclado_tela_desenhar();

    nucleo_executar(&ativ_desligado);
}
