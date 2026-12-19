; Desenho de uma célula do display (24x32 pixels). Parâmetros nas
; variáveis globais de display.c:
;   _da_segs        segmentos acesos (desenhados cheios)
;   _da_fantasmas   segmentos que aparecem pontilhados quando apagados
;   _da_extra       tabela de formas extra da célula (0 = nenhuma)
;   _da_tela        endereço na tela do canto superior esquerdo da célula
;
; As tabelas de formas vêm de tools/gerar_display.py (display_dados.c):
; bit (2 bytes), linha inicial y0, número de linhas n, n x 3 bytes de
; pixels; um bit 0 termina a tabela. O segmento apagado só mostra os
; pixels do pontilhado ralo, escolhido por (linha da célula & 3).

SECTION code_user

PUBLIC _desenhar_asm

EXTERN _celula, _dd_digito
EXTERN _da_segs, _da_fantasmas, _da_extra, _da_tela

defc CEL_ALT   = 32
defc CEL_TOTAL = 96                 ; 32 linhas x 3 bytes

_desenhar_asm:
    ; limpa o buffer da célula
    ld hl, _celula
    ld de, _celula + 1
    ld bc, CEL_TOTAL - 1
    ld (hl), 0
    ldir

    ld hl, _dd_digito
    call desenhar_tabela
    ld hl, (_da_extra)
    ld a, h
    or l
    call nz, desenhar_tabela
    jr copiar

; hl = tabela de formas
desenhar_tabela:
    ld e, (hl)
    inc hl
    ld d, (hl)                      ; de = bit do segmento
    inc hl
    ld a, e
    or d
    ret z                           ; fim da tabela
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
    inc hl                          ; não aparece: pula y0, n e as linhas
    ld c, (hl)
    inc hl
    ld b, 0
    add hl, bc
    add hl, bc
    add hl, bc
    jr desenhar_tabela

acesa:
    ld de, padrao_aceso
    jr linhas

fantasma:
    ld de, padrao_fantasma

linhas:
    ld (padrao), de
    ld a, (hl)                      ; y0
    inc hl
    ld b, (hl)                      ; b = n
    inc hl
    push hl
    ld l, a                         ; de = _celula + 3 * y0
    ld h, 0
    ld e, l
    ld d, h
    add hl, hl
    add hl, de
    ld de, _celula
    add hl, de
    ex de, hl
    pop hl
    ex af, af'                      ; a' = linha atual (a interrupção salva a')
linha:
    ex af, af'
    push hl
    push af
    and 3                           ; c = padrão da linha (y & 3)
    ld hl, (padrao)
    add a, l
    ld l, a
    jr nc, padrao_ok
    inc h
padrao_ok:
    ld c, (hl)
    pop af
    inc a                           ; próxima linha
    pop hl
    ex af, af'
    ld a, (hl)
    and c
    ex de, hl
    or (hl)
    ld (hl), a
    ex de, hl
    inc hl
    inc de
    ld a, (hl)
    and c
    ex de, hl
    or (hl)
    ld (hl), a
    ex de, hl
    inc hl
    inc de
    ld a, (hl)
    and c
    ex de, hl
    or (hl)
    ld (hl), a
    ex de, hl
    inc hl
    inc de
    djnz linha
    jr desenhar_tabela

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

SECTION rodata_user

padrao_aceso:     defb $FF, $FF, $FF, $FF
padrao_fantasma:  defb $88, $00, $22, $00   ; igual a PONTILHADO no gerador

SECTION bss_user

padrao:    defs 2                   ; padrao_aceso ou padrao_fantasma
