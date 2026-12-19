/*
 * LIVRO: perguntas dos livros do Pense Bem, como Livro no simulador JS.
 *
 * O código tem 3 algarismos, BBS: BB = livro (01..99), S = seção (1..6).
 * As seções 1..5 são as perguntas 1-30, 31-60, ..., 121-150; a seção 6
 * é a revisão, com uma pergunta sorteada de cada página de 5 (como o
 * aparelho real faz; ver testes/pensebem_respostas.py). Para cada
 * pergunta: 'L' some, o número aparece nos dígitos 1-3 e os quatro '_'
 * nos dígitos 4-7 são as respostas A, B, C e D. Três tentativas por
 * pergunta; começa com 90 pontos e perde 1 por tentativa errada, mas
 * um jogo sem nenhum erro vale 100 (como na ROM). Depois do placar, o
 * aparelho volta à escolha de atividade.
 */

#include "comum.h"
#include "display.h"
#include "nucleo.h"
#include "som.h"
#include "teclado.h"

#define PERGUNTAS   30
#define TENTATIVAS  3

static uint8_t livro;
static uint8_t secao;
static uint8_t perfeito;            /* nenhuma tentativa errada */

/*
 * A resposta certa da pergunta q (1..150) do livro. Fórmula do
 * simulador JS; dá o mesmo que a tabela de 150 x 99 reconstruída do
 * aparelho (testes/pensebem_respostas.py) em todas as perguntas.
 */
static char resposta_certa(uint8_t q)
{
    uint16_t sec = (uint16_t)(q - 1) / 30 + 1;
    uint16_t mult = (uint16_t)q > 30 * sec - 15 ? sec + 1 : sec;
    uint16_t r = (2 * mult - 1) * (((uint16_t)q + livro) % 100);

    return "CDDBAADCBDAADCBB"[(r % 100) % 16];
}

/* Número da k-ésima pergunta (0..29) da seção escolhida. */
static uint8_t numero_da_pergunta(uint8_t k)
{
    if (secao == 6)
        return 5 * k + 1 + sortear(5);
    return (secao - 1) * 30 + k + 1;
}

static void mostrar_pergunta(uint8_t q)
{
    uint8_t pos;

    display_limpar();
    esperar(3);
    display_numero(q, 3);
    for (pos = 4; pos <= 7; ++pos)
        display_caractere(pos, '_');
}

/* Só o '_' da resposta 'letra' (A..D), piscando ou não. */
static void marcar(uint8_t q, char letra, uint8_t piscando)
{
    uint8_t pos = 4 + (letra - 'A');

    display_limpar();
    display_numero(q, 3);
    display_caractere(pos, '_');
    if (piscando)
        display_piscar((uint16_t)1 << (pos - 1));
}

static void escolher_livro(void)
{
    uint16_t codigo;

    for (;;) {
        display_caractere(1, 'L');
        codigo = pedir_numero(7, 3);
        livro = codigo / 10;
        secao = codigo % 10;
        display_limpar();
        if (livro >= 1 && secao >= 1 && secao <= 6)
            break;
        tocar(MUSICA_ERRADO);
    }
    tocar(MUSICA_CERTO);
}

static uint8_t responder(void)
{
    uint8_t k, q, t, tentativas;
    uint8_t pontos = 90;
    char certa, letra;

    perfeito = 1;

    for (k = 0; k < PERGUNTAS; ++k) {
        q = numero_da_pergunta(k);
        certa = resposta_certa(q);
        tentativas = 0;
        mostrar_pergunta(q);

        for (;;) {
            t = esperar_tecla();
            if (t < TECLA_A || t > TECLA_D) {
                tocar_nota('c');
                continue;
            }
            letra = 'A' + (t - TECLA_A);
            if (letra == certa) {
                marcar(q, certa, 1);
                tocar(MUSICA_CERTO);
                esperar(10);
                break;
            }
            perfeito = 0;
            if (++tentativas >= TENTATIVAS) {
                marcar(q, certa, 1);
                tocar(MUSICA_FALHOU);
                esperar(20);
                break;
            }
            display_limpar();
            esperar(3);
            marcar(q, letra, 0);
            tocar(MUSICA_ERRADO);
            esperar(10);
            mostrar_pergunta(q);
        }
        pontos -= penalidade(tentativas, 1);
    }
    return pontos;
}

static void livro_iniciar(void)
{
    uint8_t pontos;

    tocar(MUSICA_ATIVIDADE);
    escolher_livro();
    pontos = responder();           /* antes de ler 'perfeito' */
    placar_final(pontos, perfeito, NADA_A_REVELAR);
}

const Atividade ativ_livro = { livro_iniciar, 0, 0 };
