; setjmp/longjmp para o MSX (usados por nucleo.c), iguais aos da
; biblioteca clássica do z88dk (libsrc/setjmp/c, para Z80).
;
; Na biblioteca eles ficam na seção code_setjmp, que o CRT clássico do
; MSX não posiciona: o ligador as punha no endereço 0, e o setjmp() caía
; na BIOS (no ENASLT, em 0x0024, que trocava o slot da RAM). Definidas
; aqui, em code_user, elas substituem as da biblioteca.
;
; jmp_buf (setjmp.h): iy, ix, sp, pc.

SECTION code_user

PUBLIC l_setjmp, _l_setjmp
PUBLIC l_longjmp, _l_longjmp

; int l_setjmp(jmp_buf *env)
l_setjmp:
_l_setjmp:
    pop bc                      ; bc = endereço de retorno
    pop hl                      ; hl = env
    push hl
    push bc

    push iy
    pop de
    ld (hl), e
    inc hl
    ld (hl), d
    inc hl
    push ix
    pop de
    ld (hl), e
    inc hl
    ld (hl), d
    inc hl

    ex de, hl
    ld hl, 2
    add hl, sp                  ; sp de quem chamou (sem o retorno)
    ex de, hl
    ld (hl), e
    inc hl
    ld (hl), d
    inc hl
    ld (hl), c                  ; pc
    inc hl
    ld (hl), b
    ld hl, 0
    and a
    ret

; void l_longjmp(jmp_buf *env, int val) __stdc
l_longjmp:
_l_longjmp:
    pop de
    pop hl                      ; hl = env
    pop bc                      ; bc = val
    ld a, b
    or c
    jr nz, valor_ok
    inc c                       ; setjmp não pode voltar 0
valor_ok:
    ld e, (hl)
    inc hl
    ld d, (hl)
    inc hl
    push de
    pop iy
    ld e, (hl)
    inc hl
    ld d, (hl)
    inc hl
    push de
    pop ix

    ld e, (hl)
    inc hl
    ld d, (hl)                  ; de = sp
    inc hl
    ld a, (hl)
    inc hl
    ld h, (hl)
    ld l, a                     ; hl = pc
    ex de, hl
    ld sp, hl
    push de                     ; endereço de retorno
    ld l, c
    ld h, b                     ; hl = val
    ret
