; Acesso ao VDP do MSX (TMS9918): portas 0x98 (dados) e 0x99 (controle).
; Ver vdp.h.
;
; Tempos com a espera de M1 do MSX (+1 T-state por busca de opcode). Os
; laços de dados gastam mais de 29 T-states entre dois acessos, o mínimo
; do TMS9918 no Screen 2 com a tela ligada.

SECTION code_user

PUBLIC _vdp_endereco_escrita, _vdp_endereco_leitura
PUBLIC _vdp_escrever, _vdp_ler, _vdp_preencher
PUBLIC _vdp_registro
PUBLIC _vdp_quantos

defc VDP_DADOS    = 0x98
defc VDP_CONTROLE = 0x99

; Estas três preservam hl, de e bc.

; void vdp_endereco_escrita(uint16_t endereco) __z88dk_fastcall
_vdp_endereco_escrita:
    ld a, l
    di
    out (VDP_CONTROLE), a
    ld a, h
    and 0x3F
    or 0x40                     ; escrita
    out (VDP_CONTROLE), a
    ei
    ret

; void vdp_endereco_leitura(uint16_t endereco) __z88dk_fastcall
_vdp_endereco_leitura:
    ld a, l
    di
    out (VDP_CONTROLE), a
    ld a, h
    and 0x3F
    out (VDP_CONTROLE), a
    ei
    ret

; void vdp_registro(uint16_t r_v) __z88dk_fastcall: h = registro, l = valor
_vdp_registro:
    ld a, l
    di
    out (VDP_CONTROLE), a
    ld a, h
    or 0x80
    out (VDP_CONTROLE), a
    ei
    ret

; void vdp_escrever(const uint8_t *orig) __z88dk_fastcall
_vdp_escrever:
    ld bc, (_vdp_quantos)
escrever:
    ld a, b                     ; 5
    or c                        ; 5
    ret z                       ; 6
    ld a, (hl)                  ; 8
    out (VDP_DADOS), a          ; 12
    inc hl                      ; 7
    dec bc                      ; 7
    jr escrever                 ; 13  -> 63 entre dois OUT

; void vdp_ler(uint8_t *dest) __z88dk_fastcall
_vdp_ler:
    ld bc, (_vdp_quantos)
ler:
    ld a, b
    or c
    ret z
    in a, (VDP_DADOS)
    ld (hl), a
    inc hl
    dec bc
    jr ler

; void vdp_preencher(uint8_t valor) __z88dk_fastcall
_vdp_preencher:
    ld bc, (_vdp_quantos)
preencher:
    ld a, b
    or c
    ret z
    ld a, l
    out (VDP_DADOS), a
    dec bc
    jr preencher

SECTION bss_user

_vdp_quantos:   defs 2
