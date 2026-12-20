; Montagem de uma célula do display (24x32 pixels) no buffer _celula,
; que a parte de cada máquina copia depois para a tela (display_tela).
; Parâmetros nas variáveis globais de display.c:
;   _da_segs        segmentos acesos (desenhados cheios)
;   _da_fantasmas   segmentos que aparecem pontilhados quando apagados
;   _da_extra       tabela de formas extra da célula (0 = nenhuma)
;
; As tabelas de formas vêm de tools/gerar_display.py (display_dados.c):
; bit (2 bytes), linha inicial y0, número de linhas n, n x 3 bytes de
; pixels; um bit 0 termina a tabela. O segmento apagado só mostra os
; pixels do pontilhado ralo, escolhido por (linha da célula & 3).

SECTION code_user

PUBLIC _montar_celula

EXTERN _celula, _dd_digito
EXTERN _da_segs, _da_fantasmas, _da_extra

defc CEL_TOTAL = 96                 ; 32 linhas x 3 bytes

_montar_celula:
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
    ret z
    ; segue em desenhar_tabela, que volta com ret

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

SECTION rodata_user

padrao_aceso:     defb $FF, $FF, $FF, $FF
padrao_fantasma:  defb $88, $00, $22, $00   ; igual a PONTILHADO no gerador

SECTION bss_user

padrao:    defs 2                   ; padrao_aceso ou padrao_fantasma
