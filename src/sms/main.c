/*
 * Pense Bem para Master System (cartucho de 32 KB). Só usa o modo 4 do
 * VDP, que o Mark III e o Mega Drive (com adaptador) também têm.
 *
 * Começa desligado, com o cursor em LIGA: o botão 1 liga e toca as
 * boas-vindas; segurar por 2 s entra no diagnóstico.
 */

#include "display.h"
#include "nucleo.h"
#include "relogio.h"
#include "controle.h"
#include "teclado_tela.h"
#include "vdp.h"

extern void som_silenciar(void);        /* som_asm.asm */

void main(void)
{
    som_silenciar();            /* o PSG pode ligar fazendo barulho */
    vdp_iniciar();              /* tela apagada enquanto desenha */
    controle_iniciar();
    relogio_iniciar();
    display_iniciar();
    teclado_tela_desenhar();
    vdp_mostrar();

    nucleo_executar(&ativ_desligado);
}
