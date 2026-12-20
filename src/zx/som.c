/*
 * Beeper do Spectrum imitando o piezo do Pense Bem, com os parâmetros
 * p e n de cada nota da ROM original (SOM_NOTAS, em som.h).
 *
 * No Spectrum (3,5 MHz) uma meia onda dura (7/6)*(20p+28) T-states.
 * O laço em som_asm.asm gasta 64 + 26*k T-states por meia onda,
 * então k = ((7/6)*(20p+28) - 64) / 26. No TK90X (3,58 MHz) as
 * notas saem ~2% mais agudas.
 */

#include <stdint.h>
#include "som.h"

/* Parâmetros para o laço em assembly (som_asm.asm). */
uint16_t som_atraso;
uint16_t som_meias_ondas;
uint8_t som_xor;

extern void som_tocar(void);

#define ATRASO(p)  ((uint16_t)(((7UL * (20UL * (p) + 28UL)) / 6UL - 64UL) / 26UL))

typedef struct {
    char nome;
    uint16_t atraso;
    uint8_t ondas;
} Nota;

#define NOTA(nome, p, n)  { nome, ATRASO(p), n },

static const Nota notas[] = {
    SOM_NOTAS(NOTA)
    { 0, 0, 0 }
};

void som_nota(char nota)
{
    const Nota *n;

    for (n = notas; n->nome; ++n) {
        if (n->nome == nota) {
            som_atraso = n->atraso;
            som_meias_ondas = (uint16_t)n->ondas * 2;
            som_xor = (nota == 'p') ? 0x00 : 0x10;
            som_tocar();
            return;
        }
    }
}
