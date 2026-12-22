; Toca uma nota no canal 0 do PSG e espera a duração. Parâmetros nas
; variáveis globais de som.c:
;   _som_periodo   período do tom (10 bits)
;   _som_volume    0..15 (0 = pausa)
;   _som_voltas    voltas de 28 T-states do laço de espera

SECTION code_user

PUBLIC _som_tocar, _som_silenciar

EXTERN _som_periodo, _som_volume, _som_voltas
EXTERN _cursor_livre

defc PSG = 0x7F

; Primeiro byte de cada comando: 1 cc t dddd (canal, 1 = volume, dados). O
; volume é uma atenuação: 0 = máximo, 15 = mudo.
defc TOM_0    = 0x80
defc VOLUME_0 = 0x90

_som_tocar:
    ld hl, (_som_periodo)
    ld a, l
    and 0x0F                    ; 4 bits de baixo
    or TOM_0
    out (PSG), a
    add hl, hl                  ; h = os 6 de cima
    add hl, hl
    add hl, hl
    add hl, hl
    ld a, h
    out (PSG), a
    ld a, (_som_volume)
    xor 0x0F                    ; volume -> atenuação
    or VOLUME_0
    out (PSG), a

    ; Ninguém usa o VDP até o fim da nota: a interrupção pode mover o
    ; cursor na tela.
    ld a, 1
    ld (_cursor_livre), a
    ld de, (_som_voltas)
    ld a, d
    or e
    jr z, silencio
espera:
    dec de                      ; 6
    ld a, d                     ; 4
    or e                        ; 4
    nop                         ; 4
    jp nz, espera               ; 10  -> 28 T-states, como a medida do quadro

silencio:
    xor a
    ld (_cursor_livre), a
    ld a, VOLUME_0 + 15
    out (PSG), a
    ret

; void som_silenciar(void): os quatro canais, ao ligar
_som_silenciar:
    ld a, VOLUME_0 + 15
canal:
    out (PSG), a
    add a, 0x20
    jr nc, canal
    ret
