; Leitura do controle na interrupção de quadro e desenho do cursor. Ver
; controle.h.
;
; Porta 0xDC, controle 1 (0 = apertado): bits 0 a 3 = cima, baixo,
; esquerda, direita; 4 = botão 1; 5 = botão 2.

SECTION code_user

PUBLIC _controle_interrupcao
PUBLIC _cursor_desenhar, _cursor_esconder
PUBLIC _controle_tecla, _controle_cursor, _cursor_livre

EXTERN _controle_vizinhos, _tt_cursor
EXTERN _vdp_endereco_escrita

defc CONTROLE_1  = 0xDC
defc BOTAO_1     = 0x10
defc BOTAO_2     = 0x20
defc TECLA_ENTER = 5

defc ATRASO = 15                    ; quadros até o cursor repetir
defc REPETE = 6                     ; e entre as repetições

defc VDP_DADOS  = 0xBE
defc SPRITES_Y  = 0x3F00
defc SPRITES_X  = 0x3F80            ; x e forma de cada um
defc FORMA      = 386 - 256         ; LAD_CURSOR, em vdp.h
defc FIM_SPRITES = 0xD0

; Chamada por relogio_asm.asm a cada quadro, com af, hl, bc e de salvos.
_controle_interrupcao:
    in a, (CONTROLE_1)
    cpl
    ld c, a                         ; c = apertados

    ld hl, botao
    and (hl)
    jr nz, direcional               ; o mesmo botão continua apertado
    ld b, BOTAO_1
    ld a, (_controle_cursor)
    bit 4, c
    jr nz, botao_novo
    ld b, BOTAO_2
    ld a, TECLA_ENTER
    bit 5, c
    jr nz, botao_novo
    xor a                           ; nenhum
    ld b, a
botao_novo:
    ld (hl), b
    ld (_controle_tecla), a

direcional:
    ld hl, direcao
    ld a, c
    and 0x0F
    jr z, soltou
    ld b, a
    dec a
    and b
    jr nz, desenho                  ; diagonal: o dedo está passando de uma
    ld a, b                         ; direção para outra, nada muda
    cp (hl)
    jr nz, direcao_nova
    ld hl, espera
    dec (hl)
    jr nz, desenho
    ld (hl), REPETE
    jr andar
direcao_nova:
    ld (hl), a
    ld a, ATRASO
    ld (espera), a
andar:                              ; b = bit da direção
    ld a, (_controle_cursor)
    add a, a
    add a, a
    ld e, a
    ld d, 0
    ld hl, _controle_vizinhos
    add hl, de
procura:
    srl b
    jr c, achou
    inc hl
    jr procura
achou:
    ld a, (hl)
    ld (_controle_cursor), a
    jr desenho
soltou:
    ld (hl), a

desenho:
    ld a, (_cursor_livre)
    or a
    ret z
    ; Segue em _cursor_desenhar. O ei de _vdp_endereco_escrita não faz a
    ; interrupção entrar de novo: a deste quadro já foi atendida.

; void cursor_desenhar(void)
_cursor_desenhar:
    ld a, (_controle_cursor)
    ld hl, desenhado
    cp (hl)
    ret z
    ld (hl), a
    ld e, a                         ; de = _tt_cursor + 6 * tecla
    add a, a
    add a, e
    add a, a
    ld e, a
    ld d, 0
    ld hl, _tt_cursor
    add hl, de
    ex de, hl

    ld hl, SPRITES_Y
    call _vdp_endereco_escrita      ; preserva de
    ld a, (de)                      ; os dois cantos de cima
    inc de
    call saida
    call saida
    ld a, (de)                      ; os dois de baixo
    inc de
    call saida
    call saida
    ld a, FIM_SPRITES
    call saida
    ld hl, SPRITES_X
    call _vdp_endereco_escrita
    ld b, 4
    ld c, FORMA
canto:
    ld a, (de)
    inc de
    call saida
    ld a, c
    inc c
    call saida
    djnz canto
    ret

; void cursor_esconder(void): volta no próximo cursor_desenhar()
_cursor_esconder:
    xor a
    ld (desenhado), a
    ld hl, SPRITES_Y
    call _vdp_endereco_escrita
    ld a, FIM_SPRITES
saida:
    out (VDP_DADOS), a
    ret

SECTION bss_user

_controle_tecla:    defs 1
_controle_cursor:   defs 1
_cursor_livre:      defs 1
botao:              defs 1          ; botão da tecla que está valendo
direcao:            defs 1
espera:             defs 1
desenhado:          defs 1          ; tecla onde o cursor está na tela
