; Cópia de uma célula do display (24x32 pixels, montada em _celula por
; display_asm.asm) para a tela do Spectrum, a partir do endereço _da_tela.

SECTION code_user

PUBLIC _copiar_celula

EXTERN _celula, _da_tela

defc CEL_ALT = 32

_copiar_celula:
    ld hl, (_da_tela)
    ld de, _celula
    ld b, CEL_ALT
linha_tela:
    ld a, (de)
    ld (hl), a
    inc de
    inc l
    ld a, (de)
    ld (hl), a
    inc de
    inc l
    ld a, (de)
    ld (hl), a
    inc de
    dec l
    dec l
    inc h                           ; uma linha de pixels abaixo
    ld a, h
    and 7
    jr nz, linha_ok
    ld a, l                         ; passou de uma linha de caracteres
    add a, 32
    ld l, a
    jr c, linha_ok                  ; passou de um terço da tela
    ld a, h
    sub 8
    ld h, a
linha_ok:
    djnz linha_tela
    ret
