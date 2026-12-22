; Cópia de uma célula do display (24x32 pixels, montada em _celula por
; display_asm.asm) para os ladrilhos dela. _da_vram é o endereço da
; primeira linha da célula na sua coluna da esquerda.
;
; Os ladrilhos de uma coluna são seguidos, então as 32 linhas dela também
; são: 4 bytes por linha, um por plano. O LED é a cor 1 e o fundo é a 0,
; então o primeiro plano leva os pixels e os outros três levam 0.

SECTION code_user

PUBLIC _copiar_celula

EXTERN _celula, _da_vram
EXTERN _vdp_endereco_escrita

defc CEL_ALT   = 32
defc COLUNA    = 160                ; bytes de 5 ladrilhos
defc VDP_DADOS = 0xBE

_copiar_celula:
    ld hl, (_da_vram)
    ld de, _celula
    ld c, 3                     ; colunas de 8 pixels
coluna:
    push de
    call _vdp_endereco_escrita  ; preserva hl, de, bc
    ld b, CEL_ALT
linha:
    ld a, (de)                  ; 7
    out (VDP_DADOS), a          ; 11
    inc de                      ; 6
    inc de                      ; 6
    inc de                      ; 6  (3 bytes por linha na célula)
    xor a                       ; 4
    out (VDP_DADOS), a          ; 11 -> 33 entre dois OUT
    jr $+2                      ; 12
    inc iy                      ; 10 (só para esperar)
    out (VDP_DADOS), a          ; 11 -> 33
    jr $+2                      ; 12
    dec iy                      ; 10
    out (VDP_DADOS), a          ; 11 -> 33
    djnz linha                  ; 13 -> 31 até o próximo OUT
    pop de
    inc de                      ; próxima coluna da célula
    ld a, l
    add a, COLUNA
    ld l, a
    jr nc, sem_vai_um
    inc h
sem_vai_um:
    dec c
    jr nz, coluna
    ret
