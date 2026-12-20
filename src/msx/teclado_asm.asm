; uint8_t teclado_linha(uint8_t linha) __z88dk_fastcall
;
; Lê uma linha da matriz de teclado do MSX e devolve as teclas apertadas
; com bit 1 (a PPI dá 0 para tecla apertada). Com as interrupções
; desligadas: a varredura da BIOS também escolhe linhas na porta 0xAA.

SECTION code_user

PUBLIC _teclado_linha

_teclado_linha:
    di
    in a, (0xAA)
    and 0xF0                    ; mantém os outros bits da porta C
    or l
    out (0xAA), a
    in a, (0xA9)
    ei
    cpl
    ld l, a
    ld h, 0
    ret
