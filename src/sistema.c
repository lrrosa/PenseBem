/*
 * Atividades do sistema: desligado, boas-vindas e diagnóstico.
 * Seguem Standby, Welcome e Diagnostico do simulador JS.
 */

#include <string.h>
#include "comum.h"
#include "display.h"
#include "nucleo.h"
#include "som.h"
#include "teclado.h"

/* Atividade de cada tecla amarela (NULL = ainda não existe). */
static const Atividade *const atividade_da_tecla[10] = {
    &ativ_adicao, &ativ_subtracao, &ativ_multiplicacao, &ativ_divisao,
    &ativ_aritmetica, &ativ_operacao, &ativ_siga_me, &ativ_memoria_tons,
    0, 0
};

/* ---------------------------------------------------------------- */
/* Desligado: display escuro; só LIGA funciona (tratado no núcleo). */

static void desligado_iniciar(void)
{
    display_ligar(0);
}

const Atividade ativ_desligado = { desligado_iniciar, 0, 0 };

/* ---------------------------------------------------------------- */
/* Boas-vindas: '*' piscando; escolhe a atividade; 1-9 tocam notas. */

static void boas_vindas_aguardar(void)
{
    display_especial('*');
    display_piscar(PISCA_ESPECIAL);
}

static void boas_vindas_iniciar(void)
{
    tocar(MUSICA_BOAS_VINDAS);
    boas_vindas_aguardar();
}

static void boas_vindas_tecla(uint8_t t)
{
    if (t >= TECLA_1 && t <= TECLA_9) {
        display_limpar();
        display_caractere(7, '0' + TECLA_DIGITO(t));
        tocar_nota(nota_do_digito[TECLA_DIGITO(t)]);
        display_limpar();
        boas_vindas_aguardar();
    } else if (t == TECLA_LIVRO) {
        nucleo_trocar(&ativ_livro);
    } else if (t >= TECLA_ADICAO && atividade_da_tecla[t - TECLA_ADICAO]) {
        nucleo_trocar(atividade_da_tecla[t - TECLA_ADICAO]);
    } else {
        /* Atividades ainda não implementadas e demais teclas. */
        tocar_nota('c');
    }
}

const Atividade ativ_boas_vindas = {
    boas_vindas_iniciar, boas_vindas_tecla, ATIV_TODAS_TECLAS
};

/* Fim de jogo: na ROM, as atividades voltam ao laço de escolha das
 * boas-vindas sem tocar a música; depois de um placar ele continua no
 * display até a próxima tecla. */
static void escolha_iniciar(void)
{
}

const Atividade ativ_escolha = {
    escolha_iniciar, boas_vindas_tecla,
    ATIV_TODAS_TECLAS | ATIV_MANTEM_DISPLAY
};

const Atividade ativ_aguardando = {
    boas_vindas_aguardar, boas_vindas_tecla, ATIV_TODAS_TECLAS
};

/* ---------------------------------------------------------------- */
/* Diagnóstico: varre segmentos e notas; depois mostra o código das
 * teclas. Entra segurando LIGA por 2 segundos. */

static const char simbolos_diag[9] = { '+', '-', 'x', '%', '*', '#', '~', ' ', ' ' };
static const char notas_diag[9] = { 'c', 'd', 'e', 'f', 'g', 'a', 'b', 'C', 'D' };

static void diagnostico_iniciar(void)
{
    static char linha[DISPLAY_DIGITOS + 1];
    uint8_t i;

    display_texto("8888888", 7);
    display_especial('#');
    display_especial2('=');
    esperar(6);

    for (i = 0; i < 9; ++i) {
        memset(linha, '1' + i, DISPLAY_DIGITOS);
        linha[DISPLAY_DIGITOS] = 0;
        display_texto(linha, 7);
        display_especial(simbolos_diag[i]);
        tocar_nota(notas_diag[i]);
        esperar(1);
    }

    display_limpar();
    display_especial('*');
    display_especial2('-');
}

static void diagnostico_tecla(uint8_t t)
{
    display_limpar();
    display_especial('#');
    display_numero(t, 7);
    tocar_nota('c');
}

const Atividade ativ_diagnostico = {
    diagnostico_iniciar, diagnostico_tecla, ATIV_TODAS_TECLAS
};
