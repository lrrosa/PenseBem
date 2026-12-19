/*
 * Número do meio e Adivinhe o número, como na ROM (rotinas 27C e 2BA de
 * testes/smartstart-with-comments.asm). Os sorteios seguem os intervalos
 * do simulador JS, porque os da ROM saem de contadores da varredura do
 * teclado.
 *
 * As duas mostram um número nos dígitos 1-2 e outro nos dígitos 5-6
 * (sempre com dois algarismos) e pedem o palpite nos dígitos 3-4: o '*'
 * pisca no dígito 3 até o primeiro algarismo; aí aparecem o traço antes
 * do dígito 3 e o '=' depois do 4. O simulador acende só a barra de
 * cima do '=', mas no aparelho o sinal é um LED só.
 */

#include "comum.h"
#include "display.h"
#include "nucleo.h"
#include "som.h"
#include "teclado.h"

#define PERGUNTAS    10
#define TENTATIVAS    3
#define PALPITES     10        /* Adivinhe: R10 = 10 na ROM */

/* n (0..99) com dois algarismos, terminando no dígito 'pos'. */
static void dois_digitos(uint8_t n, uint8_t pos)
{
    display_caractere(pos - 1, '0' + n / 10);
    display_caractere(pos, '0' + n % 10);
}

static void mostrar_limites(uint8_t baixo, uint8_t alto)
{
    display_limpar();
    dois_digitos(baixo, 2);
    dois_digitos(alto, 6);
}

/* Palpite de até 2 algarismos nos dígitos 3-4; com mais, valem os dois
 * últimos. ENTER sem nada digitado dá o bipe agudo. */
static uint8_t pedir_palpite(void)
{
    uint8_t dezena = 0, unidade = 0, vazio = 1, t;

    display_especial('*');
    display_piscar(PISCA_ESPECIAL);
    for (;;) {
        t = esperar_tecla();
        if (t == TECLA_ENTER) {
            if (!vazio)
                break;
            tocar_nota('h');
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
            tocar_nota('c');
        } else {
            tocar_nota('h');
        }
    }
    return dezena * 10 + unidade;
}

/* ---------------------------------------------------------------- */
/*
 * Número do meio: 10 perguntas com o número de baixo e o de cima; a
 * resposta é o do meio. Na ROM os três saem de uma base e de um passo
 * (base, base + passo, base + 2 x passo), então o meio é sempre exato.
 * Três tentativas; os pontos são como nas contas. Depois de cada
 * pergunta a resposta certa aparece entre os dois números.
 */

static void meio_iniciar(void)
{
    uint8_t q, t, baixo, passo, meio, pontos = 100, perfeito = 1;

    tocar(MUSICA_ATIVIDADE);
    for (q = 0; q < PERGUNTAS; ++q) {
        baixo = sortear(51);            /* 0..50 */
        passo = 1 + sortear(24);        /* o de cima vai até 98 */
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
            esperar(2);
        }

        display_especial('~');
        display_especial2('=');
        dois_digitos(meio, 4);
        esperar(20);
        display_limpar();
        esperar(3);
        pontos -= penalidade(t, 0);
    }
    placar_final(pontos, perfeito, NADA_A_REVELAR);
}

/* ---------------------------------------------------------------- */
/*
 * Adivinhe o número: um número só, de 0 a 99, entre 00 e 99. Cada
 * palpite errado custa 10 pontos e vira o novo limite de baixo ou de
 * cima. Acertar termina o jogo; com 10 palpites errados também, e o
 * número aparece nos dígitos 3-4 junto com os pontos.
 */

static void adivinhe_iniciar(void)
{
    uint8_t segredo, chute, baixo = 0, alto = 99, palpites = PALPITES;
    uint8_t pontos = 100, perfeito = 1;

    tocar(MUSICA_ATIVIDADE);
    segredo = sortear(100);
    for (;;) {
        mostrar_limites(baixo, alto);
        chute = pedir_palpite();
        if (chute == segredo) {
            tocar(MUSICA_CERTO);
            esperar(10);
            break;
        }
        perfeito = 0;
        pontos -= 10;
        tocar(MUSICA_ERRADO);
        if (--palpites == 0)
            placar_final(pontos, perfeito, segredo);
        if (chute < segredo)
            baixo = chute;
        else
            alto = chute;
        esperar(2);
    }
    placar_final(pontos, perfeito, NADA_A_REVELAR);
}

const Atividade ativ_numero_do_meio = { meio_iniciar, 0, 0 };
const Atividade ativ_adivinhe = { adivinhe_iniciar, 0, 0 };
