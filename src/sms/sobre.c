/*
 * Tela "Sobre" no Master System: cartão branco nas linhas do teclado
 * (8..20), com a fonte de tools/gerar_fonte_sms.py. As letras têm
 * ladrilhos próprios, então abrir e fechar só muda os nomes na tela.
 */

#include <intrinsic.h>
#include "controle.h"
#include "display.h"
#include "sobre.h"
#include "teclado.h"
#include "teclado_tela.h"
#include "vdp.h"

#define LIN0    8
#define LIN1   20

/* Fora do ASCII (códigos de tools/gerar_fonte_sms.py). */
#define COPYRIGHT  "\x7F"
#define E_AGUDO    "\x80"
#define A_TIL      "\x81"

/* Dados gerados (fonte_dados.c). */
extern const uint8_t fonte_total;
extern const uint8_t fonte_indice[];     /* a partir do espaço */
extern const uint8_t fonte_letras[];

/* Uma linha da tela por '\n', a partir da linha LIN0. */
static const char texto[] =
    "\n"
    COPYRIGHT " 2026 - Leonardo Roman da Rosa\n"
    "GPL v.3\n"
    "\n"
    "Baseado no trabalho de\n"
    "L. Pereira e Felipe Sanches\n"
    "\n"
    "\"Pense Bem\" " E_AGUDO " marca registrada\n"
    "da Tectoy.\n"
    "\n"
    "\n"
    "Aperte um bot" A_TIL "o";

#define LINHA_DICA 19

static uint8_t carregada;

static void carregar_letras(void)
{
    const uint8_t *f = fonte_letras;
    uint8_t i;

    vdp_cores = CORES(COR_TEXTO, COR_CARTAO);
    vdp_endereco_escrita(VDP_LADRILHO(LAD_LETRAS));
    for (i = 0; i < fonte_total; ++i) {
        vdp_ladrilho(f);
        f += 8;
    }
    carregada = 1;
}

/* Uma linha do cartão com o texto s..fim centrado. */
static void linha(uint8_t lin, const char *s, const char *fim)
{
    uint8_t col, col0, col1;
    /* O texto é azul na primeira paleta e vermelho na segunda. */
    uint16_t base = lin == LINHA_DICA ? LAD_LETRAS | NOME_PALETA2 : LAD_LETRAS;

    col0 = (32 - (uint8_t)(fim - s)) / 2;
    col1 = col0 + (uint8_t)(fim - s);
    vdp_endereco_escrita(VDP_NOME(0, lin));
    for (col = 0; col < 32; ++col) {
        if (col >= col0 && col < col1)
            vdp_nome(base + fonte_indice[(uint8_t)*s++ - ' ']);
        else
            vdp_nome(LAD_LETRAS);
    }
}

/* Espera os botões mudarem de estado (ou o PAUSE, que conta como um
 * aperto), mantendo o display em dia. */
static void esperar_botao(uint8_t apertado)
{
    while (!controle_tecla != !apertado) {
        intrinsic_halt();
        display_atualizar();
        if (apertado && controle_pause())
            return;
    }
}

void sobre_mostrar(void)
{
    const char *s = texto;
    const char *fim;
    uint8_t lin;
    uint8_t cursor = controle_cursor;

    cursor_esconder();
    if (!carregada)
        carregar_letras();
    for (lin = LIN0; lin <= LIN1; ++lin) {
        for (fim = s; *fim && *fim != '\n'; ++fim)
            ;
        linha(lin, s, fim);
        s = *fim ? fim + 1 : fim;
    }

    esperar_botao(0);
    esperar_botao(1);
    esperar_botao(0);
    controle_cursor = cursor;           /* o direcional não vale aqui */
    teclado_tela_desenhar();
}
