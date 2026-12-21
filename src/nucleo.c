#include <intrinsic.h>
#include <setjmp.h>
#include "display.h"
#include "nucleo.h"
#include "relogio.h"
#include "som.h"
#include "sobre.h"
#include "teclado.h"
#include "teclado_tela.h"

/* Segurar LIGA por 2 s entra no diagnóstico (como no simulador). */
#define DECIMOS_DIAGNOSTICO 20

static jmp_buf reinicio;
static const Atividade *proxima;
static const Atividade *atual;

static uint8_t tecla_anterior;   /* para detectar a borda do aperto */
static uint8_t tecla_nova;       /* aperto ainda não entregue */
static uint8_t liga_segurando;
static uint8_t liga_inicio;

void nucleo_trocar(const Atividade *a)
{
    proxima = a;
    longjmp(reinicio, 1);
}

void nucleo_servico(void)
{
    uint8_t t;

    display_atualizar();

    t = teclado_ler();
    if (t == TECLA_SOBRE) {
        sobre_mostrar();            /* volta com as teclas soltas */
        t = TECLA_NENHUMA;
    }
    teclado_tela_mostrar(t);
    if (t != tecla_anterior) {
        /* DESL é CAPS+SPACE: soltar o CAPS antes do SPACE não pode
         * virar um LIGA. */
        if (t == TECLA_LIGA && tecla_anterior == TECLA_DESL)
            t = TECLA_DESL;
        tecla_anterior = t;
        liga_segurando = 0;
        if (t == TECLA_DESL) {
            if (atual != &ativ_desligado)
                nucleo_trocar(&ativ_desligado);
            return;
        }
        if (t == TECLA_LIGA) {
            liga_segurando = 1;
            liga_inicio = relogio_ticks;
            nucleo_trocar(&ativ_boas_vindas);
        }
        if (t != TECLA_NENHUMA)
            tecla_nova = t;
    } else if (liga_segurando &&
               (uint8_t)(relogio_ticks - liga_inicio) >= DECIMOS_DIAGNOSTICO) {
        liga_segurando = 0;
        nucleo_trocar(&ativ_diagnostico);
    }
}

/* Descarta (com o bipe agudo) as teclas de atividade fora das
 * boas-vindas: não se troca de atividade direto, como no aparelho. */
static uint8_t tecla_permitida(uint8_t t)
{
    if ((t >= TECLA_ADICAO || t == TECLA_LIVRO) &&
        !(atual->opcoes & ATIV_TODAS_TECLAS)) {
        tocar_nota('h');
        return TECLA_NENHUMA;
    }
    return t;
}

uint8_t ler_tecla(void)
{
    uint8_t t;

    display_escurecer(0);
    intrinsic_halt();
    nucleo_servico();
    t = tecla_nova;
    tecla_nova = TECLA_NENHUMA;
    return t ? tecla_permitida(t) : TECLA_NENHUMA;
}

uint8_t esperar_tecla(void)
{
    uint8_t t;

    while (!(t = ler_tecla()))
        ;
    return t;
}

void esperar(uint8_t decimos)
{
    uint8_t inicio;

    display_escurecer(0);
    inicio = relogio_ticks;
    while ((uint8_t)(relogio_ticks - inicio) < decimos) {
        intrinsic_halt();
        nucleo_servico();
    }
    tecla_nova = TECLA_NENHUMA;
}

void tocar_nota_acesa(char nota)
{
    som_nota(nota);
    nucleo_servico();
    tecla_nova = TECLA_NENHUMA;
}

void tocar_nota(char nota)
{
    display_escurecer(1);
    tocar_nota_acesa(nota);
}

void tocar(const char *musica)
{
    while (*musica)
        tocar_nota(*musica++);
}

void nucleo_executar(const Atividade *primeira)
{
    uint8_t t;

    proxima = primeira;
    setjmp(reinicio);

    /* Daqui em diante só variáveis estáticas: o longjmp volta para cá. */
    atual = proxima;
    tecla_nova = TECLA_NENHUMA;
    relogio_zerar();
    display_ligar(1);
    if (!(atual->opcoes & ATIV_MANTEM_DISPLAY))
        display_limpar();
    atual->iniciar();

    for (;;) {
        if (!atual->tecla) {
            esperar(1);             /* ignora o teclado (desligado) */
            continue;
        }
        t = ler_tecla();
        if (t != TECLA_NENHUMA)
            atual->tecla(t);
    }
}
