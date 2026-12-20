// Configuração do CRT do z88dk (biblioteca clássica, alvo +msx, cartucho).
//
// Mapa de memória:
//   0x0000-0x3FFF  BIOS (o relógio usa o gancho H.TIMI, ver relogio_asm.asm)
//   0x4000-0xBFFF  cartucho: código e constantes
//   0xC000-...     variáveis (16 KB de RAM bastam)
//   pilha          abaixo de HIMEM, onde a BIOS deixou

#pragma output CRT_ON_EXIT           = 0x10001  // nunca retorna: trava se sair

#pragma output CLIB_MALLOC_HEAP_SIZE = 0
#pragma output CLIB_STDIO_HEAP_SIZE  = 0
#pragma output CLIB_FOPEN_MAX        = -1
#pragma output CLIB_OPEN_MAX         = -1
