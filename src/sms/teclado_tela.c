/*
 * Teclado desenhado na tela do Master System: os ladrilhos e o mapa
 * gerados por tools/gerar_teclado.py, o realce da tecla apertada e o nome
 * da tecla amarela na linha de status.
 */

#include "teclado.h"
#include "teclado_tela.h"
#include "vdp.h"

/* Dados gerados (teclado_tela_dados.c). */
extern const uint8_t tt_total;
extern const uint8_t tt_mascaras[];
extern const uint8_t tt_cores[];
extern const uint8_t tt_mapa[];
extern const uint8_t tt_realce[33][4];
extern const uint8_t tt_nome_largura[10];
extern const uint16_t tt_nome_inicio[10];
extern const uint8_t tt_nomes[];

#define LINHA0         8
#define LINHA_STATUS  21

static uint8_t realcada = TECLA_NENHUMA;
static uint8_t carregado;

static void carregar_ladrilhos(void)
{
    const uint8_t *mascara = tt_mascaras;
    uint8_t i;

    vdp_endereco_escrita(VDP_LADRILHO(0));
    for (i = 0; i < tt_total; ++i) {
        vdp_cores = tt_cores[i];
        vdp_ladrilho(mascara);
        mascara += 8;
    }
    carregado = 1;
}

/* Na primeira vez carrega os ladrilhos; depois só refaz o mapa. */
void teclado_tela_desenhar(void)
{
    const uint8_t *m = tt_mapa;
    uint16_t i;

    if (!carregado)
        carregar_ladrilhos();
    vdp_endereco_escrita(VDP_NOME(0, LINHA0));
    for (i = 0; i < 512; ++i)
        vdp_nome(*m++);
    realcada = TECLA_NENHUMA;
}

/* Troca a paleta das células da tecla: na segunda, o papel e a tinta
 * estão trocados. A paleta fica no segundo byte do nome. */
static void acender(uint8_t tecla, uint8_t sim)
{
    const uint8_t *r = tt_realce[tecla];
    uint8_t lin, col;

    for (lin = 0; lin < r[3]; ++lin) {
        for (col = 0; col < r[2]; ++col) {
            vdp_endereco_escrita(VDP_NOME(r[1] + col, r[0] + lin) + 1);
            vdp_byte(sim ? NOME_PALETA2 >> 8 : 0);
        }
    }
}

/* Escreve (ou apaga, com tecla fora das amarelas) a linha de status. */
static void status(uint8_t tecla)
{
    uint8_t i, largura;
    const uint8_t *nome;

    vdp_endereco_escrita(VDP_NOME(0, LINHA_STATUS));
    for (i = 0; i < 32; ++i)
        vdp_nome(LAD_CORPO);
    if (tecla < TECLA_ADICAO || tecla > TECLA_ADIVINHE_O_NUMERO)
        return;

    i = tecla - TECLA_ADICAO;
    largura = tt_nome_largura[i];
    nome = tt_nomes + tt_nome_inicio[i];
    vdp_cores = CORES(COR_TEXTO, COR_CORPO);
    vdp_endereco_escrita(VDP_LADRILHO(LAD_STATUS));
    for (i = 0; i < largura; ++i) {
        vdp_ladrilho(nome);
        nome += 8;
    }
    vdp_endereco_escrita(VDP_NOME((32 - largura) / 2, LINHA_STATUS));
    for (i = 0; i < largura; ++i)
        vdp_nome(LAD_STATUS + i);
}

void teclado_tela_mostrar(uint8_t tecla)
{
    if (tecla == realcada)
        return;
    if (realcada != TECLA_NENHUMA)
        acender(realcada, 0);
    if (tecla != TECLA_NENHUMA)
        acender(tecla, 1);
    if (realcada >= TECLA_ADICAO || tecla >= TECLA_ADICAO)
        status(tecla);
    realcada = tecla;
}
