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

void main(void)
{
    zx_border(INK_BLACK);
    zx_cls(PAPER_WHITE | INK_BLACK);
    relogio_iniciar();
    display_iniciar();

    nucleo_executar(&ativ_desligado);
}
