; Cópia de uma célula do display (24x32 pixels, montada em _celula por
; display_asm.asm) para a VRAM do Screen 2. _da_vram é o endereço do
; byte da primeira linha da célula na sua coluna da esquerda.
;
; Na VRAM cada coluna de 8 pixels de uma linha de caracteres tem os 8
; bytes seguidos; então a cópia vai coluna por coluna, e ao passar de uma
; linha de caracteres para a seguinte o endereço salta 256 - 8.

SECTION code_user

PUBLIC _copiar_celula

EXTERN _celula, _da_vram
EXTERN _vdp_endereco_escrita

defc CEL_ALT   = 32
defc VDP_DADOS = 0x98

_copiar_celula:
    ld hl, (_da_vram)
    ld de, _celula
    ld c, 3                     ; colunas de 8 pixels
coluna:
    push hl
    push de
    push bc
    call _vdp_endereco_escrita
    ld b, CEL_ALT
linha:
    ld a, (de)                  ; 8
    out (VDP_DADOS), a          ; 12
    inc de                      ; 7
    inc de                      ; 7
    inc de                      ; 7  (3 bytes por linha na célula)
    inc hl                      ; 7
    ld a, l                     ; 5
    and 7                       ; 8
    jr nz, mesma                ; 13
    ld a, l                     ; próxima linha de caracteres
    sub 8
    ld l, a
    inc h
    call _vdp_endereco_escrita  ; preserva hl, de, bc
mesma:
    djnz linha                  ; 14
    pop bc
    pop de
    inc de                      ; próxima coluna da célula
    pop hl
    ld a, l
    add a, 8
    ld l, a
    dec c
    jr nz, coluna
    ret
