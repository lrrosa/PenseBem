; Interrupção do relógio no Master System, e a medida da duração de um
; quadro, em voltas de 28 T-states.
;
; O CRT do z88dk atende a interrupção em 0x38: lê o status do VDP e chama
; as rotinas da lista raster_procs (que termina em 0), com af, hl, bc e de
; salvos. A do relógio é a única da lista e no fim passa para a do
; controle.

SECTION code_user

PUBLIC _relogio_instalar, _relogio_medir
PUBLIC _relogio_sub

EXTERN raster_procs
EXTERN _controle_interrupcao
EXTERN _relogio_quadros, _relogio_ticks, _relogio_decimo
EXTERN _relogio_quadros_por_tick

_relogio_instalar:
    ld hl, rotina
    di
    ld (raster_procs), hl
    ei
    ret

rotina:
    ld hl, _relogio_quadros
    inc (hl)
    ld hl, _relogio_sub
    inc (hl)
    ld a, (_relogio_quadros_por_tick)
    dec a
    cp (hl)
    jp nc, _controle_interrupcao    ; sub <= quadros_por_tick - 1
    ld (hl), 0
    ld hl, _relogio_ticks
    inc (hl)
    ld hl, _relogio_decimo
    inc (hl)
    ld a, (hl)
    cp 10
    jp c, _controle_interrupcao
    ld (hl), 0
    jp _controle_interrupcao

; uint16_t relogio_medir(void)
_relogio_medir:
    ld hl, _relogio_quadros
    ld a, (hl)
sincroniza:
    cp (hl)
    jr z, sincroniza            ; espera o contador mudar (início de um quadro)

    ld a, (hl)
    ld de, 0
    call conta
    ex de, hl                   ; resultado em HL
    ret

conta:
    inc de                      ; 6
    cp (hl)                     ; 7
    ret nz                      ; 5
    jp conta                    ; 10  -> 28 T-states por volta

SECTION bss_user

_relogio_sub:       defs 1
