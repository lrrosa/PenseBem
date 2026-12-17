#ifndef TECLADO_TELA_H
#define TECLADO_TELA_H

#include <stdint.h>

/*
 * Teclado do Pense Bem desenhado na tela (linhas de caracteres 8..23).
 * O desenho vem pronto de tools/gerar_teclado.py (teclado_tela_dados.c).
 */

/* Desenha a placa com as teclas e a ajuda. */
void teclado_tela_desenhar(void);

/* Mostra a tecla apertada agora (TECLA_NENHUMA = nenhuma): ela fica com
 * as cores invertidas e, se for amarela, o nome completo aparece na
 * linha de status. Chamada a cada quadro; só redesenha quando muda. */
void teclado_tela_mostrar(uint8_t tecla);

#endif
