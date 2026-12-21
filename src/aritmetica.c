/*
 * Adição, Subtração, Multiplicação, Divisão, Aritmética e Operação: as
 * seis atividades de contas, como na ROM (rotinas 071, 080, 0D3 e 2EB a
 * 3D4 de testes/smartstart-with-comments.asm).
 *
 * Cada jogo tem 10 contas "aa ± b = ?" com aa nos dígitos 1-2, b (1 a 9)
 * no dígito 4, o sinal no dígito especial e o '=' entre os dígitos 4 e
 * 5. A resposta entra nos dígitos 5-7. Em Operação a conta vem com o
 * resultado e o '#' piscando no lugar do sinal: a resposta é uma das
 * teclas + - × ÷. Três tentativas por conta.
 *
 * Pontos como na ROM: começa com 100, perde 4 por tentativa errada e 10
 * se errar as três (o simulador JS usa 90 e 3).
 */

#include "comum.h"
#include "display.h"
#include "nucleo.h"
#include "som.h"
#include "teclado.h"

#define CONTAS      10
#define TENTATIVAS  3

/* Sinais com os caracteres de display_especial(): 'x' = ×, '%' = ÷. */
static const char *sinais;          /* os que podem ser sorteados */
static uint8_t qtd_sinais;
static uint8_t operacao;            /* atividade Operação */

static char sinal;
static uint8_t a, b;
static uint16_t resultado;

static uint8_t perfeito;

/*
 * A conta de um sinal a partir dos dois números sorteados, como a rotina
 * 52F da ROM: n (1..99) e b (1..9).
 *   +  n + b
 *   -  (n + b) - b = n; se n + b passa de 99, vale n + b - 100
 *   x  n x b
 *   ÷  (n x b) ÷ b = n; se n x b passa de 99, n vira o algarismo das
 *      unidades de n + centenas (0 vira 9), até caber
 */
static void montar_conta(uint8_t n)
{
    uint16_t p;

    switch (sinal) {
        case '+':
            a = n;
            resultado = n + b;
            break;
        case '-':
            if (n + b > 99)
                n = n + b - 100;
            a = n + b;
            resultado = n;
            break;
        case 'x':
            a = n;
            resultado = (uint16_t)n * b;
            break;
        default:
            while ((p = (uint16_t)n * b) > 99) {
                n = (n + p / 100) % 10;
                if (!n)
                    n = 9;
            }
            a = p;
            resultado = n;
            break;
    }
}

/*
 * Sorteia uma conta como a ROM: o primeiro número de 1 a 99 (RAND_1_99) e
 * o segundo de 1 a 9 (RAND_1_9). Em Operação (rotina 080), uma conta em que
 * o resultado (seus dois últimos algarismos) é igual ao primeiro número
 * (x 1, ÷ 1, 25 x 5 = 125) ou em que dois sinais servem (2 ? 2, 4 ? 2 = 2)
 * vira a mesma conta com 6 e 3.
 */
static void sortear_conta(void)
{
    uint8_t r;

    sinal = sinais[sortear(qtd_sinais)];
    b = 1 + sortear(9);
    montar_conta(1 + sortear(99));
    if (operacao) {
        r = resultado % 100;
        if (r == a || (b == 2 && (a == 2 || r == 2))) {
            b = 3;
            montar_conta(6);
        }
    }
}

/* A conta no display, com ou sem o resultado; sem o sinal, '#' pisca. */
static void mostrar_conta(uint8_t com_resultado, uint8_t com_sinal)
{
    display_limpar();
    display_numero(a, 2);
    display_numero(b, 4);           /* antes do sinal: limpa o dígito 3 */
    if (com_resultado)
        display_numero(resultado, 7);
    if (com_sinal) {
        display_especial(sinal);
    } else {
        display_especial('#');
        display_piscar(PISCA_ESPECIAL);
    }
    display_especial2('=');
}

/* Operação: espera uma tecla de sinal, mostra-a no lugar do '#' e faz a
 * pausa PAUSE_20, como a ROM (0A6 a 0B9). */
static char pedir_sinal(void)
{
    static const char sinal_da_tecla[4] = { '+', '-', 'x', '%' };
    uint8_t t;
    char s;

    for (;;) {
        t = esperar_tecla();
        if (t >= TECLA_MAIS && t <= TECLA_DIVIDIDO)
            break;
        tocar_nota('h');
    }
    s = sinal_da_tecla[t - TECLA_MAIS];
    display_parar_piscar(PISCA_ESPECIAL);
    display_especial(s);
    esperar(PAUSA_20);
    return s;
}

/*
 * Uma conta inteira; devolve os pontos perdidos. As músicas tocam com a
 * resposta ainda no display. Depois vem a conta certa: parada por
 * PAUSE_20 se acertou, piscando por PAUSE_60 + PAUSE_20 se errou as três.
 */
static uint8_t perguntar(void)
{
    uint8_t tentativas = 0;
    uint8_t certo;

    sortear_conta();
    for (;;) {
        mostrar_conta(operacao, !operacao);
        if (operacao)
            certo = pedir_sinal() == sinal;
        else
            certo = pedir_numero(7, 3, 0) == resultado;

        if (certo) {
            tocar(MUSICA_CERTO);
            break;
        }
        perfeito = 0;
        if (++tentativas >= TENTATIVAS) {
            tocar(MUSICA_FALHOU);
            break;
        }
        tocar(MUSICA_ERRADO);
    }

    mostrar_conta(1, 1);
    if (certo) {
        esperar(PAUSA_20);
    } else {
        display_piscar(PISCA_TUDO);
        esperar(PAUSA_60 + PAUSA_20);
    }
    return penalidade(tentativas, 0);
}

static void jogar(const char *quais, uint8_t e_operacao)
{
    uint8_t k, pontos;

    sinais = quais;
    for (qtd_sinais = 0; quais[qtd_sinais]; ++qtd_sinais)
        ;
    operacao = e_operacao;

    tocar(MUSICA_ATIVIDADE);
    pontos = 100;
    perfeito = 1;
    for (k = 0; k < CONTAS; ++k)
        pontos -= perguntar();
    placar_final(pontos, perfeito, NADA_A_REVELAR);
}

static void adicao(void)        { jogar("+", 0); }
static void subtracao(void)     { jogar("-", 0); }
static void multiplicacao(void) { jogar("x", 0); }
static void divisao(void)       { jogar("%", 0); }
static void aritmetica(void)    { jogar("+-%x", 0); }
static void operacao_(void)     { jogar("+-%x", 1); }

const Atividade ativ_adicao        = { adicao, 0, 0 };
const Atividade ativ_subtracao     = { subtracao, 0, 0 };
const Atividade ativ_multiplicacao = { multiplicacao, 0, 0 };
const Atividade ativ_divisao       = { divisao, 0, 0 };
const Atividade ativ_aritmetica    = { aritmetica, 0, 0 };
const Atividade ativ_operacao      = { operacao_, 0, 0 };
