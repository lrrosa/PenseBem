/*
 * Desenho do display de LEDs na tela do Spectrum.
 *
 * Cada dígito ocupa uma célula de 24x32 pixels (3 bytes de largura,
 * alinhada a byte). O dígito em si tem ~17 pixels e é levemente
 * inclinado, como os LEDs do aparelho; os pixels livres à direita
 * recebem os traços que o Pense Bem mostra entre os dígitos ('-' depois
 * do dígito 2 e '=' depois do 4).
 *
 * As formas dos segmentos vêm de tools/gerar_display.py
 * (display_dados.c); a célula é montada em display_asm.asm e copiada
 * para a tela pela parte de cada máquina (display_tela.c em src/zx,
 * src/msx e src/sms). Os segmentos apagados aparecem sempre com um pontilhado
 * ralo, mesmo com o aparelho desligado: é o LED apagado visto através
 * do acrílico vermelho.
 *
 * Regras de limpar, sinais especiais e piscar seguem o simulador JS
 * (objeto Display de pensebem.js).
 */

#include <string.h>
#include "display.h"
#include "display_dados.h"
#include "display_tela.h"
#include "relogio.h"

/* Formas extra de cada célula, além dos 7 segmentos. */
static const uint8_t *const extra[DISPLAY_DIGITOS + 1] = {
    0, 0, dd_traco, dd_especial, dd_igual, 0, 0, 0
};


static uint16_t conteudo[DISPLAY_DIGITOS + 1];   /* o que deve aparecer */
static uint16_t desenhado[DISPLAY_DIGITOS + 1];  /* o que está na tela */
static uint16_t pisca;                           /* bits PISCA_* */
static uint8_t apagado;                          /* fase "apagada" do piscar */
static uint8_t ligado = 1;
static uint8_t escuro;                           /* apagado durante uma nota */

/* Usados por display_asm.asm. */
uint8_t celula[CEL_ALT * CEL_BYTES];             /* a célula montada */
uint16_t da_segs;                                /* segmentos acesos */
uint16_t da_fantasmas;                           /* segmentos pontilhados */
const uint8_t *da_extra;                         /* formas extra da célula */

extern void montar_celula(void);

/* Monta a célula (formas acesas cheias, apagadas pontilhadas) e copia
 * para a tela. */
static void desenhar_celula(uint8_t pos, uint16_t segs)
{
    da_segs = ligado ? segs : 0;
    /* Só os 7 segmentos aparecem pontilhados quando apagados. Os sinais
     * do dígito 3 embolavam o dígito, e os pontos do '-' e do '='
     * alinhavam com os dos dígitos vizinhos, parecendo uni-los. */
    da_fantasmas = SEG_DIGITO;
    da_extra = extra[pos];
    montar_celula();
    tela_celula(pos);
}

/* Segmentos visíveis agora, considerando o piscar. */
static uint16_t visivel(uint8_t pos)
{
    uint16_t v = conteudo[pos];

    if (escuro)
        return 0;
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

void display_iniciar(void)
{
    tela_painel();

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
    /* Recomeça na fase acesa, como a ROM ao esperar uma tecla e no fim
     * das músicas (rotina 688). */
    relogio_zerar();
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

void display_escurecer(uint8_t sim)
{
    if (sim == escuro)
        return;
    escuro = sim;
    refrescar_tudo();
}

void display_atualizar(void)
{
    /* A cada segundo, 700 ms aceso e depois 300 ms apagado: na ROM são
     * 40 varreduras do display acesas e 16 apagadas. */
    uint8_t fase = pisca && relogio_decimo >= 7;
    if (fase != apagado) {
        apagado = fase;
        refrescar_tudo();
    }
}
