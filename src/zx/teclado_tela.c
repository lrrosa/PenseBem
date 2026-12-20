/*
 * Teclado desenhado na tela: descomprime o desenho gerado por
 * tools/gerar_teclado.py, inverte as cores da tecla apertada e escreve o
 * nome da tecla amarela na linha de status.
 */

#include <arch/zx.h>
#include <string.h>
#include "teclado.h"
#include "teclado_tela.h"

/* Dados gerados (teclado_tela_dados.c). */
extern const uint8_t tt_tela[];
extern const uint8_t tt_atributos[];
extern const uint8_t tt_realce[33][4];
extern const uint8_t tt_nome_largura[10];
extern const uint16_t tt_nome_inicio[10];
extern const uint8_t tt_nomes[];

#define TELA_LINHAS_8_23   ((uint8_t *)0x4800)   /* 2/3 de baixo da tela */
#define ATRIB_LINHAS_8_23  ((uint8_t *)0x5900)
#define LINHA_STATUS       21

static uint8_t realcada = TECLA_NENHUMA;

/* PackBits: c < 128 -> c+1 bytes literais; c >= 128 -> o próximo byte
 * repetido c-126 vezes. */
static void descomprimir(const uint8_t *orig, uint8_t *dest, uint16_t n)
{
    uint8_t c;

    while (n) {
        c = *orig++;
        if (c < 128) {
            ++c;
            memcpy(dest, orig, c);
            orig += c;
        } else {
            c -= 126;
            memset(dest, *orig++, c);
        }
        dest += c;
        n -= c;
    }
}

void teclado_tela_desenhar(void)
{
    descomprimir(tt_tela, TELA_LINHAS_8_23, 4096);
    descomprimir(tt_atributos, ATRIB_LINHAS_8_23, 512);
    realcada = TECLA_NENHUMA;
}

/* Troca tinta e papel nas células da tecla. */
static void inverter(uint8_t tecla)
{
    const uint8_t *r = tt_realce[tecla];
    uint8_t lin, col, a;
    uint8_t *p;

    for (lin = 0; lin < r[3]; ++lin) {
        p = zx_cxy2aaddr(r[1], r[0] + lin);
        for (col = 0; col < r[2]; ++col, ++p) {
            a = *p;
            *p = (a & 0xC0) | ((a & 0x07) << 3) | ((a >> 3) & 0x07);
        }
    }
}

/* Escreve (ou apaga, com tecla fora das amarelas) a linha de status. */
static void status(uint8_t tecla)
{
    uint8_t y, i, largura, coluna;
    const uint8_t *nome = 0;
    uint8_t *tela;

    largura = 0;
    if (tecla >= TECLA_ADICAO && tecla <= TECLA_ADIVINHE_O_NUMERO) {
        i = tecla - TECLA_ADICAO;
        largura = tt_nome_largura[i];
        nome = tt_nomes + tt_nome_inicio[i];
    }
    coluna = (32 - largura) / 2;
    for (y = 0; y < 8; ++y) {
        tela = zx_pxy2saddr(0, LINHA_STATUS * 8 + y);
        memset(tela, 0, 32);
        if (largura) {
            memcpy(tela + coluna, nome, largura);
            nome += largura;
        }
    }
}

void teclado_tela_mostrar(uint8_t tecla)
{
    if (tecla == realcada)
        return;
    if (realcada != TECLA_NENHUMA)
        inverter(realcada);
    if (tecla != TECLA_NENHUMA)
        inverter(tecla);
    if (realcada >= TECLA_ADICAO || tecla >= TECLA_ADICAO)
        status(tecla);
    realcada = tecla;
}
