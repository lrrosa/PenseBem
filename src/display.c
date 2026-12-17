/*
 * Desenho do display de LEDs na tela do Spectrum.
 *
 * Cada dígito ocupa uma célula de 24x32 pixels (3 bytes de largura,
 * alinhada a byte). O dígito em si tem ~17 pixels e é levemente
 * inclinado, como os LEDs do aparelho; os pixels livres à direita
 * recebem os traços que o Pense Bem mostra entre os dígitos ('~' depois
 * do dígito 2 e '=' depois do dígito 4).
 *
 * As máscaras de cada segmento são calculadas uma vez, em
 * display_iniciar(), a partir das formas abaixo. Os segmentos apagados
 * aparecem com um pontilhado ralo, imitando o LED apagado atrás do
 * filtro vermelho.
 *
 * Regras de limpar, sinais especiais e piscar seguem o simulador JS
 * (objeto Display de pensebem.js).
 */

#include <arch/zx.h>
#include <string.h>
#include "display.h"
#include "relogio.h"

/* Posição do display na tela. */
#define TOPO_PX        12      /* linha de pixel do topo dos dígitos */
#define COLUNA_DIG1     5      /* coluna (em bytes) do dígito 1 */
#define CEL_ALT        32
#define CEL_BYTES       3

/* Painel preto em volta dos dígitos (em células de 8x8); a última linha
 * tem as quatro barrinhas coloridas do aparelho. */
#define PAINEL_LIN0     1
#define PAINEL_LIN1     6
#define PAINEL_COL0     3
#define PAINEL_COL1    28

#define ATTR_PAINEL    (PAPER_BLACK | INK_RED | BRIGHT)

/*
 * Forma de um segmento: nas linhas y0..y1 acende 'largura' pixels a
 * partir de x, que vai de xi (na linha y0) a xf (na linha y1). Com
 * xi == xf é um retângulo; com xi != xf, uma diagonal.
 * Coordenadas sem inclinação, dentro da célula 24x32.
 */
typedef struct {
    uint16_t bit;
    uint8_t y0, y1;
    int8_t xi, xf;
    uint8_t largura;
} Forma;

static const Forma formas[] = {
    { SEG_A,          1,  3,  3,  3, 9 },
    { SEG_B,          4, 13, 12, 12, 3 },
    { SEG_C,         17, 26, 12, 12, 3 },
    { SEG_D,         27, 29,  3,  3, 9 },
    { SEG_E,         17, 26,  0,  0, 3 },
    { SEG_F,          4, 13,  0,  0, 3 },
    { SEG_G,         14, 16,  3,  3, 9 },
    { SEG_TRACO_SUP,  9, 11, 17, 17, 5 },
    { SEG_TRACO_INF, 19, 21, 17, 17, 5 },
    { SEG_VERT_SUP,   4, 12,  6,  6, 3 },
    { SEG_VERT_INF,  18, 26,  6,  6, 3 },
    /* Diagonais finas que saem dos cantos e convergem no centro (x = 7),
     * formando o x e os raios do *. Espelhadas: pixel p <-> 14 - p. */
    { SEG_DIAG_NO,    5, 13,  1,  5, 2 },
    { SEG_DIAG_NE,    5, 13, 12,  8, 2 },
    { SEG_DIAG_SO,   17, 25,  5,  1, 2 },
    { SEG_DIAG_SE,   17, 25,  8, 12, 2 },
    { SEG_PONTOS,     7,  9,  6,  6, 3 },     /* ponto de cima do ÷ */
    { SEG_PONTOS,    21, 23,  6,  6, 3 },     /* ponto de baixo do ÷ */
};
#define N_FORMAS (sizeof(formas) / sizeof(formas[0]))

/* Deslocamento para a direita de cada linha, dando a inclinação. */
#define INCLINACAO(y) ((uint8_t)((29 - (y)) / 10))

/* Segmentos de cada dígito (índice 1..7) que aparecem pontilhados quando
 * apagados. Os segmentos extras do dígito 3 (sinais de operação) ficam
 * escuros quando apagados: pontilhados, embolavam o dígito. */
static const uint16_t pontilhaveis[DISPLAY_DIGITOS + 1] = {
    0,
    SEG_DIGITO,
    SEG_DIGITO | SEG_TRACO_SUP,
    SEG_DIGITO,
    SEG_DIGITO | SEG_TRACO_SUP | SEG_TRACO_INF,
    SEG_DIGITO,
    SEG_DIGITO,
    SEG_DIGITO,
};

/*
 * Tabelas lidas pelo desenho em assembly (display_asm.asm); o sccz80 não
 * acrescenta enchimento, então os deslocamentos abaixo são fixos.
 *
 * Linha de máscara (6 bytes): endereço da linha no buffer da célula,
 * pontilhado daquela linha e os 3 bytes de pixels.
 */
typedef struct {
    uint8_t *destino;        /* +0 */
    uint8_t pontos;          /* +2 */
    uint8_t m[CEL_BYTES];    /* +3 */
} LinhaMascara;

