/*
 * Desenho do display de LEDs na tela do Spectrum.
 *
 * Cada dígito ocupa uma célula de 24x32 pixels (3 bytes de largura,
 * alinhada a byte). O dígito em si tem ~17 pixels e é levemente
 * inclinado, como os LEDs do aparelho; os ~7 pixels livres à direita
 * ficam para os sinais especiais ('=' e '~') que o Pense Bem mostra
 * entre os dígitos.
 *
 * As máscaras de cada segmento são calculadas uma vez, em
 * display_iniciar(), a partir dos retângulos abaixo. Os segmentos
 * apagados aparecem com um pontilhado ralo, imitando o LED apagado
 * atrás do filtro vermelho.
 */

#include <arch/zx.h>
#include <string.h>
#include "display.h"

/* Posição do display na tela. */
#define TOPO_PX        12      /* linha de pixel do topo dos dígitos */
#define COLUNA_DIG1     5      /* coluna (em bytes) do dígito 1 */
#define CEL_ALT        32
#define CEL_BYTES       3

/* Painel preto em volta dos dígitos (em células de 8x8). */
#define PAINEL_LIN0     1
#define PAINEL_LIN1     5
#define PAINEL_COL0     3
#define PAINEL_COL1    28

#define ATTR_PAINEL    (PAPER_BLACK | INK_RED | BRIGHT)
#define ATTR_GABINETE  (PAPER_WHITE | INK_BLACK)

typedef struct {
    uint8_t y0, y1;   /* linhas, inclusive */
    uint8_t x0, x1;   /* colunas sem inclinação, inclusive */
} Retangulo;

/* Geometria de cada segmento dentro da célula 24x32. */
static const Retangulo geometria[7] = {
    {  1,  3,  5, 13 },   /* a */
    {  4, 13, 14, 16 },   /* b */
    { 17, 26, 14, 16 },   /* c */
    { 27, 29,  5, 13 },   /* d */
    { 17, 26,  2,  4 },   /* e */
    {  4, 13,  2,  4 },   /* f */
    { 14, 16,  5, 13 },   /* g */
};

/* Deslocamento para a direita de cada linha, dando a inclinação. */
#define INCLINACAO(y) ((uint8_t)((29 - (y)) / 10))

/* Linha de máscara de um segmento. */
typedef struct {
    uint8_t y;
    uint8_t m[CEL_BYTES];
} LinhaMascara;

#define MAX_LINHAS_MASCARA 64
static LinhaMascara mascara[MAX_LINHAS_MASCARA];
static uint8_t inicio_seg[8];      /* índice da 1ª linha de cada segmento */

/* Pontilhado do segmento apagado, por (y & 3). */
static const uint8_t pontilhado[4] = { 0x88, 0x00, 0x22, 0x00 };

static uint8_t conteudo[DISPLAY_DIGITOS + 1];
static uint8_t celula[CEL_ALT][CEL_BYTES];

static void gerar_mascaras(void)
{
    uint8_t s, y, x, n = 0;
    const Retangulo *r;
    LinhaMascara *l;

    for (s = 0; s < 7; ++s) {
        r = &geometria[s];
        inicio_seg[s] = n;
        for (y = r->y0; y <= r->y1; ++y, ++n) {
            l = &mascara[n];
            l->y = y;
            l->m[0] = l->m[1] = l->m[2] = 0;
            for (x = r->x0; x <= r->x1; ++x) {
                uint8_t px = x + INCLINACAO(y);
                l->m[px >> 3] |= 0x80 >> (px & 7);
            }
        }
    }
    inicio_seg[7] = n;
}

static void desenhar_celula(uint8_t pos, uint8_t segs)
{
    uint8_t s, i, y, d;
    uint8_t *tela;
    const LinhaMascara *l;

    memset(celula, 0, sizeof(celula));

    for (s = 0; s < 7; ++s) {
        uint8_t aceso = segs & (1 << s);
        for (i = inicio_seg[s]; i < inicio_seg[s + 1]; ++i) {
            l = &mascara[i];
            d = aceso ? 0xFF : pontilhado[l->y & 3];
            celula[l->y][0] |= l->m[0] & d;
            celula[l->y][1] |= l->m[1] & d;
            celula[l->y][2] |= l->m[2] & d;
        }
    }

    tela = zx_pxy2saddr((COLUNA_DIG1 + (pos - 1) * CEL_BYTES) * 8, TOPO_PX);
    for (y = 0; y < CEL_ALT; ++y) {
        tela[0] = celula[y][0];
        tela[1] = celula[y][1];
        tela[2] = celula[y][2];
        tela = zx_saddrpdown(tela);
    }
}

void display_iniciar(void)
{
    uint8_t lin;

    gerar_mascaras();

    for (lin = PAINEL_LIN0; lin <= PAINEL_LIN1; ++lin)
        memset(zx_cxy2aaddr(PAINEL_COL0, lin), ATTR_PAINEL,
               PAINEL_COL1 - PAINEL_COL0 + 1);

    memset(conteudo, 0xFF, sizeof(conteudo));   /* força o redesenho */
    display_limpar();
}

void display_limpar(void)
{
    uint8_t pos;
    for (pos = 1; pos <= DISPLAY_DIGITOS; ++pos)
        display_segmentos(pos, 0);
}

void display_segmentos(uint8_t pos, uint8_t segs)
{
    if (pos < 1 || pos > DISPLAY_DIGITOS || conteudo[pos] == segs)
        return;
    conteudo[pos] = segs;
    desenhar_celula(pos, segs);
}

/* Fonte de 7 segmentos, mesma forma da ROM original (6 com 'a', 9 com 'd'). */
static const uint8_t fonte_digitos[10] = {
    0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F
};

void display_caractere(uint8_t pos, char c)
{
    uint8_t segs;

    if (c >= '0' && c <= '9')
        segs = fonte_digitos[c - '0'];
    else switch (c) {
        case '-': segs = SEG_G; break;
        case '_': segs = SEG_D; break;
        case 'E': segs = SEG_A | SEG_D | SEG_E | SEG_F | SEG_G; break;
        case 'L': segs = SEG_D | SEG_E | SEG_F; break;
        default:  segs = 0; break;
    }
    display_segmentos(pos, segs);
}

void display_numero(uint16_t n, uint8_t pos)
{
    display_caractere(pos, '0' + n % 10);
    if (n < 100) {
        n /= 10;
        display_caractere(pos - 1, n ? '0' + n : ' ');
    } else {
        display_caractere(pos - 1, '0' + (n / 10) % 10);
        display_caractere(pos - 2, '0' + (n / 100) % 10);
    }
}
