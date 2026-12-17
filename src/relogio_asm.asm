; uint16_t relogio_medir(void)
;
; Espera uma interrupção e conta quantas voltas de 25 T-states cabem até
; a próxima. Serve para distinguir 50 Hz de 60 Hz. O código e a variável
; ficam acima de 0x8000, fora da RAM contendida, então a conta é exata.

SECTION code_user

PUBLIC _relogio_medir

EXTERN _relogio_quadros

_relogio_medir:
    ld hl, _relogio_quadros
    ld a, (hl)
sincroniza:
    cp (hl)
    jr z, sincroniza        ; espera o contador mudar (início de um quadro)

    ld a, (hl)
    ld de, 0
conta:
    inc de                  ; 6
    cp (hl)                 ; 7
    jr z, conta             ; 12  -> 25 T-states por volta

    ex de, hl               ; resultado em HL
    ret