/* Forma já calculada (5 bytes): bit do segmento e suas linhas. */
typedef struct {
    uint16_t bit;            /* +0 */
    LinhaMascara *linhas;    /* +2 */
    uint8_t n;               /* +4 */
} FormaPronta;

/* Soma das alturas (y1 - y0 + 1) de todas as formas: hoje 115. */
#define MAX_LINHAS_MASCARA 128
static LinhaMascara mascara[MAX_LINHAS_MASCARA];

/* Pontilhado do segmento apagado, por (y & 3). */
static const uint8_t pontilhado[4] = { 0x88, 0x00, 0x22, 0x00 };

static uint16_t conteudo[DISPLAY_DIGITOS + 1];   /* o que deve aparecer */
static uint16_t desenhado[DISPLAY_DIGITOS + 1];  /* o que está na tela */
static uint16_t pisca;                           /* bits PISCA_* */
static uint8_t apagado;                          /* fase "apagada" do piscar */
static uint8_t ligado = 1;

/* Usados por display_asm.asm. */
uint8_t celula[CEL_ALT * CEL_BYTES];             /* a célula montada */
FormaPronta forma_pronta[N_FORMAS];
uint8_t da_nformas;
uint16_t da_segs;                                /* segmentos acesos */
uint16_t da_fantasmas;                           /* segmentos pontilhados */
uint8_t *da_tela;                                /* canto da célula na tela */

extern void desenhar_asm(void);

static void gerar_mascaras(void)
{
    uint8_t f, y, i, n = 0;
    int16_t x, px, dx, dy, passo;
    const Forma *fm;
    LinhaMascara *l;

    /* Tudo em int16_t explícito: com uint8_t misturado, o sccz80 faz a
     * divisão sem sinal e as diagonais para a esquerda (xf < xi) saíam
     * com x enorme, escrevendo fora da máscara. */
    for (f = 0; f < N_FORMAS; ++f) {
        fm = &formas[f];
        forma_pronta[f].bit = fm->bit;
        forma_pronta[f].linhas = &mascara[n];
        forma_pronta[f].n = 0;
        dx = (int16_t)fm->xf - (int16_t)fm->xi;
        dy = (int16_t)fm->y1 - (int16_t)fm->y0;
        for (y = fm->y0; y <= fm->y1; ++y) {
            if (n >= MAX_LINHAS_MASCARA)
                break;      /* tabela cheia: aumente MAX_LINHAS_MASCARA */
            l = &mascara[n++];
            ++forma_pronta[f].n;
            l->destino = &celula[(uint16_t)y * CEL_BYTES];
            l->pontos = pontilhado[y & 3];
            l->m[0] = l->m[1] = l->m[2] = 0;
            /* x = xi + dx * (y - y0) / dy, arredondado para o mais próximo */
            x = fm->xi;
            if (dy != 0 && dx != 0) {
                passo = (int16_t)(y - fm->y0);
                if (dx > 0)
                    x += (dx * passo + dy / 2) / dy;
                else
                    x -= (-dx * passo + dy / 2) / dy;
            }
            for (i = 0; i < fm->largura; ++i) {
                px = x + (int16_t)i + (int16_t)INCLINACAO(y);
                if (px >= 0 && px < CEL_BYTES * 8)
                    l->m[(uint8_t)px >> 3] |= 0x80 >> ((uint8_t)px & 7);
            }
        }
    }
    da_nformas = N_FORMAS;
}

/* Monta a célula (formas acesas cheias, apagadas pontilhadas) e copia
 * para a tela; o trabalho pesado fica em display_asm.asm. */
static void desenhar_celula(uint8_t pos, uint16_t segs)
{
    if (ligado) {
        da_segs = segs;
        da_fantasmas = pontilhaveis[pos];
    } else {
        da_segs = da_fantasmas = 0;
    }
    da_tela = zx_pxy2saddr((COLUNA_DIG1 + (pos - 1) * CEL_BYTES) * 8, TOPO_PX);
    desenhar_asm();
}

/* Segmentos visíveis agora, considerando o piscar. */
static uint16_t visivel(uint8_t pos)
{
    uint16_t v = conteudo[pos];

    if (apagado) {
        if (pisca & (1 << (pos - 1)))
            v &= ~SEG_DIGITO;
        if (pisca & PISCA_ESPECIAL) {
            if (pos == 3)
                v = 0;
            else if (pos == 2)
                v &= ~SEG_TRACO_SUP;
        }
        if ((pisca & PISCA_ESPECIAL2) && pos == 4)
            v &= ~(SEG_TRACO_SUP | SEG_TRACO_INF);
    }
    return v;
}

static void refrescar(uint8_t pos)
{
    uint16_t v = visivel(pos);
    if (v != desenhado[pos]) {
        desenhado[pos] = v;
        desenhar_celula(pos, v);
    }
}

static void refrescar_tudo(void)
{
    uint8_t pos;
    for (pos = 1; pos <= DISPLAY_DIGITOS; ++pos)
        refrescar(pos);
}

static void mudar(uint8_t pos, uint16_t manter, uint16_t novos)
{
    if (pos < 1 || pos > DISPLAY_DIGITOS)
        return;
    conteudo[pos] = (conteudo[pos] & manter) | novos;
    refrescar(pos);
}

