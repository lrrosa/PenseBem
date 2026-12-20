/*
 * Pense Bem para MSX (cartucho de 32 KB, MSX1 ou superior).
 *
 * Começa desligado. SPACE (LIGA) liga e toca as boas-vindas; segurar
 * SPACE por 2 s entra no diagnóstico; STOP (DESL) desliga.
 */

#include <stdint.h>

#include "display.h"
#include "nucleo.h"
#include "relogio.h"
#include "teclado_tela.h"
#include "vdp.h"

#define CLIKSW  (*(volatile uint8_t *)0xF3DB)  /* clique de tecla da BIOS */

void main(void)
{
    CLIKSW = 0;
    vdp_iniciar();              /* tela apagada enquanto desenha */
    relogio_iniciar();
    display_iniciar();
    teclado_tela_desenhar();
    vdp_mostrar();

    nucleo_executar(&ativ_desligado);
}
