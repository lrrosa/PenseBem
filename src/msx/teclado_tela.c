/*
 * Teclado desenhado na tela do MSX: descomprime para a VRAM o desenho
 * gerado por tools/gerar_teclado.py, inverte as cores da tecla apertada
 * e escreve o nome da tecla amarela na linha de status.
 */

#include "teclado.h"
#include "teclado_tela.h"
#include "vdp.h"

/* Dados gerados (teclado_tela_dados.c). */
extern const uint8_t tt_padroes[];
extern const uint8_t tt_cores[];
extern const uint8_t tt_realce[33][4];
extern const uint8_t tt_nome_largura[10];
extern const uint16_t tt_nome_inicio[10];
extern const uint8_t tt_nomes[];

#define LINHA_STATUS  21

static uint8_t realcada = TECLA_NENHUMA;

void teclado_tela_desenhar(void)
{
    vdp_descomprimir(tt_padroes, VDP_PADRAO(0, 8), 4096);
    vdp_descomprimir(tt_cores, VDP_COR(0, 8), 4096);
    realcada = TECLA_NENHUMA;
}

/* Troca tinta e papel nas células da tecla (8 bytes de cor por célula). */
static void inverter(uint8_t tecla)
{
    static uint8_t cores[8];
    const uint8_t *r = tt_realce[tecla];
    uint8_t lin, col, i, c;
    uint16_t endereco;

    vdp_quantos = 8;
    for (lin = 0; lin < r[3]; ++lin) {
        for (col = 0; col < r[2]; ++col) {
            endereco = VDP_COR(r[1] + col, r[0] + lin);
            vdp_endereco_leitura(endereco);
            vdp_ler(cores);
            for (i = 0; i < 8; ++i) {
                c = cores[i];
                cores[i] = (c << 4) | (c >> 4);
            }
            vdp_endereco_escrita(endereco);
            vdp_escrever(cores);
        }
    }
}

/* Escreve (ou apaga, com tecla fora das amarelas) a linha de status. */
static void status(uint8_t tecla)
{
    static uint8_t coluna_bytes[8];
    uint8_t y, i, largura, coluna, col;
    const uint8_t *nome = 0;

    largura = 0;
    if (tecla >= TECLA_ADICAO && tecla <= TECLA_ADIVINHE_O_NUMERO) {
        i = tecla - TECLA_ADICAO;
        largura = tt_nome_largura[i];
        nome = tt_nomes + tt_nome_inicio[i];
    }
    coluna = (32 - largura) / 2;

    /* O nome vem em 8 linhas de 'largura' bytes; a VRAM quer os 8 bytes
     * de cada coluna em seguida. */
    vdp_endereco_escrita(VDP_PADRAO(0, LINHA_STATUS));
    vdp_quantos = 8;
    for (col = 0; col < 32; ++col) {
        if (largura && col >= coluna && col < coluna + largura) {
            for (y = 0; y < 8; ++y)
                coluna_bytes[y] = nome[y * largura + (col - coluna)];
            vdp_escrever(coluna_bytes);
        } else {
            vdp_preencher(0);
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
