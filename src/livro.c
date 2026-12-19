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
 *
 * A sequência de cada resposta segue a ROM (rotina 0E0, de 1A4 a 1D4),
 * não o simulador, que apaga o display e espera mais e por isso perdia
 * a tecla apertada logo depois de um erro: os quatro '_' piscam
 * enquanto o aparelho espera a resposta; a tecla deixa só o '_'
 * escolhido, aceso, e depois de uma pausa vem a música. No erro, a
 * música de erro e de volta os quatro '_'; na terceira, a música de
 * falha e então o '_' certo com tudo piscando.
 */

#include "comum.h"
#include "display.h"
#include "nucleo.h"
#include "som.h"
#include "teclado.h"

#define PERGUNTAS   30
#define TENTATIVAS  3

/*
 * As pausas PAUSE_20 e PAUSE_60 da ROM, em décimos. São laços de 32 e
 * 96 x 255 DJNZ, mas a interrupção do display toma ~88% do Z8 (uma
 * pausa de 255 DJNZ por dígito, rearmada 256 us depois); com o Z8 a
 * 1,5 MHz isso dá ~0,5 s e ~1,5 s. A mesma conta dá o piscar de
 * 300 ms apagado / 700 ms aceso do simulador.
 */
#define PAUSA_20    5
#define PAUSA_60    15

/* Os quatro '_' das respostas (dígitos 4-7) em display_piscar(). */
#define PISCA_RESPOSTAS 0x0078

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

/* O número e os quatro '_' piscando: o aparelho espera a resposta. */
static void mostrar_pergunta(uint8_t q)
{
    uint8_t pos;

    display_limpar();
    display_numero(q, 3);
    for (pos = 4; pos <= 7; ++pos)
        display_caractere(pos, '_');
    display_piscar(PISCA_RESPOSTAS);
}

/* O número e só o '_' da resposta 'letra' (A..D), aceso. */
static void marcar(uint8_t q, char letra)
{
    display_limpar();
    display_numero(q, 3);
    display_caractere(4 + (letra - 'A'), '_');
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
                tocar_nota('h');            /* como na ROM */
                continue;
            }
            letra = 'A' + (t - TECLA_A);
            marcar(q, letra);
            esperar(PAUSA_20);
            if (letra == certa) {
                tocar(MUSICA_CERTO);
                break;
            }
            perfeito = 0;
            if (++tentativas >= TENTATIVAS) {
                tocar(MUSICA_FALHOU);
                marcar(q, certa);
                display_piscar(PISCA_TUDO);
                esperar(PAUSA_60);
                break;
            }
            tocar(MUSICA_ERRADO);
            mostrar_pergunta(q);
        }
        esperar(PAUSA_20);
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
