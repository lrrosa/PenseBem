; ---------------------------------------------------------------------------
; Firmware do Pense Bem (Tectoy): disassembly comentado do microcontrolador
; Zilog Z8 (Z0860008PSC), "smartstart-with-comments.asm".
;
; MATERIAL DE TERCEIROS. Não faz parte do código do simulador e NÃO está sob
; a GPL v3 do repositório. O firmware é dos seus detentores (Tectoy).
;
; Os bits da ROM foram lidos das fotos do chip desencapsulado. Créditos,
; segundo a página da Arqueologia Digital sobre o Pense Bem
; (https://arqueologiadigital.org/topicos/pense-bem/):
;   - Travis Goodspeed: desencapsulamento do Z8 e a ferramenta maskromtool,
;     usada na leitura dos bits;
;   - Felipe "Juca" Sanches: transcrição da ROM A, disassembly e comentários;
;   - Erin Pinheiro: transcrição da ROM B;
;   - lrrosa: mapeamento das rotinas chamadas por CALL.
; A página não declara licença. Está aqui como referência, porque o
; simulador cita as rotinas pelo endereço (ex.: 0E0, 27C, PAUSE_20); se
; você é autor e prefere que o arquivo saia daqui, abra uma issue.
;
; Os nomes das variáveis, dos rótulos e das rotinas foram dados neste
; repositório. No original eram só o endereço: VAR_0D, LABEL_0E0,
; ROUTINE_54E, CALL 04C4h. Os rótulos guardam o endereço no fim (BOOK_0E0,
; SHOW_NUMBER_4C4), para a "rotina 0E0" citada no simulador continuar fácil
; de achar.
;
; A transcrição pode ter bits errados: confira com a fonte antes de
; tirar conclusões de um trecho estranho.
; ---------------------------------------------------------------------------

; Variables in the register file.
;
; SRP picks which 16 registers R0..R15 name, so a variable also shows up
; as a working register:
;   main program (RP=10h):    R0 = activity (KEY in MENU_WAIT_047),
;                             R1 = BLINK_MASK, R14 = KEY_GROUPS, R15 = MELODY;
;                             in the question loop R7 = flags (bit 0: answer
;                             on DISP_3..4, bit 2: a wrong answer), R8 = tries
;                             left, R9 = penalty, R10 = questions left
;   READ_KEY_54E (RP=00h):    R8..R13 = NOTES, KEY_INDEX, RAND_1_9, RAND_1_99,
;                             OPERATION, KEY (and R0..R3 = ports P0..P3)
;   SHOW_NUM_4C8 (RP=30h):    R2 = NUM_HUNDREDS, R3 = NUM_TENS_UNITS
;   timer interrupt (RP=50h): R0 = BLINK_PHASE, R2 = SCAN_MASK,
;                             R3 = SCAN_PTR, R7 = SCAN_POS, R10 = BEEP

EQU NOTES            08h  ; two notes for PLAY_NOTES_61F, one per nibble
                          ; (high one first): 0 = rest, F = end
EQU KEY_INDEX        09h  ; key's place in KEY_TABLE_73D (1 = DESL,
                          ; 2 = ENTER), 0 = none; a key still held is
                          ; not read again
EQU RAND_1_9         0Ah  ; random 1..9, drawn at every key accepted
EQU RAND_1_99        0Bh  ; random 01..99 (BCD), drawn at every key accepted
EQU OPERATION        0Ch  ; 0 = +, 1 = -, 2 = x, 3 = ÷: random at every key,
                          ; fixed by ADD_SUB_MUL_DIV_071
EQU KEY              0Dh  ; key read, numbered inside its group (activity
                          ; 0..10, digit 0..9, sign 0..3, A..D 0..3)
EQU BLINK_MASK       11h  ; bit n makes display position 60h+n blink;
                          ; READ_KEY_54E clears it
EQU KEY_GROUPS       1Eh  ; keys READ_KEY_54E accepts: bit 0 activities,
                          ; 1 digits, 2 signs, 3 A..D, 4 ENTER; 7 = no click
EQU MELODY           1Fh  ; melody for PLAY_MELODY_668 (1 = the first)

EQU BOOK             30h  ; Livro: book number, BCD 01..99
EQU QUESTION_SECTION 31h  ; Livro: section (1..5) of the current question
EQU BOOK_SECTION     32h  ; Livro: section typed, 1..6 (6 = review)
EQU NUM_HUNDREDS     32h  ; number SHOW_NUM_4C8 shows on DISP_5..DISP_7:
EQU NUM_TENS_UNITS   33h  ; hundreds, then tens and units (BCD)
EQU SECTION_ADDED    38h  ; Livro: section whose 30s are already in the
                          ; question number (R13)
EQU SEQUENCE         30h  ; Siga-me and Memória tons: the notes, one per
                          ; byte (note in the high nibble, F in the low),
                          ; 30h..4Eh; shares 30h..38h with the Livro

EQU BLINK_PHASE      50h  ; counts 48h..7Fh, one step per display sweep;
                          ; from 70h on, the BLINK_MASK positions go dark
EQU SCORE            51h  ; points, BCD (00 = 100)
EQU SCAN_MASK        52h  ; position being lit: one bit at 0, on P0 for
                          ; 60h..65h and on P3 for 66h..67h
EQU SCAN_PTR         53h  ; display position being lit (60h..67h)
EQU SCAN_POS         57h  ; its number, 1..8: picks the font table
EQU BEEP             5Ah  ; key click: a speaker pulse every BEEP+1
                          ; interrupts, for 18h interrupts; 0 = silent
