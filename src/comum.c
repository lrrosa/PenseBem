/*
 * Peças comuns às atividades: entrada de número, sorteio e pontuação.
 */

#include "comum.h"
#include "display.h"
#include "nucleo.h"
#include "relogio.h"
#include "som.h"
#include "teclado.h"

const char nota_do_digito[10] = { 'p', 'c', 'd', 'e', 'f', 'g', 'a', 'b', 'C', 'D' };

uint16_t pedir_numero(uint8_t pos, uint8_t digitos)
{
    char entrada[4];
    uint16_t valor;
    uint8_t i, t;
    uint8_t vazio = 1;

    for (i = 0; i < digitos; ++i)
        entrada[i] = ' ';
    entrada[digitos] = 0;

    display_limpar_faixa(pos - digitos + 1, pos);
    display_caractere(pos, '-');
    display_piscar((uint16_t)1 << (pos - 1));

    for (;;) {
        t = esperar_tecla();
        if (t == TECLA_ENTER) {
            if (!vazio)
                break;
            tocar_nota('h');
        } else if (TECLA_E_DIGITO(t)) {
            vazio = 0;
            for (i = 1; i < digitos; ++i)
                entrada[i - 1] = entrada[i];
            entrada[digitos - 1] = '0' + TECLA_DIGITO(t);
            display_parar_piscar(PISCA_TUDO);
            display_texto(entrada, pos);
            tocar_nota('c');
        } else {
            tocar_nota('h');
        }
    }

    valor = 0;
    for (i = 0; i < digitos; ++i)
        valor = valor * 10 + (entrada[i] == ' ' ? 0 : entrada[i] - '0');
    return valor;
}

/* Xorshift de 16 bits, misturado com o contador de quadros a cada
 * sorteio: como os sorteios vêm depois de teclas apertadas, o momento
 * do aperto varia a sequência. */
static uint16_t semente = 0xACE1;

uint8_t sortear(uint8_t n)
{
    semente ^= relogio_quadros;
    if (!semente)
        semente = 1;
    semente ^= semente << 7;
    semente ^= semente >> 9;
    semente ^= semente << 8;
    return (uint8_t)((semente >> 4) % n);
}

uint8_t penalidade(uint8_t tentativas, uint8_t livro)
{
    if (livro)
        return tentativas;
    return tentativas >= 3 ? 10 : tentativas * 4;
}

/*
 * Na ROM a pontuação é um byte BCD que começa em 90 (Livro) ou 0 (as
 * outras, isto é, 100 menos as penalidades, módulo 100); o "100" do jogo
 * perfeito é um caso à parte. O simulador JS começa todas em 90, desconta
 * 3 por tentativa e mostra 'E' com zero pontos: o 0x0E que ele leu como
 * 'E' é o '1' do 100 na tabela de caracteres da ROM.
 */
void placar_final(uint8_t pontos, uint8_t perfeito, uint8_t revelar)
{
    const char *musica;

    display_limpar();
    if (revelar != NADA_A_REVELAR) {
        display_caractere(3, '0' + revelar / 10);
        display_caractere(4, '0' + revelar % 10);
    }
    if (perfeito || pontos >= 75)
        musica = MUSICA_VENCEDOR;
    else if (pontos >= 50)
        musica = MUSICA_NIVEL_2;
    else if (pontos >= 25)
        musica = MUSICA_NIVEL_1;
    else
        musica = MUSICA_NIVEL_0;
    tocar(musica);
    display_numero(perfeito ? 100 : pontos, 7);
    nucleo_trocar(&ativ_escolha);
}
