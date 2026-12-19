#ifndef TECLADO_H
#define TECLADO_H

#include <stdint.h>

/*
 * Teclas do Pense Bem. Os códigos são os mesmos que o modo de
 * diagnóstico do aparelho mostra no display (ver simulador JS).
 */
enum {
    TECLA_NENHUMA = 0,

    TECLA_A = 1, TECLA_B, TECLA_C, TECLA_D,

    TECLA_ENTER = 5, TECLA_LIVRO, TECLA_DESL, TECLA_LIGA,

    TECLA_MAIS = 9, TECLA_MENOS, TECLA_VEZES, TECLA_DIVIDIDO,

    TECLA_0 = 13,                       /* também é PAUSA */
    TECLA_1, TECLA_2, TECLA_3, TECLA_4,
    TECLA_5, TECLA_6, TECLA_7, TECLA_8, TECLA_9,

    TECLA_ADICAO = 23,
    TECLA_SUBTRACAO,
    TECLA_MULTIPLICACAO,
    TECLA_DIVISAO,
    TECLA_ARITMETICA,
    TECLA_OPERACAO,
    TECLA_SIGA_ME,
    TECLA_MEMORIA_TONS,
    TECLA_NUMERO_DO_MEIO,
    TECLA_ADIVINHE_O_NUMERO,            /* = 32 */

    TECLA_SOBRE = 33                    /* ? : não é tecla do aparelho */
};

#define TECLA_PAUSA TECLA_0

/* Valor do dígito (0..9) de uma tecla numérica. */
#define TECLA_DIGITO(t) ((uint8_t)((t) - TECLA_0))
#define TECLA_E_DIGITO(t) ((t) >= TECLA_0 && (t) <= TECLA_9)

/*
 * Lê o teclado do Spectrum/TK90X agora e devolve a tecla do
 * Pense Bem correspondente (TECLA_NENHUMA se não houver).
 */
uint8_t teclado_ler(void);

#endif
