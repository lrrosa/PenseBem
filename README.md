# Pense Bem para ZX Spectrum 48K / TK90X, MSX e Master System

Simulador do **Pense Bem** (Tec Toy, versão brasileira do VTech Smart Start)
para o ZX Spectrum 48K, o **TK90X**, o **MSX** (cartucho, MSX1 ou
superior) e o **Master System** (cartucho), escrito em C com o
[z88dk](https://github.com/z88dk/z88dk).

Baseado no simulador em JavaScript de L. Pereira
([tia.mat.br/pense-bem](https://tia.mat.br/pense-bem/),
[github.com/lpereira/Pense-Bem](https://github.com/lpereira/Pense-Bem)) e no
disassembly comentado do firmware original
([`testes/smartstart-with-comments.asm`](testes/smartstart-with-comments.asm)),
lido bit a bit das fotos do chip desencapsulado (ver "Licença").

| ZX Spectrum / TK90X | MSX | Master System |
|:---:|:---:|:---:|
| ![Adição no ZX Spectrum](imagens/tela-zx.png) | ![Adição no MSX](imagens/tela-msx.png) | ![Adição no Master System](imagens/tela-sms.png) |

**[Jogue no navegador](https://tkzx.giancav.com.br/?url=https://github.com/lrrosa/PenseBem/releases/download/v1.1.2/pensebem.tap&machine=tk90x&hz=60&ay=0&beta=0&ulaplus=0&bg=0&speed=100&keys=off,ArrowUp:7,ArrowDown:6,ArrowLeft:5,ArrowRight:8,AltLeft:0&touch=auto,W,S,A,D,0,SPACE,0,1&tapeauto=1)**:
a versão de Spectrum num TK90X emulado (ver "Rodar").

## Licença

GPL v3 (arquivo `LICENSE`). "Pense Bem" é marca registrada da Tectoy.

O disassembly em `testes/smartstart-with-comments.asm` é material de
terceiros e não está sob a GPL. Segundo a
[página da Arqueologia Digital sobre o Pense Bem](https://arqueologiadigital.org/topicos/pense-bem/),
Travis Goodspeed desencapsulou o Z8 e fez a ferramenta (maskromtool) que
leu os bits das fotos, Felipe "Juca" Sanches transcreveu a ROM A e fez o
disassembly comentado, Erin Pinheiro transcreveu a ROM B e lrrosa mapeou
as rotinas chamadas por CALL. Ele está aqui como referência, porque o
código cita as rotinas pelo endereço. Os nomes das variáveis e dos
rótulos (no original, só o endereço) foram dados aqui. As fotos do
aparelho e do chip ficam fora do repositório.

## Estado atual

O aparelho liga, desliga e tem a tela de boas-vindas, o modo de
diagnóstico, o Livro e as dez atividades das teclas amarelas: as seis
de contas, Siga-me, Memória tons, Número do meio e Adivinhe o número.

As três máquinas têm as mesmas atividades e a mesma tela; muda o mapa
de teclas (ver "Teclado"; no Master System um cursor anda pelo teclado
desenhado) e, no MSX e no Master System, o som sai do PSG. A descrição
abaixo usa as teclas do Spectrum.

- **Display**: 7 dígitos de 7 segmentos levemente inclinados para a
  direita, como os LEDs do aparelho. Os segmentos apagados aparecem
  sempre num pontilhado ralo, mesmo com o aparelho desligado, como o LED
  apagado atrás do acrílico vermelho. Tem ainda o sinal da operação no
  dígito 3 (+ − × ÷ e os símbolos `*` e `#`), os traços `~` e `=` entre
  os dígitos e o piscar (300 ms apagado, 700 ms aceso, como no
  simulador). Abaixo do display, onde o aparelho tem o "TECTOY", fica o
  nome "Pense Bem".
- **Relógio**: décimos de segundo contados na interrupção IM2, com
  detecção automática de 50 Hz ou 60 Hz.
- **Desligado**: ao carregar, o display fica apagado (só os segmentos
  pontilhados); SPACE (LIGA) liga.
- **Sobre** (`?`, SYMBOL + C): a qualquer momento, um cartão sobre o
  teclado mostra os créditos; qualquer tecla fecha e a atividade continua.
- **Boas-vindas**: toca a música de abertura e pisca o `*`. Como na ROM,
  só as teclas de atividade valem (com a música da escolha); as outras dão
  o bipe agudo (o simulador toca as notas das teclas 1–9).
- **Diagnóstico**: segure LIGA por 2 segundos. Acende todos os segmentos,
  varre os dígitos 1–9 com os símbolos e as notas e depois mostra o código
  de cada tecla apertada (tabela abaixo).
- **Livro** (L nas boas-vindas): só o `-` piscando no último dígito, como
  no aparelho, pede o código BBS (livro 01–99, seção 1–6, os três
  algarismos) e ENTER confirma; código inválido toca a música de erro e
  pede de novo. Cada pergunta mostra o número nos dígitos 1–3 e um `_`
  para cada resposta A–D nos dígitos 4–7, piscando enquanto o aparelho
  espera a resposta. A tecla deixa aceso só o `_`
  escolhido e, depois de uma pausa, toca a música de acerto ou de erro;
  no erro voltam os quatro `_`. Três tentativas por pergunta; na
  terceira, depois da música de falha, o `_` certo aparece com tudo
  piscando. As outras teclas dão o bipe agudo. Seções 1–5 são as perguntas
  1–30, …, 121–150; a 6 é a revisão, com uma pergunta sorteada de cada
  página de 5. Pontos: 90, menos 1 por tentativa errada, ou 100 se não
  errou nenhuma.
- **Adição, Subtração, Multiplicação, Divisão, Aritmética** (Q, W, E, R,
  T nas boas-vindas): 10 contas `aa ± b =` sorteadas como na ROM (ver
  "Notas técnicas"), com a resposta digitada nos dígitos 5–7 e ENTER
  (ENTER sem nada vale 0); a Aritmética sorteia os quatro sinais. Três
  tentativas por conta; depois a conta certa fica parada (acerto) ou
  pisca (três erros). Pontos: 100, menos 4 por tentativa errada ou 10 se
  errou as três.
- **Operação** (Y): a conta vem com o resultado e o `#` piscando no lugar
  do sinal; a resposta é uma das teclas + − × ÷ (SYMBOL + K J B V).
- **Número do meio** (O): 10 perguntas com um número nos dígitos 1–2 e
  outro nos dígitos 5–6 (sem zero à esquerda, como na ROM); a resposta é
  o do meio, digitada nos dígitos 3–4 depois do `*` piscando. Três
  tentativas e pontos como nas contas; depois de cada pergunta a resposta
  aparece entre os dois números.
- **Adivinhe o número** (P): um número de 1 a 99, entre os limites 0 e
  99. Cada palpite errado custa 10 pontos e vira o novo limite de baixo
  ou de cima. Acertar termina o jogo; com 10 palpites errados também, e o
  número aparece nos dígitos 3–4 junto com os pontos.
- **Fim de jogo** (Livro, contas e números): a música da faixa de pontos
  toca com o display apagado, depois os pontos aparecem nos dígitos 5–7 e
  ficam piscando até a próxima tecla; o aparelho volta à escolha de
  atividade, como nas boas-vindas mas sem a música.
- **Siga-me** (U): o aparelho toca uma sequência de notas (teclas 1–9) que
  cresce uma por rodada, mostrando cada algarismo depois da nota (o
  display apaga enquanto ela toca, como no aparelho); o jogador repete, e
  cada tecla toca na hora. Uma nota errada toca, e depois vêm a música de
  erro e a sequência de novo. Com 15 notas certas, toca a música de
  vencedor e volta à escolha de atividade com o `*`.
- **Memória tons** (I): as teclas 0–9 tocam e gravam até 31 notas (0 é a
  pausa); ENTER toca a gravação, com o display apagado. Depois de tocar, a
  próxima nota começa outra gravação, e ENTER de novo repete a mesma.
- **DESL** (CAPS + SPACE) apaga o display em qualquer atividade.
- **Teclado na tela**: o aparelho inteiro, com o desenho do simulador
  como referência. A tecla apertada fica com as cores invertidas; nas
  amarelas, o nome completo da atividade aparece embaixo da placa. As duas
  últimas linhas lembram o mapa de teclas.

## Compilar

Requer o z88dk (por padrão em `G:\nethackNext\z88dk`) e PowerShell. O
build usa o compilador **sccz80**: com a newlib (`-clib=new`) no
Spectrum e com a biblioteca clássica no MSX (a newlib não tem o MSX) e no
Master System;
veja em "Notas técnicas" por que não o zsdcc.

```powershell
.\build.ps1
```

Gera:

| Arquivo                  | Para quê                                              |
|--------------------------|-------------------------------------------------------|
| `build\zx\pensebem.tap`  | emuladores, DivMMC/esxDOS etc. (com carregador BASIC) |
| `build\zx\pensebem.wav`  | áudio da fita, para carregar num TK90X/Spectrum real  |
| `build\msx\pensebem.rom` | cartucho de 16 KB para MSX (emuladores, flash cart)   |
| `build\sms\pensebem.sms` | cartucho de 32 KB para Master System (idem)           |

Opções: `-Maquina zx|msx|sms|todas` (padrão: todas), `-Z88dk <pasta>` (ou a
variável de ambiente `Z88DK`) e `-SemWav`.

## Rodar

- **No navegador**: o
  [TKZX online](https://tkzx.giancav.com.br/?url=https://github.com/lrrosa/PenseBem/releases/download/v1.1.2/pensebem.tap&machine=tk90x&hz=60&ay=0&beta=0&ulaplus=0&bg=0&speed=100&keys=off,ArrowUp:7,ArrowDown:6,ArrowLeft:5,ArrowRight:8,AltLeft:0&touch=auto,W,S,A,D,0,SPACE,0,1&tapeauto=1)
  abre um TK90X a 60 Hz e carrega sozinho o `pensebem.tap` da release
  v1.1.2, sem instalar nada.
- **Emulador de Spectrum**: abra `build\zx\pensebem.tap` como máquina
  *ZX Spectrum 48k* ou *Microdigital TK90X* (o ZEsarUX tem as duas).
- **TK90X real**: digite `LOAD ""` e toque `build\zx\pensebem.wav` no
  volume alto, ligado à entrada EAR.
- **MSX**: `build\msx\pensebem.rom` como cartucho, em qualquer MSX com 16
  KB de RAM. Testado no openMSX (C-BIOS MSX1 BR a 60 Hz e EU a 50 Hz) e
  no MAME (Casio MX-10, com a BIOS original):

  ```powershell
  openmsx -machine C-BIOS_MSX1_BR -cart build\msx\pensebem.rom
  ```
- **Master System**: `build\sms\pensebem.sms` em qualquer emulador ou
  flash cart. Testado no MAME como Mark III, que não tem BIOS, e nos
  modelos brasileiros (60 Hz) e europeu (50 Hz) com uma BIOS de teste que
  só liga o cartucho; falta um console real:

  ```powershell
  mame sg1000m3 -cart build\sms\pensebem.sms
  ```

O programa começa com o aparelho desligado: aperte SPACE (LIGA) ou, no
Master System, o botão 1, com o cursor já em LIGA.

## Teclado

Mapeamento posicional: a fileira Q–P corresponde à fileira de teclas amarelas
do aparelho, na mesma ordem.

| Pense Bem                    | Spectrum / TK90X      | MSX            | Código |
|------------------------------|-----------------------|----------------|-------:|
| A, B, C, D                   | A, B, C, D            | A, B, C, D     |  1–4   |
| ENTER                        | ENTER                 | RETURN         |   5    |
| LIVRO                        | L                     | L              |   6    |
| DESL.                        | BREAK (CAPS + SPACE)  | STOP           |   7    |
| LIGA                         | SPACE                 | SPACE          |   8    |
| +  −  ×  ÷                   | SYMBOL SHIFT + K J B V| F1 F2 F3 F4    |  9–12  |
| 0 (PAUSA) … 9                | 0 … 9                 | 0 … 9          | 13–22  |
| Adição                       | Q                     | Q              |  23    |
| Subtração                    | W                     | W              |  24    |
| Multiplicação                | E                     | E              |  25    |
| Divisão                      | R                     | R              |  26    |
| Aritmética                   | T                     | T              |  27    |
| Operação                     | Y                     | Y              |  28    |
| Siga-me                      | U                     | U              |  29    |
| Memória tons                 | I                     | I              |  30    |
| Número do meio               | O                     | O              |  31    |
| Adivinhe o número            | P                     | P              |  32    |
| (tela Sobre)                 | SYMBOL SHIFT + C (?)  | F5             |   —    |

O código é o que o modo de diagnóstico mostra no display. No MSX as
operações ficam nas teclas de função porque os sinais + − × ÷ mudam de
lugar entre os teclados (internacional, japonês, Expert, Hotbit), enquanto
letras, dígitos e teclas de função ficam no mesmo ponto da matriz.

No Master System:

| Controle     | O que faz                                                    |
|--------------|--------------------------------------------------------------|
| direcional   | leva o cursor de tecla em tecla (segurar repete; as pontas dão a volta) |
| botão 1      | aperta a tecla sob o cursor; segurar conta como tecla segurada |
| botão 2      | ENTER                                                        |
| PAUSE (no console) | tela Sobre                                             |

## Decisões de projeto

- **Tela**: o aparelho completo — display de LEDs vermelhos no topo e o
  teclado desenhado embaixo, com as cores reais; a tecla pressionada acende.
- **Fidelidade**: onde o simulador JS e o aparelho real divergem, vale o
  aparelho real (firmware e anotações em `testes/`): afinação original das
  notas, revisão da seção 6 sorteando 1 pergunta por página de 5 etc.
- **Hardware**: TK90X real e emuladores. Quase nada depende da ROM (teclado
  lido direto na porta 0xFE, fonte e gráficos próprios, IM2 própria); só a
  tela Sobre usa a fonte da ROM, achada pela variável CHARS. Os tempos se
  adaptam a 50 Hz ou 60 Hz.
- **MSX**: cartucho (não fita nem disco), porque roda em qualquer MSX e
  no C-BIOS, que não carrega fitas. MSX1 com 16 KB de RAM basta. O
  teclado é lido direto na PPI; da BIOS só se usam a interrupção (gancho
  H.TIMI) e a fonte da tela Sobre.
- **Master System**: cartucho, no modo de vídeo nativo do console (o modo
  4), e não no modo do MSX que ele herdou: esse tem cores fixas e mais
  escuras e não existe no Mega Drive com adaptador. Sem teclado, o
  controle leva um cursor pelo teclado desenhado. DESL. já está na placa,
  então o PAUSE ficou para a tela Sobre.
- **Código comum**: atividades, núcleo e a lógica do display ficam em
  `src/`; o que depende da máquina (tela, teclado, som, relógio, tela
  Sobre) fica em `src/zx/`, `src/msx/` e `src/sms/`, com as mesmas
  funções.
- **Teclado na tela**: as teclas têm 16 pixels de largura, então as
  amarelas mostram abreviações (ADIÇ, SUBT, MULT, DIVI, ARIT, OPER, SIGA,
  TONS, MEIO, ADIV) e o nome inteiro aparece numa linha de status enquanto
  a tecla está apertada. A borda e o fundo em branco sem BRIGHT fazem o
  corpo do aparelho; a placa é preta. O "TECTOY" abaixo do display virou
  "Pense Bem"; o logotipo acima do teclado ficou de fora.

## Organização

```
build.ps1          compilação (ZX, MSX e Master System)

src/               comum às três máquinas
  nucleo.c/.h      troca de atividades, LIGA/DESL, esperar, tocar, ler teclas
  sistema.c        atividades desligado, boas-vindas e diagnóstico
  comum.c/.h       entrada de número, sorteio, pontuação e placar final
  livro.c          atividade Livro (respostas dos livros)
  aritmetica.c     Adição, Subtração, Multiplicação, Divisão, Aritmética, Operação
  tons.c           Siga-me e Memória tons
  numeros.c        Número do meio e Adivinhe o número
  display.c/.h     display de LEDs: segmentos, sinais especiais, piscar
  display_asm.asm  montagem de uma célula do display (24x32 pixels)
  display_dados.c/.h  formas dos segmentos e rótulo (gerados; não editar)
  display_tela.h   o que cada máquina faz no display: painel e cópia da célula
  relogio.h        relógio de décimos de segundo
  som.h            notas (parâmetros da ROM) e músicas
  teclado.h        códigos das teclas do Pense Bem
  teclado_tela.h, sobre.h

src/zx/            ZX Spectrum 48K / TK90X
  zpragma.inc      configuração do CRT (mapa de memória)
  main.c           inicialização
  relogio.c        interrupção IM2, detecção 50/60 Hz
  relogio_asm.asm  medida da duração de um quadro
  display_tela.c   painel, barrinhas, rótulo; display_tela_asm.asm copia a célula
  teclado.c        leitura da porta 0xFE
  teclado_tela.c   teclado desenhado: realce e linha de status
  teclado_tela_dados.c  desenho do teclado (gerado; não editar)
  sobre.c          tela Sobre (fonte da ROM)
  som.c, som_asm.asm  beeper

src/msx/           MSX (cartucho)
  zpragma.inc, main.c
  vdp.c/.h, vdp_asm.asm  Screen 2 e acesso à VRAM
  relogio.c, relogio_asm.asm  gancho H.TIMI, detecção 50/60 Hz
  display_tela.c, display_tela_asm.asm
  teclado.c, teclado_asm.asm  matriz de teclado pela PPI
  teclado_tela.c, teclado_tela_dados.c
  sobre.c          tela Sobre (fonte da BIOS)
  som.c, som_asm.asm  PSG
  salto_asm.asm    setjmp/longjmp (ver "Notas técnicas")

src/sms/           Master System (cartucho)
  zpragma.inc, main.c
  vdp.c/.h, vdp_asm.asm  modo 4, paletas e ladrilhos
  relogio.c, relogio_asm.asm  interrupção de quadro, detecção 50/60 Hz
  display_tela.c, display_tela_asm.asm
  controle.c/.h, controle_asm.asm  controle, cursor e PAUSE
  teclado_tela.c, teclado_tela_dados.c
  sobre.c, fonte_dados.c  tela Sobre e a fonte dela (gerada)
  som.c, som_asm.asm  PSG
  salto_asm.asm    o mesmo do MSX

tools/gerar_display.py  gera src/display_dados.c/.h e a prévia build/display.png
tools/gerar_teclado.py  gera o teclado_tela_dados.c de src/zx, src/msx e
                        src/sms e as prévias build/teclado_zx.png,
                        build/teclado_msx.png e build/teclado_sms.png
tools/gerar_fonte_sms.py  gera src/sms/fonte_dados.c
testes/            pesquisa: tabelas de respostas e o disassembly do
                   firmware (material de terceiros, ver "Licença")
imagens/           telas do README
```

Mapa de memória do Spectrum: tabela IM2 em `0x8000`, salto da interrupção
em `0x8181`, programa a partir de `0x8184` (tudo fora da RAM contendida),
pilha no topo. No MSX: cartucho em `0x4000`, variáveis em `0xC000`, pilha
abaixo de HIMEM. No Master System: cartucho em `0x0000`, variáveis em
`0xC000`, pilha no fim da RAM (`0xDFF0`).

## Roteiro

1. ~~Display completo: sinal da operação no dígito 3 (+ − × ÷), `=` e `~`
   entre dígitos, piscar.~~ Feito.
2. ~~Relógio de 100 ms (5 quadros a 50 Hz, 6 a 60 Hz) com detecção
   automática.~~ Feito (60 Hz ainda não testado, ver abaixo).
3. ~~Teclado desenhado na tela com fonte própria e realce da tecla
   apertada.~~ Feito.
4. ~~LIGA/DESL, tela de boas-vindas e diagnóstico (LIGA segurado).~~ Feito.
5. ~~Atividades, com pontuação e músicas: Livro, Adição, Subtração,
   Multiplicação, Divisão, Aritmética, Operação, Siga-me, Memória tons,
   Número do meio, Adivinhe o número.~~ Feito.
6. ~~Versão para MSX (cartucho, MSX1), com o código comum separado do
   que depende da máquina.~~ Feita; testada em emuladores, falta um MSX real.
7. ~~Versão para Master System (cartucho), com cursor no controle.~~
   Feita; testada no MAME, falta um console real.

## Notas técnicas

- **Teclado na tela**: o desenho é feito em `tools/gerar_teclado.py`, com
  a fonte 3x5 própria, e convertido para bitmap + atributos. O script
  recusa qualquer célula 8x8 com mais de duas cores. Para mudar o layout,
  edite o script e rode `python tools/gerar_teclado.py [código]`; o
  código opcional realça uma tecla nas prévias `build/teclado_zx.png`,
  `build/teclado_msx.png` e `build/teclado_sms.png`. O resultado (~3,2 KB
  comprimidos no Spectrum, ~2,0 KB no MSX, ~2,5 KB no Master System) vai
  para o `teclado_tela_dados.c` de cada máquina; só a ajuda das duas últimas linhas e
  as cores mudam entre as máquinas.
  As teclas ocupam células inteiras e avançam 1 pixel sobre o vão de cada
  lado, para o texto não encostar na placa. Entre teclas de cores
  diferentes só uma pode avançar (DESL. e LIGA só para a direita), e a
  parte vermelha da tecla 0 não avança porque o PAUSA já sai 1 pixel para
  cada lado. A parte vermelha das teclas numéricas também desce 1 pixel no
  vão de baixo, para o nome da nota não encostar na placa. Essa beirada não
  inverte no realce, o que deixa o contorno da tecla apertada visível.

- **Compilador**: o zsdcc desta versão do z88dk gerou código errado duas
  vezes em `display.c`. Com `-SO3`, a composição dos segmentos sumia. Mesmo
  sem otimização, `if (a != b) { b = a; ... }` virou `sub (hl)` seguido de
  `ld (b), a`, que guardava a diferença em vez do valor. O sccz80 compila
  certo; o build usa `-clib=new -O2`.
- **sccz80 e `uint8_t`**: em contas que misturam `uint8_t` e números
  negativos, o sccz80 pode fazer a divisão sem sinal; use `int16_t`
  explícito. Ele também multiplica por 2 a soma feita direto no retorno de
  `zx_cxy2saddr()` (como se fosse ponteiro para `int`): guarde o endereço
  num `uint8_t *` antes de somar.
- **Desenho do display**: em C (sccz80) uma célula levava ~135.000
  T-states (2 quadros). A montagem e a cópia para a tela estão em
  `display_asm.asm`: ~18.000 T-states, e as 7 células cabem em 2 quadros. As
  formas dos segmentos, já inclinadas, vêm prontas de
  `tools/gerar_display.py` (linhas de 3 bytes por segmento); o pontilhado
  do segmento apagado (1 pixel em 4 nas linhas pares) é feito na
  montagem. Só os 7 segmentos aparecem pontilhados: os sinais do dígito 3
  embolavam o dígito, e os pontos do `-` e do `=` alinhavam com os dos
  dígitos vizinhos, parecendo uni-los. Houve um teste com dígitos retos e pontilhado mais denso, mas
  ficou artificial.
- **50/60 Hz**: `relogio_medir` conta voltas de um laço de 25 T-states
  entre duas interrupções. No Spectrum 48K e no TK90X a 50 Hz dá ~2.772
  voltas; a 60 Hz (TK90X brasileiro, 3,58 MHz) a conta dá ~2.390. O limiar
  é 2.580. O ZEsarUX não emula quadros de 60 Hz (nem no TS2068), então esse
  caminho só foi conferido pela conta.
- **Som**: cada nota usa os parâmetros `p`/`n` da ROM original; o laço em
  `som_asm.asm` reproduz a frequência 1,5 MHz / (20p + 28). No TK90X
  (3,58 MHz) as notas saem ~2% mais agudas.
- **Pontuação**: segue a ROM (`testes/smartstart-with-comments.asm`), não
  o simulador JS. A ROM guarda os pontos num byte BCD que começa em 90 no
  Livro e em 00 nas outras atividades (isto é, 100 menos as penalidades,
  módulo 100). A penalidade é 1 por tentativa errada no Livro; nas outras,
  4 por tentativa e 10 se errou as três. Um jogo sem nenhum erro mostra
  100 com a música de vencedor. O simulador começa todas em 90, desconta
  3 por tentativa e mostra `E` com zero pontos: o 0x0E que ele leu como
  `E` é o índice do `1` (do 100) na tabela de caracteres da ROM.
- **Contas**: seguem a ROM (rotinas 071, 080, 0D3, 2EB a 3D4 e 52F). A ROM
  sorteia um número de 1 a 99 e outro de 1 a 9 (nunca 0) a cada tecla
  aceita, e monta a conta com eles: `n + b`; `(n + b) − b` (se n + b passa
  de 99, n vira n + b − 100); `n × b`, com resultado de até 3 algarismos;
  `(n × b) ÷ b`, trocando n pelo algarismo das unidades de n + centenas
  até o dividendo caber em 2 algarismos. Em Operação, a conta em que o
  resultado (os dois últimos algarismos) é igual ao primeiro número (× 1,
  ÷ 1, 25 × 5 = 125) ou em que dois sinais servem (2 ? 2, 4 ? 2 = 2) vira
  a mesma conta com 6 e 3. O simulador sorteia 0–98 e 0–8, recusa × 1 e
  ÷ 1 e só usa múltiplos de b na multiplicação. As pausas depois de cada
  conta são as da ROM: PAUSE_20 no acerto, PAUSE_60 + PAUSE_20 depois de
  três erros, sem apagar o display.
- **Fim de jogo e Siga-me**: também seguem a ROM. Depois do placar a ROM
  salta para o laço de escolha de atividade das boas-vindas (o simulador
  recomeça a mesma atividade em 3 s); o Siga-me termina com 15 notas (o
  simulador com 16) e volta ao `*`; o Memória tons grava até 31 notas e
  toca a gravação sem mostrar os algarismos. No Siga-me as notas são
  sorteadas entre as teclas 1–9 (o simulador sorteia 0–9 com as notas
  deslocadas), com PAUSE_20 antes da sequência e uma pausa de 16 × 255
  DJNZ antes de cada nota. Na escolha de atividade a ROM toca a música 1
  (`CgC`, a mesma do simulador) e só aceita as teclas de atividade; as
  teclas que uma atividade não aceita dão sempre o bipe agudo.
- **Código do Livro**: segue a ROM (rotina 384). Ela apaga o display e
  escreve só o `-` em DISP_7, que pisca até a primeira tecla. O `L` no
  dígito 1 é do simulador: a tabela de caracteres da ROM nem tem essa
  letra.
- **Display apagado durante as notas**: os dígitos são acesos um a um pela
  interrupção do timer, e a rotina que toca as notas (61F) desliga as
  interrupções. Por isso o display do aparelho apaga em cada nota (~0,25 s),
  em cada música (~0,7 s as de três notas) e no bipe de tecla recusada. No
  Siga-me e na Memória tons o algarismo só vai para o display depois da
  nota (rotina 613). O clique dos algarismos das respostas sai pela própria
  interrupção, e ali o display continua aceso. O simulador nunca apaga. O
  diagnóstico, que é do simulador, também fica aceso.
- **Respostas do Livro**: seguem a ROM (rotina 0E0, de 1A4 a 1D4). O
  simulador apaga o display antes e depois de mostrar o `_` errado e
  ignora o teclado por ~2,3 s, então a terceira resposta, se vinha
  rápido, se perdia sem som. A ROM pisca os quatro `_` enquanto espera
  (máscara F0h em BLINK_MASK) e só pausa PAUSE_20 antes da música. As pausas
  PAUSE_20 e PAUSE_60 viram 0,5 s e 1,5 s: são laços de 32 e 96 × 255
  DJNZ, mas a interrupção do display ocupa ~88% do Z8 (uma pausa de 255
  DJNZ por dígito, com o timer rearmado 256 µs depois). A mesma conta dá
  o piscar de ~300 ms apagado e ~700 ms aceso do simulador. O piscar
  recomeça sempre aceso quando o aparelho passa a esperar uma tecla e no
  fim das músicas (rotina 688); o simulador segue um relógio fixo.
- **Número do meio e Adivinhe o número**: seguem a ROM (rotinas 27C e
  2BA). No Número do meio a ROM tira os três números de uma base e de um
  passo, então o do meio é sempre exato (o simulador arredonda a média);
  são 10 perguntas com 3 tentativas. No Adivinhe a ROM aceita no máximo
  10 palpites, desconta 10 pontos por erro (o simulador desconta 4 e não
  tem limite) e, se o número não sai, mostra-o com o placar. O `=` depois
  do dígito 4 acende as duas barras, como nas contas; o simulador acende
  só a de cima. Os sorteios seguem a ROM: no Número do meio a base vai de
  1 a 99 e o passo de 1 a 9 (se o número de cima passaria de 99, a base
  vira 50); no Adivinhe o número vai de 1 a 99. Os números aparecem sem o
  zero à esquerda (a ROM soma 0x0D ao algarismo das dezenas, e o índice
  0x0D da tabela de caracteres é o apagado). ENTER sem nada digitado vale
  0, como em todas as respostas numéricas da ROM.
- **Gerador de respostas**: a fórmula do simulador JS
  (`getAnswerForQuestion`, em `gerador de respostas Pense Bem.txt`) dá as
  mesmas 14.850 respostas (99 livros × 150 perguntas) que as tabelas de
  `testes/pensebem_respostas.py`; `livro.c` usa a fórmula, que cabe em
  poucas linhas. Na revisão (seção 6) o simulador sorteia qualquer
  pergunta de 1 a 150; aqui vale o que se observou no aparelho real, uma
  pergunta de cada página de 5.
- **MSX, tela**: Screen 2 do TMS9918 com a tabela de nomes 0..255 em cada
  terço, o que vira um bitmap de 256x192 com duas cores por linha de 8
  pixels; o desenho do Spectrum (duas cores por bloco de 8x8) passa
  direto. As cores trocam pelas mais próximas do TMS9918: vermelho 8,
  amarelo 11 (o 10 é mostarda), azul 4 (o 5 é lilás), verde 2, cinza 14
  no corpo; o preto é o 1, porque o 0 é transparente. Os acessos à VRAM
  respeitam o mínimo de ~29 T-states do TMS9918 com a tela ligada, e o
  endereço é escrito com as interrupções desligadas (a interrupção da BIOS
  lê o status do VDP, que desencontraria os dois bytes).
- **MSX, relógio**: a interrupção passa pela BIOS, que chama o gancho
  H.TIMI; ali fica a contagem dos quadros (o gancho anterior continua
  sendo chamado). 50 ou 60 Hz são detectados medindo um quadro com um laço
  de 28 T-states (com a espera de M1 do MSX): ~2.110 voltas a 60 Hz e
  ~2.525 a 50 Hz no openMSX; o limiar é 2.300.
- **MSX, som**: o PSG faz a mesma onda quadrada do piezo, com a afinação
  exata da ROM (período do tom = (20p + 28) × 0,0745739). A duração é um
  laço de espera com a mesma volta de 28 T-states da medida do quadro, o
  que já desconta o tempo da interrupção: no openMSX a 60 Hz as notas
  ficam a 0,5% da ROM; a 50 Hz, 1,5–3% mais longas. Volume 13 de 15.
- **MSX, setjmp**: a biblioteca clássica do z88dk põe `l_setjmp` e
  `l_longjmp` na seção `code_setjmp`, que o CRT do MSX não posiciona: o
  ligador as deixava no endereço 0, e o `setjmp()` do núcleo caía no
  ENASLT da BIOS (0x0024), que tirava a RAM da página 3. `salto_asm.asm`
  traz uma cópia das duas em `code_user`.
- **Master System, tela**: no modo 4 cada célula aponta para um ladrilho
  de 32 bytes. A tela inteira precisaria de 24 KB e só há 14 KB livres,
  mas o teclado tem só 226 ladrilhos diferentes. Com 256 reservados para
  ele, o display (105, 15 por dígito), a fonte da tela Sobre, o cursor e o
  resto, são 429 de 448.
  Todos têm duas cores e são guardados como máscara de 8 bytes mais um
  byte de cores. Cada par de cores das teclas tem índices próprios, e a
  segunda paleta traz os dois trocados: a tecla acende mudando só o bit de
  paleta das células dela. A tela Sobre também só troca o mapa.
- **Master System, controle**: é lido na interrupção de quadro, para o
  cursor andar mesmo enquanto uma nota toca (o resto do programa fica
  parado nela). A tecla vale até se soltar o botão, ainda que o cursor já
  esteja a caminho da próxima. Diagonais são ignoradas, porque quase
  sempre são o dedo passando de uma direção para outra. A interrupção só
  escreve no VDP durante as notas, quando ninguém mais o usa; fora delas
  quem desenha o cursor é `teclado_ler()`.
- **Master System, relógio e som**: um quadro dá 2.109 voltas do laço de
  28 T-states a 60 Hz e 2.525 a 50 Hz (MAME); o limiar é 2.300. O SN76489
  usa a mesma conta de período do MSX. Medidas no áudio do MAME, as notas
  ficam a 0,2% da ROM na altura e a 3 ms na duração; a 50 Hz saem ~0,9%
  mais graves, porque o clock do console europeu é menor.
