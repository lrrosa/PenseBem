; Interrupção do relógio no MSX, pendurada no gancho H.TIMI, que a BIOS
; chama a cada quadro com todos os registradores salvos e A = status do
; VDP (A precisa voltar igual). O gancho anterior (por exemplo, o do
; drive de disco) continua sendo chamado depois.
;
; Também a medida da duração de um quadro, em voltas de 28 T-states.

SECTION code_user

PUBLIC _relogio_instalar, _relogio_medir
PUBLIC _relogio_sub

EXTERN _relogio_quadros, _relogio_ticks, _relogio_decimo
EXTERN _relogio_quadros_por_tick

defc H_TIMI = 0xFD9F

_relogio_instalar:
    di
    ld hl, H_TIMI               ; guarda o gancho anterior
    ld de, gancho_anterior
    ld bc, 5
    ldir
    ld a, 0xC3                  ; JP rotina
    ld (H_TIMI), a
    ld hl, rotina
    ld (H_TIMI + 1), hl
    ei
    ret

rotina:
    push af
    ld hl, _relogio_quadros
    inc (hl)
    ld hl, _relogio_sub
    inc (hl)
    ld a, (_relogio_quadros_por_tick)
    dec a
    cp (hl)
    jr nc, fim                  ; sub <= quadros_por_tick - 1
    ld (hl), 0
    ld hl, _relogio_ticks
    inc (hl)
    ld hl, _relogio_decimo
    inc (hl)
    ld a, (hl)
    cp 10
    jr c, fim
    ld (hl), 0
fim:
    pop af
    jp gancho_anterior

; uint16_t relogio_medir(void)
_relogio_medir:
    ld hl, _relogio_quadros
    ld a, (hl)
sincroniza:
    cp (hl)
    jr z, sincroniza            ; espera o contador mudar (início de um quadro)

    ld a, (hl)
    ld de, 0
conta:
    inc de                      ; 7
    cp (hl)                     ; 8
    jr z, conta                 ; 13  -> 28 T-states por volta

    ex de, hl                   ; resultado em HL
    ret

SECTION bss_user

_relogio_sub:       defs 1
gancho_anterior:    defs 5
