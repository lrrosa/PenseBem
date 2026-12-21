#ifndef DISPLAY_H
#define DISPLAY_H

#include <stdint.h>

/*
 * Display de LEDs vermelhos do Pense Bem: 7 dígitos de 7 segmentos,
 * numerados de 1 (esquerda) a 7 (direita), como no simulador JS.
 *
 * Além dos 7 segmentos de cada dígito, o aparelho tem:
 *   - o "dígito especial", sobreposto ao dígito 3, que mostra o sinal
 *     da operação (+ - x ÷) e outros símbolos (* #), mais um traço
 *     entre os dígitos 2 e 3 (o '~' do simulador);
 *   - o "dígito especial 2": os dois traços do '=' entre os dígitos
 *     4 e 5.
 *
 * Bits dos segmentos de cada célula:
 *
 *      --a--           \ | /       NO  VS  NE
 *     f     b           \|/
 *      --g--   t+       -+-        (g)
 *     e     c  t-       /|\
 *      --d--           / | \       SO  VI  SE
 *
 *   t+ / t- = traços à direita do dígito (célula 2: '~'; célula 4: '=')
 *   NO NE SO SE VS VI e os dois pontos do ÷ só existem no dígito 3.
 */
#define SEG_A          0x0001u
#define SEG_B          0x0002u
#define SEG_C          0x0004u
#define SEG_D          0x0008u
#define SEG_E          0x0010u
#define SEG_F          0x0020u
#define SEG_G          0x0040u
#define SEG_DIGITO     0x007Fu
#define SEG_TRACO_SUP  0x0080u
#define SEG_TRACO_INF  0x0100u
#define SEG_VERT_SUP   0x0200u
#define SEG_VERT_INF   0x0400u
#define SEG_DIAG_NO    0x0800u
#define SEG_DIAG_NE    0x1000u
#define SEG_DIAG_SO    0x2000u
#define SEG_DIAG_SE    0x4000u
#define SEG_PONTOS     0x8000u

#define DISPLAY_DIGITOS 7

/* Bits de display_piscar(): 1 << (pos - 1) para os dígitos e estes dois. */
#define PISCA_ESPECIAL   0x0080
#define PISCA_ESPECIAL2  0x0100
#define PISCA_TUDO       0x01FF

/* Desenha o painel e prepara as máscaras dos segmentos. */
void display_iniciar(void);

/* Apaga os dígitos 'ini'..'fim' e para de piscar. Como no aparelho, uma
 * faixa de 4+ dígitos apaga também o especial, e de 6+, o especial 2. */
void display_limpar_faixa(uint8_t ini, uint8_t fim);
#define display_limpar() display_limpar_faixa(1, DISPLAY_DIGITOS)

/* Mostra um caractere ('0'-'9', ' ', '-', '_', '*', 'E') no
 * dígito 'pos' (1..7), sem mexer nos sinais especiais. */
void display_caractere(uint8_t pos, char c);

/* Mostra 'n' (0..999) terminando no dígito 'pos', sem zeros à esquerda. */
void display_numero(uint16_t n, uint8_t pos);

/* Mostra a string 's' terminando no dígito 'pos' (ex.: entrada do usuário). */
void display_texto(const char *s, uint8_t pos);

/* Dígito especial: ' ' '-' '+' 'x' '%' (÷) '*' '#' '~'. */
void display_especial(char c);

/* Dígito especial 2: ' ' '-' '='. */
void display_especial2(char c);

/* Liga o piscar nos elementos indicados (soma aos que já piscam). */
void display_piscar(uint16_t quais);

/* Para de piscar os elementos indicados (que voltam a ficar acesos). */
void display_parar_piscar(uint16_t quais);

/* Atualiza a fase do piscar; chamar a cada passo do laço principal. */
void display_atualizar(void);

/* Liga/desliga o display. Desligado, nenhum segmento acende, mas os 7
 * segmentos de cada dígito continuam pontilhados, como os LEDs apagados
 * atrás do acrílico. O conteúdo é mantido. */
void display_ligar(uint8_t ligado);

/* Apaga (1) ou reacende (0) o display sem perder o conteúdo, que pode
 * mudar no escuro. É do núcleo: tocar() apaga, a espera seguinte acende. */
void display_escurecer(uint8_t sim);

#endif
