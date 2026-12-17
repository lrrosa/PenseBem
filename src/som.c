/*
 * Beeper do Spectrum imitando o piezo do Pense Bem.
 *
 * No firmware original (Z8), cada nota é definida por dois bytes
 * (tabela em 0x764 do disassembly):
 *   p = atraso por meia onda  -> período = 20*p + 28 ciclos do Z8
 *   n = número de ondas completas
 * Com o Z8 a 1,5 MHz de clock interno (como no simulador JS), a
 * frequência é 1.500.000 / (20p + 28) Hz.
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

static const Nota notas[] = {
    { 'c', ATRASO(0xEF), 0x4F },
    { 'd', ATRASO(0xD3), 0x4F },
    { 'e', ATRASO(0xBC), 0x55 },
    { 'f', ATRASO(0xB0), 0x5F },
    { 'g', ATRASO(0x9D), 0x6A },
    { 'a', ATRASO(0x8B), 0x75 },
    { 'b', ATRASO(0x7A), 0x80 },
    { 'C', ATRASO(0x74), 0x8A },
    { 'D', ATRASO(0x66), 0x90 },
    { 'h', ATRASO(0x5A), 0x30 },
    { 'x', ATRASO(0x85), 0x8F },
    { 'p', ATRASO(0x8B), 0x70 },    /* pausa: mesmo laço, sem som */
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

void som_musica(const char *notas_str)
{
    while (*notas_str)
        som_nota(*notas_str++);
}