/* Barrinhas vermelha, amarela, azul e verde: 12x2 pixels cada, começando
 * no meio da coluna dada (nunca duas na mesma célula). */
static const uint8_t barra_coluna[4] = { 16, 19, 22, 25 };
static const uint8_t barra_cor[4] = { INK_RED, INK_YELLOW, INK_BLUE, INK_GREEN };
#define BARRA_Y  (PAINEL_LIN1 * 8 + 2)

static void desenhar_barras(void)
{
    uint8_t i, y, c;
    uint8_t *p;

    for (i = 0; i < 4; ++i) {
        c = barra_coluna[i];
        for (y = BARRA_Y; y < BARRA_Y + 2; ++y) {
            p = zx_pxy2saddr(c * 8, y);
            p[0] = 0x0F;
            p[1] = 0xFF;
        }
        p = zx_cxy2aaddr(c, PAINEL_LIN1);
        p[0] = p[1] = PAPER_BLACK | barra_cor[i] | BRIGHT;
    }
}

void display_iniciar(void)
{
    uint8_t lin;

    gerar_mascaras();

    for (lin = PAINEL_LIN0; lin <= PAINEL_LIN1; ++lin)
        memset(zx_cxy2aaddr(PAINEL_COL0, lin), ATTR_PAINEL,
               PAINEL_COL1 - PAINEL_COL0 + 1);
    desenhar_barras();

    memset(conteudo, 0, sizeof(conteudo));
    memset(desenhado, 0xFF, sizeof(desenhado));   /* força o redesenho */
    pisca = 0;
    apagado = 0;
    refrescar_tudo();
}

void display_limpar_faixa(uint8_t ini, uint8_t fim)
{
    uint8_t pos;

    pisca = 0;
    apagado = 0;
    for (pos = ini; pos <= fim; ++pos)
        display_caractere(pos, ' ');
    if (fim - ini >= 3)
        display_especial(' ');
    if (fim - ini >= 5)
        display_especial2(' ');
    refrescar_tudo();   /* dígitos fora da faixa que estavam piscando */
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
        case '-':
        case '*': segs = SEG_G; break;
        case '_': segs = SEG_D; break;
        case 'E': segs = SEG_A | SEG_D | SEG_E | SEG_F | SEG_G; break;
        case 'L': segs = SEG_D | SEG_E | SEG_F; break;
        default:  segs = 0; break;
    }
    mudar(pos, ~SEG_DIGITO, segs);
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

void display_texto(const char *s, uint8_t pos)
{
    uint8_t n = strlen(s);
    while (n--)
        display_caractere(pos--, s[n]);
}

#define OPERADOR  (SEG_VERT_SUP | SEG_VERT_INF | SEG_DIAG_NO | SEG_DIAG_NE | \
                   SEG_DIAG_SO | SEG_DIAG_SE | SEG_PONTOS)
#define DIAGONAIS (SEG_DIAG_NO | SEG_DIAG_NE | SEG_DIAG_SO | SEG_DIAG_SE)
#define VERTICAIS (SEG_VERT_SUP | SEG_VERT_INF)

void display_especial(char c)
{
    uint16_t dig3 = 0;
    uint16_t traco = 0;

    switch (c) {
        case '-': dig3 = SEG_G; break;
        case '+': dig3 = SEG_G | VERTICAIS; break;
        case 'x': dig3 = DIAGONAIS; break;
        case '%': dig3 = SEG_G | SEG_PONTOS; break;
        case '*': dig3 = SEG_G | VERTICAIS | DIAGONAIS; break;
        case '#': dig3 = SEG_G | VERTICAIS | DIAGONAIS | SEG_PONTOS; break;
        case '~': traco = SEG_TRACO_SUP; break;
    }
    /* O especial ocupa o dígito 3 inteiro e o traço depois do dígito 2. */
    mudar(3, 0, dig3);
    mudar(2, ~SEG_TRACO_SUP, traco);
}

void display_especial2(char c)
{
    uint16_t tracos = 0;

    if (c == '=')
        tracos = SEG_TRACO_SUP | SEG_TRACO_INF;
    else if (c == '-')
        tracos = SEG_TRACO_SUP;
    mudar(4, ~(SEG_TRACO_SUP | SEG_TRACO_INF), tracos);
}

void display_piscar(uint16_t quais)
{
    pisca |= quais;
    display_atualizar();
}

void display_parar_piscar(uint16_t quais)
{
    pisca &= ~quais;
    if (!pisca)
        apagado = 0;
    refrescar_tudo();
}

void display_ligar(uint8_t sim)
{
    if (sim == ligado)
        return;
    ligado = sim;
    memset(desenhado, 0xFF, sizeof(desenhado));   /* força o redesenho */
    refrescar_tudo();
}

void display_atualizar(void)
{
    /* Como no simulador: a cada segundo, 300 ms apagado e 700 ms aceso. */
    uint8_t fase = pisca && relogio_decimo < 3;
    if (fase != apagado) {
        apagado = fase;
        refrescar_tudo();
    }
}
