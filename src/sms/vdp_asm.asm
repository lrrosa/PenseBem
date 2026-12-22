; Acesso ao VDP do Master System: portas 0xBE (dados) e 0xBF (controle).
; Ver vdp.h.

SECTION code_user

PUBLIC _vdp_endereco_escrita, _vdp_registro
PUBLIC _vdp_byte, _vdp_nome, _vdp_ladrilho
PUBLIC _vdp_cores

defc VDP_DADOS    = 0xBE
defc VDP_CONTROLE = 0xBF

; void vdp_endereco_escrita(uint16_t endereco) __z88dk_fastcall
; Preserva hl, de e bc.
_vdp_endereco_escrita:
    ld a, l
    di
    out (VDP_CONTROLE), a
    ld a, h
    or 0x40                     ; escrita na VRAM
    out (VDP_CONTROLE), a
    ei
    ret

; void vdp_registro(uint16_t r_v) __z88dk_fastcall: h = registro, l = valor
; Com h = 0xC0, l é o endereço na CRAM (as paletas).
_vdp_registro:
    ld a, l
    di
    out (VDP_CONTROLE), a
    ld a, h
    or 0x80
    out (VDP_CONTROLE), a
    ei
    ret

; void vdp_byte(uint8_t valor) __z88dk_fastcall
; O call e o ret já dão o tempo entre duas escritas.
_vdp_byte:
    ld a, l
    out (VDP_DADOS), a
    ret

; void vdp_nome(uint16_t nome) __z88dk_fastcall
_vdp_nome:
    ld a, l
    out (VDP_DADOS), a
    ex (sp), hl                 ; 19 + 19: só para esperar
    ex (sp), hl
    ld a, h
    out (VDP_DADOS), a
    ret

; void vdp_ladrilho(const uint8_t *mascara) __z88dk_fastcall
;
; Cada linha tem um byte por plano (o bit 0 do índice da cor no primeiro).
; No plano k, o byte é 'papel' onde a máscara é 0 e 'tinta' onde é 1:
; (máscara & X) ^ P, com P = bit k do papel e X = bit k de papel ^ tinta,
; estendidos para 8 bits. X e P dos 4 planos são calculados antes.
_vdp_ladrilho:
    ex de, hl                   ; de = máscara
    ld a, (_vdp_cores)
    ld c, a                     ; c = tinta << 4 | papel
    rrca
    rrca
    rrca
    rrca
    xor c
    ld b, a                     ; b (bits 0-3) = papel ^ tinta
    ld hl, planos
    ld a, 4
plano:
    ex af, af'                  ; (as interrupções não usam o af')
    srl b
    sbc a, a
    ld (hl), a                  ; X
    inc hl
    srl c
    sbc a, a
    ld (hl), a                  ; P
    inc hl
    ex af, af'
    dec a
    jr nz, plano

    ld b, 8
linha:
    ld a, (de)
    inc de
    ld c, a
    ld hl, planos
    and (hl)
    inc hl
    xor (hl)
    inc hl
    out (VDP_DADOS), a
    ld a, c                     ; 4
    and (hl)                    ; 7
    inc hl                      ; 6
    xor (hl)                    ; 7
    inc hl                      ; 6
    out (VDP_DADOS), a          ; 11  -> 41 entre dois OUT
    ld a, c
    and (hl)
    inc hl
    xor (hl)
    inc hl
    out (VDP_DADOS), a
    ld a, c
    and (hl)
    inc hl
    xor (hl)
    out (VDP_DADOS), a
    djnz linha
    ret

SECTION bss_user

_vdp_cores:     defs 1
planos:         defs 8
