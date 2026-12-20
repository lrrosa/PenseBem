// Configuração do CRT do z88dk (newlib, alvo +zx).
//
// Mapa de memória:
//   0x8000-0x8100  tabela de vetores IM2 (257 bytes 0x81)
//   0x8181-0x8183  JP para a rotina de interrupção
//   0x8184-...     código e dados do programa
// Tudo acima de 0x8000 fica fora da RAM contendida, o que
// mantém estáveis o tempo do beeper e da interrupção.

#pragma output CRT_ORG_CODE          = 0x8184
#pragma output REGISTER_SP           = 0x0000   // pilha no topo da RAM

#pragma output CRT_ENABLE_CLOSE      = 0
#pragma output CRT_ENABLE_EIDI       = 0x01     // DI na partida; main() liga a IM2
#pragma output CRT_ON_EXIT           = 0x10001  // nunca retorna: trava se sair

#pragma output CLIB_MALLOC_HEAP_SIZE = 0
#pragma output CLIB_STDIO_HEAP_SIZE  = 0
#pragma output CLIB_FOPEN_MAX        = -1
#pragma output CLIB_OPEN_MAX         = -1
