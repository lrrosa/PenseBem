/*
 * Número do meio e Adivinhe o número, como na ROM (rotinas 27C e 2BA de
 * testes/smartstart-with-comments.asm), inclusive os intervalos dos
 * sorteios.
 *
 * As duas mostram um número nos dígitos 1-2 e outro nos dígitos 5-6
 * (com o zero à esquerda apagado, como a ROM faz somando 0x0D ao
 * algarismo das dezenas) e pedem o palpite nos dígitos 3-4: o '*' pisca
 * no dígito 3 até o primeiro algarismo; aí aparecem o traço antes do
 * dígito 3 e o '=' depois do 4. O simulador acende só a barra de cima
 * do '=', mas no aparelho o sinal é um LED só.
 */

#include "comum.h"
#include "display.h"
#include "nucleo.h"
#include "som.h"
#include "teclado.h"

#define PERGUNTAS    10
#define TENTATIVAS    3
#define PALPITES     10        /* Adivinhe: R10 = 10 na ROM */

static void mostrar_limites(uint8_t baixo, uint8_t alto)
{
    display_limpar();
    display_numero(baixo, 2);
    display_numero(alto, 6);
}

/* Palpite de até 2 algarismos nos dígitos 3-4; com mais, valem os dois
 * últimos. ENTER sem nada digitado vale 0, como na ROM. */
static uint8_t pedir_palpite(void)
{
    uint8_t dezena = 0, unidade = 0, vazio = 1, t;

    display_especial('*');
    display_piscar(PISCA_ESPECIAL);
    for (;;) {
        t = esperar_tecla();
        if (t == TECLA_ENTER) {
            display_parar_piscar(PISCA_TUDO);
            break;
        } else if (TECLA_E_DIGITO(t)) {
            if (vazio) {
                vazio = 0;
                display_parar_piscar(PISCA_TUDO);
                display_especial('~');
                display_especial2('=');
            }
            dezena = unidade;
            unidade = TECLA_DIGITO(t);
            display_caractere(3, dezena ? '0' + dezena : ' ');
            display_caractere(4, '0' + unidade);
            tocar_nota_acesa('c');
        } else {
            tocar_nota('h');
        }
    }
    return dezena * 10 + unidade;
}

/* ---------------------------------------------------------------- */
/*
 * Número do meio: 10 perguntas com o número de baixo e o de cima; a
 * resposta é o do meio. Como na ROM, os três saem de uma base (1 a 99)
 * e de um passo (1 a 9): base, base + passo, base + 2 x passo; se o de
 * cima passaria de 99, a base vira 50. Três tentativas; os pontos são
 * como nas contas. Depois de cada pergunta a resposta certa aparece
 * entre os dois números: parada por PAUSE_20 se acertou, com tudo
 * piscando por PAUSE_60 + PAUSE_20 se errou as três.
 */

static void meio_iniciar(void)
{
    uint8_t q, t, baixo, passo, meio, pontos = 100, perfeito = 1;

    tocar(MUSICA_ATIVIDADE);
    for (q = 0; q < PERGUNTAS; ++q) {
        baixo = 1 + sortear(99);
        passo = 1 + sortear(9);
        if (baixo + 2 * passo > 99)
            baixo = 50;
        meio = baixo + passo;

        for (t = 0;;) {
            mostrar_limites(baixo, meio + passo);
            if (pedir_palpite() == meio) {
                tocar(MUSICA_CERTO);
                break;
            }
            perfeito = 0;
            if (++t >= TENTATIVAS) {
                tocar(MUSICA_FALHOU);
                break;
            }
            tocar(MUSICA_ERRADO);
        }

        display_especial('~');
        display_especial2('=');
        display_numero(meio, 4);
        if (t >= TENTATIVAS) {
            display_piscar(PISCA_TUDO);
            esperar(PAUSA_60 + PAUSA_20);
        } else {
            esperar(PAUSA_20);
        }
        pontos -= penalidade(t, 0);
    }
    placar_final(pontos, perfeito, NADA_A_REVELAR);
}

/* ---------------------------------------------------------------- */
/*
 * Adivinhe o número: um número só, de 1 a 99, entre 0 e 99. Cada
 * palpite errado custa 10 pontos e vira o novo limite de baixo ou de
 * cima. Acertar termina o jogo; com 10 palpites errados também, e o
 * número aparece nos dígitos 3-4 junto com os pontos. Depois de cada
 * palpite, a pausa PAUSE_20 (rotina 3D4).
 */

static void adivinhe_iniciar(void)
{
    uint8_t segredo, chute, baixo = 0, alto = 99, palpites = PALPITES;
    uint8_t pontos = 100, perfeito = 1;

    tocar(MUSICA_ATIVIDADE);
    segredo = 1 + sortear(99);
    for (;;) {
        mostrar_limites(baixo, alto);
        chute = pedir_palpite();
        if (chute == segredo) {
            tocar(MUSICA_CERTO);
            esperar(PAUSA_20);
            break;
        }
        perfeito = 0;
        pontos -= 10;
        tocar(MUSICA_ERRADO);
        if (chute < segredo)
            baixo = chute;
        else
            alto = chute;
        esperar(PAUSA_20);
        if (--palpites == 0)
            placar_final(pontos, perfeito, segredo);
    }
    placar_final(pontos, perfeito, NADA_A_REVELAR);
}

const Atividade ativ_numero_do_meio = { meio_iniciar, 0, 0 };
const Atividade ativ_adivinhe = { adivinhe_iniciar, 0, 0 };
