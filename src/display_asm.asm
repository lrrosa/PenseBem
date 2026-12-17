; Desenho de uma célula do display (24x32 pixels). Parâmetros e tabelas
; nas variáveis globais de display.c:
;   _da_segs        segmentos acesos (desenhados cheios)
;   _da_fantasmas   segmentos que aparecem pontilhados quando apagados
;   _da_tela        endereço na tela do canto superior esquerdo da célula
;   _forma_pronta   _da_nformas formas de 5 bytes: bit (2), linhas (2), n (1)
;   linha de máscara de 6 bytes: destino (2), pontos (1), pixels (3)
;
; Em C (sccz80) isto levava ~135.000 T-states por célula; aqui, alguns mil.

SECTION code_user

PUBLIC _desenhar_asm

EXTERN _celula, _forma_pronta, _da_nformas
EXTERN _da_segs, _da_fantasmas, _da_tela

defc CEL_ALT   = 32
defc CEL_TOTAL = 96                 ; 32 linhas x 3 bytes

_desenhar_asm:
    ; limpa o buffer da célula
    ld hl, _celula
    ld de, _celula + 1
    ld bc, CEL_TOTAL - 1
    ld (hl), 0
    ldir

    ld hl, _forma_pronta
    ld a, (_da_nformas)
    or a
    jr z, copiar
    ld b, a

proxima_forma:
    push bc
    ld e, (hl)
    inc hl
    ld d, (hl)                      ; de = bit do segmento
    inc hl
    ld a, (_da_segs)
    and e
    jr nz, acesa
    ld a, (_da_segs + 1)
    and d
    jr nz, acesa
    ld a, (_da_fantasmas)
    and e
    jr nz, fantasma
    ld a, (_da_fantasmas + 1)
    and d
    jr nz, fantasma
    inc hl                          ; não aparece: pula linhas e n
    inc hl
    inc hl
    jr fim_forma

acesa:
    ld e, (hl)
    inc hl
    ld d, (hl)                      ; de = primeira linha de máscara
    inc hl
    ld a, (hl)                      ; a = número de linhas
    inc hl
    push hl                         ; hl = próxima forma
    ex de, hl
    or a
    jr z, fim_acesa
    ld b, a
linha_acesa:
    ld e, (hl)
    inc hl
    ld d, (hl)                      ; de = destino no buffer
    inc hl
    inc hl                          ; pula o pontilhado
    ld a, (de)
    or (hl)
    ld (de), a
    inc hl
    inc de
    ld a, (de)
    or (hl)
    ld (de), a
    inc hl
    inc de
    ld a, (de)
    or (hl)
    ld (de), a
    inc hl
    djnz linha_acesa
fim_acesa:
    pop hl
    jr fim_forma

fantasma:
    ld e, (hl)
    inc hl
    ld d, (hl)
    inc hl
    ld a, (hl)
    inc hl
    push hl
    ex de, hl
    or a
    jr z, fim_fantasma
    ld b, a
linha_fantasma:
    ld e, (hl)
    inc hl
    ld d, (hl)                      ; de = destino no buffer
    inc hl
    ld c, (hl)                      ; c = pontilhado da linha
    inc hl
    ld a, (hl)
    and c
    ex de, hl
    or (hl)
    ld (hl), a
    inc hl
    ex de, hl
    inc hl
    ld a, (hl)
    and c
    ex de, hl
    or (hl)
    ld (hl), a
    inc hl
    ex de, hl
    inc hl
    ld a, (hl)
    and c
    ex de, hl
    or (hl)
    ld (hl), a
    ex de, hl
    inc hl
    djnz linha_fantasma
fim_fantasma:
    pop hl

fim_forma:
    pop bc
    djnz proxima_forma

copiar:
    ; copia as 32 linhas do buffer para a tela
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
