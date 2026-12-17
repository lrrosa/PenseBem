#ifndef DISPLAY_H
#define DISPLAY_H

#include <stdint.h>

/*
 * Display de LEDs vermelhos do Pense Bem: 7 dígitos de 7 segmentos,
 * numerados de 1 (esquerda) a 7 (direita), como no simulador JS.
 *
 * Bits dos segmentos (padrão):
 *
 *      --a--
 *     f     b
 *      --g--
 *     e     c
 *      --d--
 */
#define SEG_A 0x01
#define SEG_B 0x02
#define SEG_C 0x04
#define SEG_D 0x08
#define SEG_E 0x10
#define SEG_F 0x20
#define SEG_G 0x40

#define DISPLAY_DIGITOS 7

/* Desenha o painel e prepara as máscaras dos segmentos. */
void display_iniciar(void);

/* Apaga todos os dígitos. */
void display_limpar(void);

/* Acende exatamente os segmentos 'segs' no dígito 'pos' (1..7). */
void display_segmentos(uint8_t pos, uint8_t segs);

/* Mostra um caractere ('0'-'9', ' ', '-', '_', 'E', 'L') no dígito 'pos'. */
void display_caractere(uint8_t pos, char c);

/* Mostra 'n' (0..999) terminando no dígito 'pos', sem zeros à esquerda. */
void display_numero(uint16_t n, uint8_t pos);

#endif
