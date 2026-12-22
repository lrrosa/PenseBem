; setjmp/longjmp: o CRT clássico do Master System tem o mesmo problema do
; MSX (não posiciona a seção code_setjmp da biblioteca), então a mesma
; rotina serve.

    INCLUDE "src/msx/salto_asm.asm"
