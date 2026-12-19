#ifndef COMUM_H
#define COMUM_H

#include <stdint.h>

/*
 * Peças comuns às atividades, como Prompt e os auxiliares de PB no
 * simulador JS.
 */

/*
 * Pede um número de até 'digitos' algarismos (1..3) que termina no
 * dígito 'pos' do display: '-' piscando até o primeiro algarismo, que
 * entra pela direita e empurra os outros. ENTER confirma (vazio dá o
 * bipe agudo); as outras teclas também dão o bipe agudo. Posições não
 * digitadas valem 0.
 */
uint16_t pedir_numero(uint8_t pos, uint8_t digitos);

/* Número sorteado de 0 a n-1. */
uint8_t sortear(uint8_t n);

/*
 * Pontos perdidos numa pergunta, pelo número de tentativas erradas
 * (0..3; 3 = errou todas). Como na ROM: no Livro, 1 por tentativa; nas
 * outras atividades, 4 por tentativa e 10 se errou todas.
 */
uint8_t penalidade(uint8_t tentativas, uint8_t livro);

/*
 * Fim de jogo, como na ROM: a música da faixa de pontos com o display
 * apagado, depois os pontos nos dígitos 5-7, e volta à escolha de
 * atividade com o placar no display (não retorna). Um jogo sem nenhuma
 * tentativa errada ('perfeito') mostra 100, qualquer que seja a conta.
 * 'revelar' (0..99) aparece nos dígitos 3-4 durante a música e com os
 * pontos (o número que o Adivinhe não achou); NADA_A_REVELAR, nada.
 */
#define NADA_A_REVELAR 0xFF
void placar_final(uint8_t pontos, uint8_t perfeito, uint8_t revelar);

/* Nota de cada tecla numérica (0 = pausa), para som_nota()/tocar_nota(). */
extern const char nota_do_digito[10];

#endif
