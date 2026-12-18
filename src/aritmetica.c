/*
 * Adição, Subtração, Multiplicação, Divisão, Aritmética e Operação: as
 * seis atividades de contas, como Aritmetica e Operacao no simulador JS.
 *
 * Cada jogo tem 10 contas "aa ± b = ?" com aa de 0 a 98 nos dígitos 1-2,
 * b de 0 a 8 no dígito 4, o sinal no dígito especial e o '=' entre os
 * dígitos 4 e 5. A resposta entra nos dígitos 5-7. Em Operação a conta
 * vem com o resultado e o '#' piscando no lugar do sinal: a resposta é
 * uma das teclas + - × ÷. Três tentativas por conta.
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
 * Sorteia uma conta, recusando as que o aparelho não faz: ÷ 0, + 0 e
 * - 0, × 1 e ÷ 1, subtração e divisão com resultado menor que 1; em
 * Operação, também 0 × b, 0 ÷ b e as contas em que dois sinais dariam o
 * mesmo resultado (2 ? 2 = 4, 4 ? 2 = 2). Em × e ÷, aa vira múltiplo de b.
 */
static void sortear_conta(void)
{
    uint8_t vezes_ou_dividido;

    for (;;) {
        sinal = sinais[sortear(qtd_sinais)];
        a = sortear(99);
        b = sortear(9);
        vezes_ou_dividido = sinal == 'x' || sinal == '%';

        if (b == 0 && sinal != 'x')
            continue;
        if (vezes_ou_dividido && b == 1)
            continue;
        if ((sinal == '-' || sinal == '%') && a < b)
            continue;

        if (vezes_ou_dividido && b)
            a -= a % b;
        switch (sinal) {
            case '+': resultado = a + b; break;
            case '-': resultado = a - b; break;
            case 'x': resultado = (uint16_t)a * b; break;
            default:  resultado = a / b; break;
        }

        if (operacao) {
            if (vezes_ou_dividido && a == 0)
                continue;
            if (b == 2 && (a == 2 || resultado == 2))
                continue;
        }
        return;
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

/* Operação: espera uma tecla de sinal e a mostra no lugar do '#'. */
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
    display_especial(s);
    display_parar_piscar(PISCA_ESPECIAL);
    esperar(2);
    return s;
}

/* Uma conta inteira; devolve os pontos perdidos. */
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
            certo = pedir_numero(7, 3) == resultado;

        display_limpar();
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
        esperar(2);
    }

    /* A conta certa piscando: 1 s se acertou, 3 s se errou todas. */
    mostrar_conta(1, 1);
    display_piscar(PISCA_TUDO);
    esperar(certo ? 10 : 30);
    display_limpar();
    esperar(4);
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
    for (;;) {
        pontos = 100;
        perfeito = 1;
        for (k = 0; k < CONTAS; ++k)
            pontos -= perguntar();
        esperar(10);
        placar_final(pontos, perfeito);
    }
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
