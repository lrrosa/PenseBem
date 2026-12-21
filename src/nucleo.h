#ifndef NUCLEO_H
#define NUCLEO_H

#include <stdint.h>

/*
 * Núcleo do Pense Bem: a atividade corrente, o laço principal e as
 * teclas globais (LIGA e DESL), como o objeto PB do simulador JS.
 *
 * As atividades são escritas em estilo sequencial: tocar() e esperar()
 * bloqueiam, mas continuam atendendo o piscar do display e as teclas
 * LIGA/DESL. Se uma delas for apertada, a atividade é interrompida na
 * hora (longjmp de volta ao laço principal) e a nova começa.
 */

#define ATIV_TODAS_TECLAS 0x01   /* recebe também as teclas de atividade */
#define ATIV_MANTEM_DISPLAY 0x02 /* começa sem limpar o display */

typedef struct {
    void (*iniciar)(void);          /* display já limpo e piscar zerado */
    void (*tecla)(uint8_t tecla);   /* NULL = ignora o teclado */
    uint8_t opcoes;
} Atividade;

/* Atividades do sistema (sistema.c). */
extern const Atividade ativ_desligado;
extern const Atividade ativ_boas_vindas;
extern const Atividade ativ_diagnostico;
/* Escolha de atividade depois de um jogo: como as boas-vindas, mas sem a
 * música; 'ativ_escolha' mantém o placar no display e 'ativ_aguardando'
 * mostra o '*' piscando. */
extern const Atividade ativ_escolha;
extern const Atividade ativ_aguardando;

/* Atividades do aparelho. */
extern const Atividade ativ_livro;              /* livro.c */
extern const Atividade ativ_adicao;             /* aritmetica.c */
extern const Atividade ativ_subtracao;
extern const Atividade ativ_multiplicacao;
extern const Atividade ativ_divisao;
extern const Atividade ativ_aritmetica;
extern const Atividade ativ_operacao;
extern const Atividade ativ_siga_me;            /* tons.c */
extern const Atividade ativ_memoria_tons;
extern const Atividade ativ_numero_do_meio;     /* numeros.c */
extern const Atividade ativ_adivinhe;

/* Roda para sempre, começando pela atividade dada. */
void nucleo_executar(const Atividade *primeira);

/* Troca de atividade agora (não retorna). */
void nucleo_trocar(const Atividade *a);

/* Espera 'decimos' passos de 100 ms. Teclas comuns são descartadas. */
void esperar(uint8_t decimos);

/*
 * Para atividades escritas em sequência (iniciar() que nunca retorna):
 * ler_tecla() espera o próximo quadro e devolve a tecla apertada nele,
 * ou TECLA_NENHUMA; esperar_tecla() espera até haver uma. Fora das
 * atividades com ATIV_TODAS_TECLAS, as teclas de atividade (amarelas e
 * LIVRO) dão o bipe agudo e não são devolvidas.
 */
uint8_t ler_tecla(void);
uint8_t esperar_tecla(void);

/*
 * Toca uma música (notas de som.h) ou uma só nota, com o display
 * apagado: na ROM (rotina 61F) a nota toca com as interrupções
 * desligadas, e é a interrupção que acende os dígitos. O display volta
 * na próxima espera (esperar(), ler_tecla() ou esperar_tecla()), então o
 * que se escreve nele depois da nota já aparece pronto.
 */
void tocar(const char *musica);
void tocar_nota(char nota);

/* Uma nota sem apagar o display: o clique dos algarismos das respostas
 * (na ROM ele sai pela própria interrupção) e o diagnóstico. */
void tocar_nota_acesa(char nota);

/* Atende o piscar e as teclas globais; chamado por esperar() e tocar(). */
void nucleo_servico(void);

#endif
