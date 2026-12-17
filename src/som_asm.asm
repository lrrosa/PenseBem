; Laço do beeper. Parâmetros nas variáveis globais (definidas em som.c):
;   _som_atraso       iterações do laço de atraso por meia onda (k)
;   _som_meias_ondas  quantas meias ondas tocar
;   _som_xor          0x10 inverte o alto-falante; 0x00 = silêncio (pausa)
;
; Tempo por meia onda: 64 + 26*k T-states (código fora da RAM contendida).
; As interrupções continuam ligadas para o contador de tempo seguir andando.

SECTION code_user

PUBLIC _som_tocar

EXTERN _som_atraso, _som_meias_ondas, _som_xor

_som_tocar:
    ld de, (_som_meias_ondas)
    ld a, d
    or e
    ret z
    ld a, (_som_xor)
    ld h, a                 ; h = máscara de inversão
    xor a
    ld l, a                 ; l = valor na porta: borda preta, alto-falante 0

meia_onda:
    ld a, l                 ; 4
    xor h                   ; 4
    ld l, a                 ; 4
    out (0xfe), a           ; 11
    ld bc, (_som_atraso)    ; 20
atraso:
    dec bc                  ; 6
    ld a, b                 ; 4
    or c                    ; 4
    jr nz, atraso           ; 12 / 7
    dec de                  ; 6
    ld a, d                 ; 4
    or e                    ; 4
    jr nz, meia_onda        ; 12

    xor a
    out (0xfe), a           ; alto-falante desligado, borda preta
    ret
