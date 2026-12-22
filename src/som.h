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
 * "desafinada" do aparelho real). Cada máquina implementa som_nota()
 * (som.c em src/zx, src/msx e src/sms); a nota toca inteira antes de voltar.
 */
void som_nota(char nota);

/*
 * Parâmetros de cada nota no firmware original (Z8, tabela em 0x764 do
 * disassembly), como X(nome, p, n):
 *   p = atraso por meia onda  -> período = 20*p + 28 ciclos do Z8
 *   n = número de ondas completas
 * Com o Z8 a 1,5 MHz de clock interno (como no simulador JS), a
 * frequência é 1.500.000 / (20p + 28) Hz e a duração, n vezes o período.
 */
#define SOM_NOTAS(X)        \
    X('c', 0xEF, 0x4F)      \
    X('d', 0xD3, 0x4F)      \
    X('e', 0xBC, 0x55)      \
    X('f', 0xB0, 0x5F)      \
    X('g', 0x9D, 0x6A)      \
    X('a', 0x8B, 0x75)      \
    X('b', 0x7A, 0x80)      \
    X('C', 0x74, 0x8A)      \
    X('D', 0x66, 0x90)      \
    X('h', 0x5A, 0x30)      \
    X('x', 0x85, 0x8F)      \
    X('p', 0x8B, 0x70)      /* pausa: mesma conta, sem som */

/* Músicas do aparelho (tocar com tocar(), em nucleo.h). */
#define MUSICA_BOAS_VINDAS   "egage"
#define MUSICA_ATIVIDADE     "CgC"     /* ao escolher uma atividade (música 1 da ROM) */
#define MUSICA_CERTO         "gCC"
#define MUSICA_ERRADO        "ecp"
#define MUSICA_FALHOU        "egecp"
#define MUSICA_NIVEL_0       "ceedc"
#define MUSICA_NIVEL_1       "cegge"
#define MUSICA_NIVEL_2       "efggC"
#define MUSICA_VENCEDOR      "gggeCCC"

#endif
