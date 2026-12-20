; Toca uma nota no canal A do PSG e espera a duração. Parâmetros nas
; variáveis globais de som.c:
;   _som_periodo   período do tom (12 bits)
;   _som_volume    0..15 (0 = pausa)
;   _som_voltas    voltas de 28 T-states do laço de espera
;
; O registro do PSG é escolhido e escrito com as interrupções desligadas:
; a interrupção da BIOS também mexe no PSG (lê os joysticks).

SECTION code_user

PUBLIC _som_tocar

EXTERN _som_periodo, _som_volume, _som_voltas

defc PSG_REGISTRO = 0xA0
defc PSG_ESCRITA  = 0xA1

; Registro 7: só o tom do canal A; porta A entrada, porta B saída (bits
; 6 e 7, que o MSX exige assim).
defc MIXER = 0xBE

_som_tocar:
    di
    xor a
    out (PSG_REGISTRO), a
    ld a, (_som_periodo)
    out (PSG_ESCRITA), a
    ld a, 1
    out (PSG_REGISTRO), a
    ld a, (_som_periodo + 1)
    out (PSG_ESCRITA), a
    ld a, 7
    out (PSG_REGISTRO), a
    ld a, MIXER
    out (PSG_ESCRITA), a
    ld a, 8
    out (PSG_REGISTRO), a
    ld a, (_som_volume)
    out (PSG_ESCRITA), a
    ei

    ld de, (_som_voltas)
    ld a, d
    or e
    jr z, silencio
espera:
    dec de                      ; 7
    ld a, d                     ; 5
    or e                        ; 5
    jp nz, espera               ; 11  -> 28 T-states, como a medida do quadro

silencio:
    di
    ld a, 8
    out (PSG_REGISTRO), a
    xor a
    out (PSG_ESCRITA), a
    ei
    ret
