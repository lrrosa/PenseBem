/*
 * Siga-me e Memória tons: as atividades de notas, como na ROM.
 *
 * Cada tecla numérica toca a nota impressa nela (0 = PAUSA, 1 = DÓ ...
 * 9 = RÉ agudo) e mostra o algarismo no dígito 7.
 */

#include "comum.h"
#include "display.h"
#include "nucleo.h"
#include "som.h"
#include "teclado.h"

/* Toca a nota do algarismo, com o display apagado, e só então o mostra
 * no dígito 7 (rotina 613 da ROM). */
static void tocar_digito(uint8_t d)
{
    tocar_nota(nota_do_digito[d]);
    display_limpar();
    display_caractere(7, '0' + d);
}

/* ---------------------------------------------------------------- */
/*
 * Siga-me (rotina 1DA da ROM): o aparelho toca uma sequência que cresce
 * uma nota por vez e o jogador repete. Cada tecla numérica toca na hora;
 * a errada toca, e depois vem a música de erro e a sequência de novo
 * desde o começo, sem limite de tentativas. O display apaga durante cada
 * nota, e o algarismo acende depois dela. Quem repete 15 notas ganha:
 * música de vencedor e volta à escolha de atividade. As notas são
 * sorteadas entre as teclas 1-9; as outras teclas dão o bipe agudo.
 */

#define SIGA_ME_NOTAS 15

static uint8_t sequencia[SIGA_ME_NOTAS];

/* PAUSE_20 e então cada nota depois de uma pausa de 16 x 255 DJNZ. */
static void tocar_sequencia(uint8_t n)
{
    uint8_t i;

    esperar(PAUSA_20);
    for (i = 0; i < n; ++i) {
        esperar(PAUSA_10);
        tocar_digito(sequencia[i]);
    }
}

/* O jogador repete as n notas; devolve 0 se errou alguma. */
static uint8_t repetir_sequencia(uint8_t n)
{
    uint8_t i, t;

    for (i = 0; i < n; ++i) {
        for (;;) {
            t = esperar_tecla();
            if (TECLA_E_DIGITO(t))
                break;
            tocar_nota('h');
        }

        tocar_digito(TECLA_DIGITO(t));
        if (TECLA_DIGITO(t) != sequencia[i]) {
            tocar(MUSICA_ERRADO);
            display_limpar();
            return 0;
        }
    }
    return 1;
}

static void siga_me_iniciar(void)
{
    uint8_t n;

    tocar(MUSICA_ATIVIDADE);
    for (n = 1; n <= SIGA_ME_NOTAS; ++n) {
        sequencia[n - 1] = 1 + sortear(9);
        do
            tocar_sequencia(n);
        while (!repetir_sequencia(n));
    }
    tocar(MUSICA_VENCEDOR);
    nucleo_trocar(&ativ_aguardando);
}

const Atividade ativ_siga_me = { siga_me_iniciar, 0, 0 };

/* ---------------------------------------------------------------- */
/*
 * Memória tons (rotina 232 da ROM): grava as notas tocadas (até 31; as
 * outras só tocam) e ENTER toca a gravação, com o display apagado. Depois
 * de tocar, a próxima nota começa uma gravação nova; ENTER de novo
 * repete a mesma. As outras teclas dão o bipe agudo.
 */

#define MEMORIA_NOTAS 31

static uint8_t gravacao[MEMORIA_NOTAS];

static void memoria_aguardar(void)
{
    display_limpar();
    display_caractere(7, '-');
    display_piscar((uint16_t)1 << 6);
}

static void memoria_tons_iniciar(void)
{
    uint8_t qtd = 0;
    uint8_t nova = 1;               /* a próxima nota começa outra gravação */
    uint8_t i, t, d;

    tocar(MUSICA_ATIVIDADE);
    memoria_aguardar();
    for (;;) {
        t = esperar_tecla();
        if (t == TECLA_ENTER) {
            if (!qtd)
                continue;
            for (i = 0; i < qtd; ++i)
                tocar_nota(nota_do_digito[gravacao[i]]);
            nova = 1;
            memoria_aguardar();
        } else if (TECLA_E_DIGITO(t)) {
            if (nova) {
                qtd = 0;
                nova = 0;
            }
            d = TECLA_DIGITO(t);
            tocar_digito(d);
            if (qtd < MEMORIA_NOTAS)
                gravacao[qtd++] = d;
        } else {
            tocar_nota('h');
        }
    }
}

const Atividade ativ_memoria_tons = { memoria_tons_iniciar, 0, 0 };
