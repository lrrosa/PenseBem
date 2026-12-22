// Configuração do CRT do z88dk (biblioteca clássica, alvo +sms, cartucho).
//
// Mapa de memória:
//   0x0000-0x7FFF  cartucho de 32 KB: vetores, código e constantes; o
//                  cabeçalho "TMR SEGA" fica em 0x7FF0
//   0xC000-0xDFFF  RAM (8 KB): variáveis no começo, pilha no fim
//
// O CRT cuida da interrupção (0x38), que chama as rotinas da lista
// raster_procs, e do PAUSE (NMI em 0x66), que inverte pause_flag.

#pragma output CRT_ON_EXIT           = 0x10001  // nunca retorna: trava se sair

#pragma output CLIB_MALLOC_HEAP_SIZE = 0
#pragma output CLIB_STDIO_HEAP_SIZE  = 0
#pragma output CLIB_FOPEN_MAX        = -1
#pragma output CLIB_OPEN_MAX         = -1
