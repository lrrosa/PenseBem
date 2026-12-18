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

/* Pontos perdidos numa pergunta, pelo número de tentativas erradas. */
uint8_t penalidade(uint8_t tentativas, uint8_t perguntas);

/*
 * Fim de jogo: os pontos piscando no display (com 'E' se zerou) e a
 * música da faixa de pontos; depois espera 3 segundos.
 */
void placar_final(uint8_t pontos);

#endif
