/*
 * Som do Pense Bem no PSG do MSX (AY-3-8910, canal A), com os parâmetros
 * p e n de cada nota da ROM original (SOM_NOTAS, em som.h).
 *
 * O piezo do aparelho toca uma onda quadrada de 1.500.000 / (20p + 28) Hz
 * durante n ondas. O PSG faz a mesma onda quadrada: com o clock de
 * 1.789.772,5 Hz, o período do tom é 1.789.772,5 / (16 f), isto é,
 * (20p + 28) * 0,0745739. A afinação sai exata (o Spectrum tem o erro do
 * laço do beeper).
 *
 * A duração é um laço de espera (som_asm.asm) com a mesma volta de 28
 * T-states da medida do quadro (relogio.c): voltas = duração * quadros
 * por segundo * voltas por quadro. Assim ela já desconta o tempo da
 * interrupção, que continua ligada para o relógio andar.
 */

#include <stdint.h>
#include "relogio.h"
#include "som.h"

#define VOLUME  13                      /* 0..15 */

/* Parâmetros para som_asm.asm. */
uint16_t som_periodo;
uint8_t som_volume;
uint16_t som_voltas;

extern void som_tocar(void);

#define PERIODO(p)       ((uint16_t)(((20UL * (p) + 28UL) * 745739UL + 5000000UL) / 10000000UL))
#define MILISSEGUNDOS(p, n)  ((uint16_t)(((uint32_t)(n) * (20UL * (p) + 28UL) + 750UL) / 1500UL))

typedef struct {
    char nome;
    uint16_t periodo;
    uint16_t ms;
} Nota;

#define NOTA(nome, p, n)  { nome, PERIODO(p), MILISSEGUNDOS(p, n) },

static const Nota notas[] = {
    SOM_NOTAS(NOTA)
    { 0, 0, 0 }
};

#define NUM_NOTAS  (sizeof(notas) / sizeof(notas[0]) - 1)

/* Voltas do laço de espera de cada nota, calculadas na primeira nota
 * (o relógio já mediu o quadro): a conta de 32 bits fica fora do
 * intervalo entre as notas. */
static uint16_t voltas[NUM_NOTAS];
static uint8_t calculado;

static void calcular(void)
{
    uint8_t i;
    uint32_t v;

    for (i = 0; i < NUM_NOTAS; ++i) {
        v = (uint32_t)notas[i].ms * relogio_medida * relogio_hz / 1000;
        voltas[i] = v > 0xFFFF ? 0xFFFF : (uint16_t)v;
    }
    calculado = 1;
}

void som_nota(char nota)
{
    uint8_t i;

    if (!calculado)
        calcular();
    for (i = 0; i < NUM_NOTAS; ++i) {
        if (notas[i].nome == nota) {
            som_periodo = notas[i].periodo;
            som_volume = (nota == 'p') ? 0 : VOLUME;
            som_voltas = voltas[i];
            som_tocar();
            return;
        }
    }
}