EQU IDLE_COUNT       5Eh  ; word 5Eh-5Fh: READ_KEY_54E counts it up from
                          ; C0xxh while it waits, and powers off when it
                          ; overflows
EQU IDLE_COUNT_LO    5Fh  ; its low byte, also mixed into RAND_1_9

; Display: one byte per position, an index into the font at 07xxh (the
; table depends on the position). Digits numbered from the left.
EQU DISP_1           60h  ; Livro: hundreds of the question number, also
                          ; tested as a flag
EQU DISP_2           61h
EQU DISP_SIGN        62h  ; the sign (+ - x ÷ * # ~), drawn together with
                          ; DISP_3
EQU DISP_3           63h
EQU DISP_4           64h
EQU DISP_5           65h
EQU DISP_6           66h
EQU DISP_7           67h

000: DW #000h                ; IRQ0
002: DW #000h                ; IRQ1
004: DW #000h                ; IRQ2
006: DW #000h                ; IRQ3
008: DW TIMER_0_INT_HANDLER  ; IRQ4
00a: DW #000h                ; IRQ5

ENTRY_POINT:
		LD   P2M, #0Eh
		LD   R2, #2Eh
		SRP  #F0h
		LD   R8, #04h   ; P01M = #04h  ; Ports 0 & 1 Mode
		                ;                P0 & P1: OUTPUT
		                ;                stack: internal
       
		LD   R15, #80h  ; SPL = #80h   ; Stack pointer (low-byte)
		LD   R11, #90h  ; IMR = #90h   ; Interrupt Mask Reg.
		LD   R9, #03h   ; IPR = #03h   ; Interrupt Priority Reg.
		LD   R10, #10h  ; IRQ = #10h   ; Interrupt Request Reg.
		LD   R5, #0Ch   ; PRE0 = #0Ch  ; Timer 0 Prescaler
		LD   R4, #20h   ; T0 = #20h    ; Timer/Counter 0
		LD   R1, #03h   ; TMR = #03h   ; Timer Mode
		LD   DISP_1, #0Bh
		CALL RESET_SCAN_67F
		CLR  BEEP
		SRP  #00h
		LD   R0, #FFh   ; Port 0 = FFh
		LD   R1, #7Fh   ; Port 1 = 7Fh
		AND  R2, #06h   ; Port 2 &= 06h
		JR   NZ, 007Bh
		LD   R1, #00h
		JP   ALL_SEGMENTS_ON_7B1


DEAD_CODE_AT_03b:
		SRP  #10h
		LD   R15, #05h
		CALL PLAY_MELODY_668


MENU_042:		; clear the display and show '*'
		LD   R5, #04h
		CALL CLEAR_SHOW_SIGN_4B2

MENU_WAIT_047:		; all blinking; an activity key goes through JUMP_TABLE
		LD   R1, #FFh
		LD   R14, #81h
		CALL READ_KEY_54E
		CALL CLEAR_DISPLAY_4B0
		LD   R4, HI(JUMP_TABLE - 2)
		LD   R5, LOW(JUMP_TABLE - 2)
		LD   R6, KEY
		INC  R6
058:
		ADD  R5, #02h
		DJNZ R6, 0058h
		LDC  R12, @RR4
		INC  R5
		LDC  R13, @RR4
		LD   R15, #01h
		CALL PLAY_MELODY_668
		CLR  SCORE
		LD   R10, #0Ah
		LD   R0, KEY
		LD   R7, #00h
		JP   @RR12

ADD_SUB_MUL_DIV_071:		; Adição, Subtração, Multiplicação, Divisão
		LD   R5, R0
		CALL SET_SIGN_4BE
		LD   OPERATION, R0
		CALL MAKE_PROBLEM_52F

07b:
		CALL ASK_RESULT_2EB
		JR   ADD_SUB_MUL_DIV_071

GUESS_SIGN_080:		; Operação
		CALL MAKE_PROBLEM_52F
		CP   R12, R3
		JR   NZ, 008Fh
087:
		LD   RAND_1_9, #03h
		LD   RAND_1_99, #06h
		JR   GUESS_SIGN_080

08f:
		CP   R11, R12
		JR   Z, 0097h
		CP   R11, R3
		JR   NZ, 009Eh
097:
		CP   R11, #02h
		JR   NZ, 009Eh
		JR   0087h

09e:
		CALL SHOW_OPERANDS_42A
		CALL SHOW_NUMBER_4C4
		LD   R14, #04h
0a6:
		LD   R1, #0Ch
		LD   R5, #06h
		CALL SET_SIGN_4BE
		CALL READ_KEY_54E
		LD   R5, KEY
		CALL SET_SIGN_4BE
		CALL PAUSE_20
		CP   R6, KEY
		JR   NZ, 00CCh
		LD   R15, #02h
		CALL PLAY_MELODY_668
0c2:
		LD   R5, R6
		CALL SET_SIGN_4BE
		CALL PAUSE_SCORE_3CA
		JR   GUESS_SIGN_080

0cc:
		CALL WRONG_ANSWER_359
		JR   NC, 00A6h
		JR   00C2h

ARITHMETIC_0D3:		; Aritmética
		CALL MAKE_PROBLEM_52F
		LD   R5, R6
		CALL SET_SIGN_4BE
		CALL ASK_RESULT_2EB
		JR   ARITHMETIC_0D3

BOOK_0E0:		; Livro
		LD   SCORE, #90h
		LD   R10, #1Eh
		CLR  R13
		LD   SECTION_ADDED, #01h
		CALL READ_BOOK_CODE_384
		LD   BOOK, R4
		LD   BOOK_SECTION, R6

0f1:
		CLR  QUESTION_SECTION
		CP   BOOK_SECTION, #06h
		JR   NZ, 0123h
		LD   SECTION_ADDED, #01h
		LD   R13, #95h
		LD   R4, #1Fh
		SUB  R4, R10
101:
		INC  QUESTION_SECTION
		LD   R5, R4
		SUB  R4, #06h
		JR   Z, 010Ch
		JR   NC, 0101h
10c:
		ADD  R13, #05h
		DA   R13
		DJNZ R5, 010Ch
		LD   R4, RAND_1_99
		AND  R4, #07h
		CP   R4, #04h
		JR   C, 011Fh
		LD   R4, #04h
11f:
		ADD  R13, R4
		JR   0126h
123:
		LD   QUESTION_SECTION, BOOK_SECTION
126:
		LD   R11, QUESTION_SECTION
		ADD  R13, #01h
12b:
		DA   R13
		JR   NC, 0132h
		LD   DISP_1, #01h
132:
		CP   R11, SECTION_ADDED
		JR   Z, 013Eh
		INC  SECTION_ADDED
		ADD  R13, #30h
		JR   012Bh

13e:
		LD   R4, R13
		CALL SPLIT_R4_INTO_R4_R5_NIBBLES
		JR   NZ, 0147h
		LD   R5, #0Ch
147:
		LD   DISP_3, R5
		ADD  DISP_3, #14h
		CP   R4, #00h
		JR   NZ, 0156h
		CP   DISP_1, #01h
		JR   NZ, 0158h
156:
		LD   DISP_2, R4
158:
		LD   R5, QUESTION_SECTION
		LD   R4, #15h
		LD   R2, #00h
15e:
		CP   R5, #01h
		JR   Z, 016Eh
		ADD  R4, #30h
		DA   R4
		JR   NC, 016Ch
		LD   R2, #01h
16c:
		DJNZ R5, 015Eh
16e:
		CP   R13, R4
		JR   ULE, 017Dh
		CP   R2, #01h
		JR   NZ, 017Ch
		CP   DISP_1, R2
		JR   NZ, 017Dh
17c:
		INC  R11
17d:
		LD   R12, R13
		ADD  R12, BOOK
		DA   R12
		ADD  R11, R11
		SUB  R11, #01h
		CALL MULTIPLY_4EA
18c:
		CP   R3, #15h
		JR   ULE, 0198h
		SUB  R3, #16h
		DA   R3
		JR   018Ch

198:
		LD   R4, #07h
		LD   R5, #A7h
		ADD  R5, R3
		LDC  R3, @RR4
		LD   R8, #03h
		LD   R9, #00h
1a4:
		LD   DISP_SIGN, #05h
		LD   R14, #04h
		LD   R1, #DISP_4
1ab:
		LD   @R1, #18h
		INC  R1
		DJNZ R14, 01ABh
		LD   R1, #F0h
		LD   R14, #08h
		CALL READ_KEY_54E
		LD   R2, KEY
		CALL SHOW_CHOICE_47C
		CALL PAUSE_20
		CP   R3, R2
		JR   NZ, 01C9h
		CALL RIGHT_ANSWER_352
		JR   01D4h

1c9:
		CALL WRONG_ANSWER_359
		JR   NC, 01A4h
		CALL SHOW_RIGHT_CHOICE_47A
		CALL PAUSE_60
1d4:
		CALL SCORE_QUESTION_3D4
		JP   00F1h

FOLLOW_ME_1DA:		; Siga-me
		CLR  R1
		LD   R10, #10h
		LD   R14, #82h
		LD   R9, #SEQUENCE
1e2:
		DJNZ R10, 01ECh
		LD   R15, #09h
		CALL PLAY_MELODY_668
		JP   MENU_042

1ec:
		SWAP RAND_1_9
		OR   RAND_1_9, #0Fh
		LD   @R9, RAND_1_9
1f4:
		LD   R7, #10h
		SUB  R7, R10
		LD   R9, #SEQUENCE - 1
		CALL PAUSE_20
1fd:
		LD   R5, #10h
		CALL PAUSE
		INC  R9
		LD   NOTES, @R9
		CALL PLAY_SHOW_NOTE_613
		EI   
		DJNZ R7, 01FDh
		LD   R9, #SEQUENCE
		LD   R13, #10h
210:
		DEC  R13
		CALL READ_KEY_54E
		SWAP KEY
		OR   KEY, #0Fh
		CALL PLAY_KEY_NOTE_610
		EI
		CP   KEY, @R9
		JR   NZ, 022Ah
		INC  R9
		CP   R13, R10
		JR   NZ, 0210h
		JR   01E2h

22a:
		CALL PLAY_WRONG_666
		LD   DISP_7, #0Bh
		JR   01F4h

TONE_MEMORY_232:		; Memória tons
		CLR  R10
		LD   R2, #01h
		CLR  R3
		LD   R14, #92h
23a:
		LD   DISP_7, #0Ah
		LD   R1, #80h
23f:
		CALL READ_KEY_54E
		JR   C, 0264h
		LD   R3, #01h
		CP   R2, R3
		JR   NZ, 024Eh
		CLR  R10
		LD   R9, #SEQUENCE
24e:
		CLR  R2
		SWAP KEY
		OR   KEY, #0Fh
		CALL PLAY_KEY_NOTE_610
		CP   R10, #1Fh
		JR   Z, 023Fh
		LD   @R9, KEY
		INC  R9
		INC  R10
		JR   023Fh


264:
		LD   R2, #01h
		CP   R3, R2
		JR   NZ, TONE_MEMORY_232
		LD   R9, #SEQUENCE
		LD   R8, R10
26e:
		LD   NOTES, @R9
		CALL PLAY_NOTES_61F
		INC  R9
		DJNZ R8, 026Eh
		JR   023Ah


279:
		LD   RAND_1_99, #50h
MIDDLE_NUMBER_27C:		; Número do meio
		LD   R9, #00h
		LD   R8, #03h
		LD   R4, RAND_1_99
		LD   R3, R4
		ADD  R3, RAND_1_9
		DA   R3
		JR   C, 0279h
		LD   R6, R3
		ADD  R6, RAND_1_9
		DA   R6
		JR   C, 0279h
		CALL SPLIT_R4_INTO_R4_R5_NIBBLES
		LD   R11, R4
		LD   R12, R5
		LD   R4, R6
		CALL SPLIT_R4_INTO_R4_R5_NIBBLES
		LD   R13, R4
		LD   R2, R5
		LD   DISP_SIGN, #1Ah
2a7:
		CALL SHOW_TWO_NUMBERS_45E
		CALL READ_ANSWER_305
		JR   NC, 02A7h
		LD   DISP_SIGN, #1Ah
		CALL SHOW_MIDDLE_458
		CALL PAUSE_SCORE_3CA
		JR   MIDDLE_NUMBER_27C


GUESS_NUMBER_2BA:		; Adivinhe o número
		LD   R3, RAND_1_99
		LD   R11, #00h
		LD   R12, #00h
		LD   R13, #09h
		LD   R2, #09h
2c4:
		CALL SHOW_TWO_NUMBERS_45E
		LD   R9, #00h
		CALL READ_ANSWER_305
		JR   NC, 02D0h
		LD   R10, #01h
2d0:
		LD   R4, R5
		CP   R5, R3
		JR   C, 02E2h
		CALL SPLIT_R4_INTO_R4_R5_NIBBLES
		LD   R13, R4
		LD   R2, R5
2dd:
		CALL SCORE_QUESTION_3D4
		JR   02C4h
2e2:
		CALL SPLIT_R4_INTO_R4_R5_NIBBLES
		LD   R11, R4
		LD   R12, R5
		JR   02DDh

ASK_RESULT_2EB:		; operands, then the result typed on DISP_5..DISP_7
		LD   DISP_5, #0Ch
		LD   DISP_6, #0Ch
		LD   DISP_7, #0Ah
		CALL SHOW_OPERANDS_42A
		LD   R1, #80h
		CALL READ_ANSWER_305
		JR   NC, ASK_RESULT_2EB
		CALL SHOW_NUMBER_4C4
		CALL PAUSE_SCORE_3CA
		RET


READ_ANSWER_305:		; digits + ENTER, right if equal to R2:R3 (only R3
				; with R7 bit 0); C = question over
		LD   R14, #12h
		LD   R4, #00h
		LD   R5, #00h
		LD   R6, #00h
30d:
		CALL READ_KEY_54E
		JR   C, 0341h
		LD   R4, R5
		LD   R5, R6
		LD   R6, KEY
		TCM  R7, #01h
		JR   Z, 032Bh
		LD   NUM_HUNDREDS, R4
		LD   NUM_TENS_UNITS, R5
		SWAP NUM_TENS_UNITS
		OR   NUM_TENS_UNITS, R6
		CALL SHOW_NUM_4C8
		JR   030Dh

32b:
		LD   DISP_SIGN, #1Ah
		CP   R5, #00h
		JR   Z, 033Ah
		LD   DISP_3, R5
		ADD  DISP_3, #14h
		JR   033Dh

33a:
		LD   DISP_3, #02h
33d:
		LD   DISP_4, R6
		JR   030Dh

341:
		SWAP R5
		OR   R5, R6
		CP   R5, R3
		JR   NZ, WRONG_ANSWER_359
		TCM  R7, #01h
		JR   Z, RIGHT_ANSWER_352
		CP   R4, R2
		JR   NZ, WRONG_ANSWER_359
RIGHT_ANSWER_352:		; melody 2; C
		LD   R15, #02h
		CALL PLAY_MELODY_668
		SCF  
		RET

WRONG_ANSWER_359:		; R7 bit 2, penalty in R9, melody 3, NC; at the
				; last try (not in Adivinhe), melody 4 and C
		OR   R7, #04h
		CP   R0, #0Ah
		JR   NZ, 0368h
		LD   R9, #0Ah
363:
		CALL PLAY_WRONG_666
		RCF  
		RET  

368:
		CP   R0, #06h
		JR   NZ, 0374h
		ADD  R9, #01h
		DJNZ R8, 0363h
		JR   037Bh

374:
		ADD  R9, #04h
		DJNZ R8, 0363h
		LD   R9, #0Ah
37b:
		LD   R15, #04h
		CALL PLAY_MELODY_668
		LD   R1, #FFh
		SCF  
		RET  


READ_BOOK_CODE_384:
		CALL CLEAR_DISPLAY_4B0
		LD   R1, #81h
		LD   R14, #12h
		LD   DISP_7, #0Ah
		LD   R5, #0Ch
		LD   R6, #0Ch
392:
		CALL READ_KEY_54E
		JR   C, 03B0h
		LD   R4, R5
		LD   R5, R6
		LD   R6, KEY
		LD   DISP_6, R5
		LD   DISP_7, R6
		LD   DISP_5, R4
		CP   R4, #00h
		JR   NZ, 03ABh
		LD   DISP_5, #0Dh
3ab:
		ADD  DISP_5, #0Dh
		JR   0392h

3b0:
		LD   R11, #07h
3b2:
		DJNZ R11, 03B9h
3b4:
		CALL PLAY_WRONG_666
		JR   READ_BOOK_CODE_384

3b9:
		CP   R11, R6
		JR   NZ, 03B2h
		CP   R4, #0Ch
		JR   Z, 03B4h
		SWAP R4
		OR   R4, R5
		JR   Z, 03B4h
		JR   RIGHT_ANSWER_352

PAUSE_SCORE_3CA:		; PAUSE_60 too, unless MELODY was 2 (right)
		CP   R15, #02h
		JR   NZ, 03D1h
		JR   SCORE_QUESTION_3D4

3d1:
		CALL PAUSE_60
SCORE_QUESTION_3D4:		; R9 off SCORE; after the last question (R10), the
				; score and back to MENU_WAIT_047
		CALL PAUSE_20
		SUB  SCORE, R9
		DA   SCORE
		DJNZ R10, 0429h
		LD   R6, #0Bh
		LD   R2, #00h
		TCM  R7, #04h
		JR   Z, 03EDh
		CLR  SCORE
		LD   R2, #01h
		LD   R6, #0Eh
3ed:
		CALL CLEAR_DISPLAY_4B0
		CP   R0, #0Ah
		JR   NZ, 03FEh
		CP   R15, #02h
		JR   Z, 03FEh
		DI   
		CALL SHOW_SECRET_448
3fe:
		LD   R15, #06h
		CP   R6, #0Eh
		JR   Z, 0416h
		CP   SCORE, #75h
		JR   NC, 0416h
		CP   SCORE, #50h
		JR   NC, 0417h
		CP   SCORE, #25h
		JR   NC, 0418h
		JR   0419h

416:
		INC  R15
417:
		INC  R15
418:
		INC  R15
419:
		CALL PLAY_MELODY_668
		LD   R3, SCORE
		CALL SHOW_NUMBER_4C4
		LD   DISP_5, R6
		LD   SPL, #80h
		JP   MENU_WAIT_047

429:
		RET


SHOW_OPERANDS_42A:		; R12 on DISP_1..DISP_2, R11 on DISP_4
		LD   R4, R12
		CALL SPLIT_R4_INTO_R4_R5_NIBBLES
		LD   DISP_2, R5
		CP   R4, #00h
		JR   NZ, 0438h
		LD   R4, #0Bh
438:
		LD   DISP_1, R4
		LD   DISP_4, R11
		RET  


SHOW_TENS_43D:		; R3's tens on DISP_3 (0 = blank); units in R5
		LD   R4, R3
		CALL SPLIT_R4_INTO_R4_R5_NIBBLES
		ADD  R4, #14h
		LD   DISP_3, R4
		RET  


SHOW_SECRET_448:		; Adivinhe: R3 on DISP_3..DISP_4, units + 0Dh
		CALL SHOW_TENS_43D
		CP   R5, #00h
		JR   NZ, 0452h
		LD   R5, #0Ch
452:
		ADD  R5, #0Dh
		LD   DISP_4, R5
		RET  


SHOW_MIDDLE_458:		; Número do meio: R3 on DISP_3..DISP_4
		CALL SHOW_TENS_43D
		LD   DISP_4, R5
		RET  


SHOW_TWO_NUMBERS_45E:		; R11 R12 on DISP_1..2, R13 R2 on DISP_5..6,
				; '*' blinking; R7 bit 0: answer on DISP_3..4
		LD   DISP_4, #0Bh
		LD   R5, #04h
		CALL SET_SIGN_4BE
		LD   R1, #0Ch
		LD   DISP_1, R11
		ADD  DISP_1, #0Dh
		LD   DISP_2, R12
		LD   DISP_5, R13
		ADD  DISP_5, #0Dh
		LD   DISP_6, R2
		OR   R7, #01h
		RET


SHOW_RIGHT_CHOICE_47A:		; R2 = R3, the right one
		LD   R2, R3
SHOW_CHOICE_47C:		; Livro: only the '_' of answer R2 (0..3 = A..D)
		LD   R4, #DISP_4
		LD   R5, #04h
480:
		LD   @R4, #0Bh
		INC  R4
		DJNZ R5, 0480h
		LD   R4, #08h
		LD   R5, #FFh
		LD   R6, #DISP_4 - 1
48c:
		RL   R4
		INC  R5
		INC  R6
		CP   R5, R2
		JR   NZ, 048Ch
		LD   @R6, #18h
		RET  


PAUSE_60:
		; 0x6000 = 6 * 4096 = 24576 clock cycles
		; At 12.5 MHz =>  (24.576 * 10^3) / (12.5 * 10^6) ~= 1.96608 * 10-3 s ~= 2ms 
		LD   R5, #60h
PAUSE:
		LD   R4, #FFh
49c:
		DJNZ R4, 049Ch
		DJNZ R5, PAUSE
		RET  


PAUSE_20:
		LD   R5, #20h
		JR   PAUSE


SPLIT_R4_INTO_R4_R5_NIBBLES:
		LD   R5, R4
		SWAP R4
		AND  R4, #0Fh
		AND  R5, #0Fh
		RET  


CLEAR_DISPLAY_4B0:		; everything blank
		LD   R5, #05h
CLEAR_SHOW_SIGN_4B2:		; blank, with sign R5
		LD   R4, #DISP_1
		DI   
4b5:
		LD   @R4, #0Bh
		INC  R4
		CP   R4, #DISP_7 + 1
		JR   NZ, 04B5h
SET_SIGN_4BE:		; R5 into DISP_SIGN and DISP_3
		LD   DISP_SIGN, R5
		LD   DISP_3, R5
		EI   
		RET


SHOW_NUMBER_4C4:		; R2 (hundreds), R3 (BCD) on DISP_5..DISP_7
		LD   NUM_HUNDREDS, R2
		LD   NUM_TENS_UNITS, R3
SHOW_NUM_4C8:		; NUM_HUNDREDS, NUM_TENS_UNITS on DISP_5..DISP_7,
			; leading zeros blank
		SRP  #30h
		LD   R4, R3
		CALL SPLIT_R4_INTO_R4_R5_NIBBLES
		LD   DISP_7, R5
		CP   R2, #00h
		JR   Z, 04DDh
		LD   DISP_5, R2
4d8:
		LD   DISP_6, R4
4da:
		SRP  #10h
		RET  

4dd:
		LD   DISP_5, #0Ch
		CP   R4, #00h
		JR   NZ, 04D8h
		LD   DISP_6, #0Bh
		JR   04DAh

MULTIPLY_4EA:		; R2:R3 = R11 x R12 (BCD)
		CLR  R2
		CLR  R3
		LD   R5, R11
4f0:
		CALL ADD_R12_4FA
		DJNZ R5, 04F0h
		RET

ADD_4F6:		; R2:R3 = R11 + R12 (BCD)
		CLR  R2
		LD   R3, R11
ADD_R12_4FA:		; R2:R3 += R12 (BCD)
		ADD  R3, R12
		DA   R3
		JR   NC, 0503h
		ADD  R2, #01h
503:
		RET

MAKE_SUB_504:		; R12 - R11 = R3, R12 < 100
		CALL ADD_4F6
		LD   R4, R12
		LD   R12, R3
		LD   R3, R4
		CP   R2, #00h
		JR   NZ, MAKE_SUB_504
		RET

MAKE_DIV_513:		; R12 / R11 = R3, R12 < 100
		CALL MULTIPLY_4EA
		CP   R2, #00h
		JR   Z, 0528h
		ADD  R12, R2
		DA   R12
		AND  R12, #0Fh
		JR   NZ, MAKE_DIV_513
		LD   R12, #09h
		JR   MAKE_DIV_513

528:
		LD   R4, R12
		LD   R12, R3
		LD   R3, R4
		RET

MAKE_PROBLEM_52F:		; R12 op R11 = R2:R3 from RAND_1_99, RAND_1_9 and
				; OPERATION; R8 = 3 tries, R9 = 0
		LD   R8, #03h
		LD   R9, #00h
		LD   R12, RAND_1_99
		LD   R11, RAND_1_9
		LD   R6, OPERATION
		CP   R6, #00h
		JR   Z, ADD_4F6
		CP   R6, #01h
		JR   Z, MAKE_SUB_504
		CP   R6, #02h
		JR   Z, MULTIPLY_4EA
		JR   MAKE_DIV_513

POWER_OFF_54A:		; DESL key, or IDLE_COUNT overflow
		LD   R2, #FFh
		JR   POWER_OFF_54A

READ_KEY_54E:		; waits for a key in KEY_GROUPS; C = ENTER
		CALL RESET_BLINK_688
		PUSH RP
		SRP  #00h
		LD   IDLE_COUNT, #C0h
558:
		INCW IDLE_COUNT
		JR   Z, POWER_OFF_54A
		CLR  R7
		LD   R8, #88h
560:
		RL   R8
		LD   R10, #7Fh
		LD   R11, #09h
566:
		RL   R10
		LD   R1, R10
		DEC  R11
		JR   Z, 0560h
		INC  R7
		CP   R7, #21h
		JR   NZ, 0578h
		CLR  R9
576:
		JR   0558h

578:
		TCM  R8, #01h
		JR   Z, 0581h
		LD   R4, R2
		JR   0585h

581:
		LD   R4, R3
		RR   R4
585:
		LD   R5, R8
		AND  R5, #0Fh
		TCM  R4, R5
		JR   Z, 0566h
		LD   R4, HI(KEY_TABLE_73D)
		LD   R5, LOW(KEY_TABLE_73D)
		LD   R12, #01h
594:
		LDC  R6, @RR4
		CP   R6, R7
		JR   Z, 059Eh
		INC  R5
		INC  R12
		JR   0594h

59e:
		CP   R12, R9
		JR   Z, 0558h
		LD   R9, R12
		LD   IDLE_COUNT, #C0h
		CP   R9, #01h
		JR   Z, POWER_OFF_54A
		TCM  KEY_GROUPS, #10h
		JR   NZ, 05B8h
		CP   R9, #02h
		JR   NZ, 05B8h
		JR   05E3h

5b8:
		LD   R6, KEY_GROUPS
		LD   R4, HI(KEY_GROUP_TABLE_75A)
		LD   R5, LOW(KEY_GROUP_TABLE_75A)
5be:
		INC  R5
		INC  R5
		RR   R6
		JR   NC, 05BEh
		LDC  R6, @RR4
		INC  R5
		LDC  R11, @RR4
		LD   R13, #00h
5cb:
		CP   R6, R9
		JR   Z, 05DBh
		INC  R13
		INC  R6
		DJNZ R11, 05CBh
		LD   R8, #AFh
		CALL PLAY_NOTES_61F
		EI   
		JR   0576h

5db:
		TCM  KEY_GROUPS, #80h
		JR   Z, 05E3h
		LD   BEEP, #01h
5e3:
		LD   R5, #80h
5e5:
		ADC  R11, @R5
		DJNZ R5, 05E5h
		ADD  R11, R5
		DA   R11
		JR   NZ, 05F1h
		LD   R11, #07h
5f1:
		ADC  R10, IDLE_COUNT_LO
		ADD  R10, R5
		DA   R10
		AND  R10, #0Fh
		JR   NZ, 05FFh
		LD   R10, #05h
5ff:
		ADC  R12, R11
		AND  R12, #03h
		RCF  
		CP   KEY_INDEX, #02h
		JR   NZ, 060Bh
		SCF  
60b:
		POP  RP
		CLR  BLINK_MASK
		RET  


PLAY_KEY_NOTE_610:		; NOTES = KEY
		LD   NOTES, KEY
PLAY_SHOW_NOTE_613:		; play NOTES, first note on DISP_7
		CALL PLAY_NOTES_61F
		SWAP NOTES
		AND  NOTES, #0Fh
		LD   DISP_7, NOTES
		RET  


PLAY_NOTES_61F:
		DI   
		LD   P3M, #01h
		PUSH RP
		SRP  #20h
		LD   R4, NOTES
		CALL SPLIT_R4_INTO_R4_R5_NIBBLES
		LD   R11, R4
		LD   R12, R5
NEXT_NOTE_630:
		LD   R4, HI(NOTE_TABLE_764)
		LD   R5, LOW(NOTE_TABLE_764)
		CP   R11, #0Fh
		JR   NZ, NOTE_OR_REST_63C
		POP  RP
		RET  

NOTE_OR_REST_63C:
		CP   R11, #00h
		JR   NZ, FIND_NOTE_648
		LD   R5, #70h
643: d6 04 9a  CALL PAUSE
646: 8b 18     JR   0660h

FIND_NOTE_648:
		LDC  R14, @RR4
		INC  R5
		LDC  R15, @RR4
		INC  R5
		DJNZ R11, FIND_NOTE_648
650:
		LD   P2, #2Eh
		LD   R5, R14
655:
		DJNZ R5, 0655h
		LD   P2, #0Eh
		LD   R5, R14
65c:
		DJNZ R5, 065Ch
		DJNZ R15, 0650h
660:
		LD   R11, R12
		LD   R12, #0Fh
		JR   NEXT_NOTE_630

PLAY_WRONG_666:		; melody 3
		LD   R15, #03h

PLAY_MELODY_668:
		SRP  #00h
		LD   R7, MELODY  ; R7 = 07h: melodies left to count
		LD   R4, #07h    ; RR4 = 04h-05h: melody table
		LD   R5, #78h    ; at 0778h

FIND_MELODY_670:
		DJNZ R7, 068Dh
MELODY_LOOP_672:
		LDC  R8, @RR4
		CALL PLAY_NOTES_61F
		INC  R5
		TCM  R8, #0Fh
		JR   NZ, MELODY_LOOP_672
		SRP  #10h

RESET_SCAN_67F:
		LD   SCAN_MASK, #FEh
		LD   SCAN_PTR, #DISP_1
		LD   SCAN_POS, #01h

RESET_BLINK_688:
		LD   BLINK_PHASE, #48h
		EI   
		RET  


68d:
		LDC  R10, @RR4
		INC  R5
		TCM  R8, #0Fh
		JR   NZ, 068Dh
		JR   FIND_MELODY_670


TIMER_0_INT_HANDLER:
		PUSH RP
		SRP  #50h
		LD   P3M, #01h
		XOR  R10, #00h
		JR   NZ, BEEP_TICK_6A9
		LD   R12, #18h
		CLR  R11
		JR   06BCh
BEEP_TICK_6A9:
		CP   R11, R10
		JR   Z, BEEP_PULSE_6B3
		LD   P2, #0Eh
		INC  R11
		JR   BEEP_COUNT_6B8
BEEP_PULSE_6B3:
		LD   P2, #2Eh
		CLR  R11
BEEP_COUNT_6B8:
		DJNZ R12, 06BCh
		CLR  R10
6bc:
		PUSH P1
		LD   P1, #FFh
		LD   R4, R2
		XOR  R4, #3Fh
		AND  R4, #3Fh
		JR   Z, 06CFh
		LD   P0, R2
		JR   06DCh

6cf:
		CP   R2, #BFh
		JR   NZ, 06D9h
		LD   P3, #D0h
		JR   06DCh

6d9:
		LD   P3, #B0h
6dc:
		CP   R7, #03h
		JR   NZ, 06E5h
		LD   R5, #BDh
		JR   06F9h

6e5:
		CP   R7, #04h
		JR   NZ, 06EEh
		LD   R5, #C4h
		JR   06F9h

6ee:
		TM   R7, #01h
		JR   NZ, 06F7h
		LD   R5, #E5h
		JR   06F9h

6f7:
		LD   R5, #CBh
6f9:
		LD   R4, #07h
		ADD  R5, @R3
		LDC  R6, @RR4
		LD   R4, R2
		COM  R4
		AND  R4, BLINK_MASK
		JR   Z, 070Fh
		CP   R0, #70h
		JR   C, 070Fh
		LD   R6, #FFh
70f:
		LD   P1, R6
		LD   R5, #01h
		CALL PAUSE
		LD   R4, #FFh
		LD   P1, R4
		LD   P0, R4
		LD   P3, R4
		CP   R3, #DISP_7
		JR   NZ, 0731h
		INC  R0
		CP   R0, #80h
		JR   NZ, 072Bh
		LD   R0, #48h
72b:
		LD   R3, #DISP_1 - 1
		LD   R2, #7Fh
		LD   R7, #00h
731:
		INC  R3
		RL   R2
		INC  R7
		POP  P1
		LD   TMR, #03h
		POP  RP
		IRET 


KEY_TABLE_73D:		; scan position of each key, by KEY_INDEX
		DB #10h, #0eh, #13h, #12h, #01h, #02h, #03h, #04h
		DB #0fh, #05h, #06h, #07h, #08h, #14h, #11h, #19h
		DB #1ah, #1bh, #1ch, #1dh, #1eh, #1fh, #20h, #15h
		DB #16h, #17h, #18h, #09h, #0ah

KEY_GROUP_TABLE_75A:		; 2 more bytes of KEY_TABLE_73D, then for each
				; KEY_GROUPS bit: first KEY_INDEX, how many
		DB #0bh, #0ch, #03h, #0bh, #0eh

75f:           DB #0ah, #18h, #04h, #1ch, #04h

NOTE_TABLE_764:		; notes 1..10: half period, cycles
		DB #efh, #4fh, #d3h, #4fh, #bch, #55h, #b0h, #5fh
		DB #9dh, #6ah, #8bh, #75h, #7ah, #80h, #74h, #8ah
		DB #66h, #90h, #5ah, #30h
               
778:           DB #85h, #8fh, #58h, #8fh, #31h, #0fh, #35h, #31h
               DB #0fh, #35h, #65h, #3fh, #13h, #32h, #1fh, #13h
               DB #55h, #3fh, #34h, #55h, #8fh, #55h, #53h, #88h
               DB #8fh

JUMP_TABLE:
               DW ADD_SUB_MUL_DIV_071
               DW ADD_SUB_MUL_DIV_071
               DW ADD_SUB_MUL_DIV_071
               DW ADD_SUB_MUL_DIV_071
               DW ARITHMETIC_0D3
               DW GUESS_SIGN_080
               DW BOOK_0E0
               DW FOLLOW_ME_1DA
               DW TONE_MEMORY_232
               DW MIDDLE_NUMBER_27C
               DW GUESS_NUMBER_2BA
               
7a7:           DB #02h, #03h, #03h, #01h, #00h, #00h
               DB #03h, #02h, #01h, #03

ALL_SEGMENTS_ON_7B1:		; holds P0, P1 and P3 at 0
		LD   R3, #00h
		LD   R0, #00h
		JR   ALL_SEGMENTS_ON_7B1


7b7:           DB #00h, #00h, #03h, #02h, #01h, #01h, #ebh, #ffh
               DB #d4h, #bfh, #c0h, #ffh, #80h, #efh, #efh, #ffh
               DB #6fh, #efh, #ffh, #6fh

; font for 7seg display
; (active low)
;
;      ---a---
;     |       |
;     f       b
;     |       |
;      ---g---
;     |       |
;     e       c
;     |       |
;      ---d---
;                             -abgcdef
7cb:           DB #10h  ; 0 - 00010000
               DB #57h  ; 1 - 01010111
               DB #09h  ; 2 - 00001001
               DB #03h  ; 3 - 00000011
               DB #46h  ; 4 - 01000110
               DB #22h  ; 5 - 00100010
               DB #20h  ; 6 - 00100000
               DB #17h  ; 7 - 00010111
               DB #00h  ; 8 - 00000000
               DB #02h  ; 9 - 00000010

               ;             -abgcdef
7d5:           DB #6fh ; '-' 01101111
               DB #ffh ; ' ' 11111111
               DB #7fh ; ' ' 01111111
               DB #ffh ; ' ' 11111111
               DB #d7h ; '1' 11010111
               DB #89h ; '2' 10001001
               DB #83h ; '3' 10000011
               DB #c6h ; '4' 11000110
               DB #a2h ; '5' 10100010
               DB #a0h ; '6' 10100000
               DB #97h ; '7' 10010111
               DB #80h ' '8' 10000000
               DB #82h ' '9' 10000010
               
               ;             -abgcdef
               DB #efh ; '-' 11101111
               DB #fbh ; '_' 11111011
               DB #90h ; '0' 10010000
               DB #04h ; 'A' 00000100
               DB #75h ; ' ' 01110101
               DB #48h ; ' ' 01001000
               DB #60h ; ' ' 01100000
               DB #31h ; ' ' 00110001
               DB #22h
               DB #02h
               DB #74h
               DB #00h, #20h, #7bh, #ffh, #7fh, #ffh, #f5h, #c8h
               DB #e0h, #b1h, #a2h, #82h, #f4h, #80h, #a0h, #fbh
               DB #efh, #ffh, #84h
