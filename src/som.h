#ifndef SOM_H
#define SOM_H

/*
 * Notas do Pense Bem, com os mesmos nomes do simulador JS:
 *
 *   'c' 'd' 'e' 'f' 'g' 'a' 'b' 'C' 'D'   escala (teclas 1..9)
 *   'p'                                   pausa
 *   'h'                                   bipe agudo curto
 *   'x'                                   bipe de tecla inválida
 *
 * A altura e a duração vêm dos parâmetros da ROM original (afinação
 * "desafinada" do aparelho real).
 */
void som_nota(char nota);

/* Músicas do aparelho (tocar com tocar(), em nucleo.h). */
#define MUSICA_BOAS_VINDAS   "egage"
#define MUSICA_ATIVIDADE     "egage"   /* ao escolher uma atividade */
#define MUSICA_CERTO         "gCC"
#define MUSICA_ERRADO        "ecp"
#define MUSICA_FALHOU        "egecp"
#define MUSICA_NIVEL_0       "ceedc"
#define MUSICA_NIVEL_1       "cegge"
#define MUSICA_NIVEL_2       "efggC"
#define MUSICA_VENCEDOR      "gggeCCC"

#endif
