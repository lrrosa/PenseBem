# Pense Bem para ZX Spectrum 48K / TK90X

Simulador do **Pense Bem** (Tec Toy, versão brasileira do VTech Smart Start)
para o ZX Spectrum 48K e o **TK90X**, escrito em C com o
[z88dk](https://github.com/z88dk/z88dk).

Baseado no simulador em JavaScript de Leandro Pereira
([tia.mat.br/pense-bem](https://tia.mat.br/pense-bem/),
[github.com/lpereira/Pense-Bem](https://github.com/lpereira/Pense-Bem)) e no
disassembly do firmware original em `testes/smartstart-with-comments.asm`.

## Estado atual

O aparelho liga, desliga e tem a tela de boas-vindas, o modo de
diagnóstico, o Livro, as seis atividades de contas, o Siga-me e o
Memória tons; faltam Número do meio e Adivinhe o número.

- **Display**: 7 dígitos de 7 segmentos inclinados, com os segmentos
  apagados visíveis em pontilhado; sinal da operação no dígito 3
  (+ − × ÷ e os símbolos `*` e `#`), traços `~` e `=` entre os dígitos e
  piscar (300 ms apagado, 700 ms aceso, como no simulador).
- **Relógio**: décimos de segundo contados na interrupção IM2, com
  detecção automática de 50 Hz ou 60 Hz.
- **Desligado**: ao carregar, o display fica escuro; SPACE (LIGA) liga.
- **Boas-vindas**: toca a música de abertura e pisca o `*`; as teclas 1–9
  mostram o número e tocam as notas da escala.
- **Diagnóstico**: segure LIGA por 2 segundos. Acende todos os segmentos,
  varre os dígitos 1–9 com os símbolos e as notas e depois mostra o código
  de cada tecla apertada (tabela abaixo).
- **Livro** (L nas boas-vindas): `L` e o `-` piscando pedem o código BBS
  (livro 01–99, seção 1–6) e ENTER confirma; código inválido toca a
  música de erro e pede de novo. Cada pergunta mostra o número nos
  dígitos 1–3 e um `_` para cada resposta A–D nos dígitos 4–7. Três
  tentativas por pergunta; acerto pisca o `_` certo, erro mostra o `_`
  escolhido e, na terceira, pisca o certo. Seções 1–5 são as perguntas
  1–30, …, 121–150; a 6 é a revisão, com uma pergunta sorteada de cada
  página de 5. Pontos: 90, menos 1 por tentativa errada, ou 100 se não
  errou nenhuma.
- **Adição, Subtração, Multiplicação, Divisão, Aritmética** (Q, W, E, R,
  T nas boas-vindas): 10 contas `aa ± b =` (aa de 0 a 98, b de 0 a 8) com
  a resposta digitada nos dígitos 5–7 e ENTER; a Aritmética sorteia os
  quatro sinais. Três tentativas por conta; depois a conta certa pisca.
  Pontos: 100, menos 4 por tentativa errada ou 10 se errou as três.
- **Operação** (Y): a conta vem com o resultado e o `#` piscando no lugar
  do sinal; a resposta é uma das teclas + − × ÷ (SYMBOL + K J B V).
- **Fim de jogo** (Livro e contas): a música da faixa de pontos toca com
  o display apagado, depois os pontos aparecem nos dígitos 5–7 e ficam
  até a próxima tecla; o aparelho volta à escolha de atividade, como nas
  boas-vindas mas sem a música.
- **Siga-me** (U): o aparelho toca uma sequência de notas (teclas 1–9) que
  cresce uma por rodada, mostrando cada algarismo; o jogador repete. Erro
  toca a música de erro e repete a sequência. Com 15 notas certas, toca a
  música de vencedor e volta à escolha de atividade com o `*`.
- **Memória tons** (I): as teclas 0–9 tocam e gravam até 31 notas (0 é a
  pausa); ENTER toca a gravação. Depois de tocar, a próxima nota começa
  outra gravação, e ENTER de novo repete a mesma.
- **DESL** (CAPS + SPACE) apaga o display em qualquer atividade.
- **Teclado na tela**: o aparelho inteiro, com o desenho do simulador
  como referência. A tecla apertada fica com as cores invertidas; nas
  amarelas, o nome completo da atividade aparece embaixo da placa. As duas
  últimas linhas lembram o mapa de teclas.

## Compilar

Requer o z88dk (por padrão em `G:\nethackNext\z88dk`) e PowerShell. O
build usa o compilador **sccz80** com a newlib (`-clib=new`); veja em
"Notas técnicas" por que não o zsdcc.

```powershell
.\build.ps1
```

Gera em `build\`:

| Arquivo        | Para quê                                              |
|----------------|-------------------------------------------------------|
| `pensebem.tap` | emuladores, DivMMC/esxDOS etc. (com carregador BASIC) |
| `pensebem.wav` | áudio da fita, para carregar num TK90X/Spectrum real  |

Opções: `-Z88dk <pasta>` (ou a variável de ambiente `Z88DK`) e `-SemWav`.

## Rodar

- **Emulador**: abra `build\pensebem.tap` como máquina *ZX Spectrum 48k* ou
  *Microdigital TK90X* (o ZEsarUX tem as duas).
- **TK90X real**: digite `LOAD ""` e toque `build\pensebem.wav` no volume
  alto, ligado à entrada EAR.

O programa começa com o aparelho desligado: aperte SPACE (LIGA).

## Teclado

Mapeamento posicional: a fileira Q–P corresponde à fileira de teclas amarelas
do aparelho, na mesma ordem.

| Pense Bem                    | Spectrum / TK90X      | Código |
|------------------------------|-----------------------|-------:|
| A, B, C, D                   | A, B, C, D            |  1–4   |
| ENTER                        | ENTER                 |   5    |
| LIVRO                        | L                     |   6    |
| DESL.                        | BREAK (CAPS + SPACE)  |   7    |
| LIGA                         | SPACE                 |   8    |
| +  −  ×  ÷                   | SYMBOL SHIFT + K J B V|  9–12  |
| 0 (PAUSA) … 9                | 0 … 9                 | 13–22  |
| Adição                       | Q                     |  23    |
| Subtração                    | W                     |  24    |
| Multiplicação                | E                     |  25    |
| Divisão                      | R                     |  26    |
| Aritmética                   | T                     |  27    |
| Operação                     | Y                     |  28    |
| Siga-me                      | U                     |  29    |
| Memória tons                 | I                     |  30    |
| Número do meio               | O                     |  31    |
| Adivinhe o número            | P                     |  32    |

O código é o que o modo de diagnóstico mostra no display.

## Decisões de projeto

- **Tela**: o aparelho completo — display de LEDs vermelhos no topo e o
  teclado desenhado embaixo, com as cores reais; a tecla pressionada acende.
- **Fidelidade**: onde o simulador JS e o aparelho real divergem, vale o
  aparelho real (firmware e anotações em `testes/`): afinação original das
  notas, revisão da seção 6 sorteando 1 pergunta por página de 5 etc.
- **Hardware**: TK90X real e emuladores. Nada depende da ROM (teclado lido
  direto na porta 0xFE, fonte e gráficos próprios, IM2 própria), e os tempos
  vão se adaptar a 50 Hz ou 60 Hz.
- **Teclado na tela**: as teclas têm 16 pixels de largura, então as
  amarelas mostram abreviações (ADIÇ, SUBT, MULT, DIVI, ARIT, OPER, SIGA,
  TONS, MEIO, ADIV) e o nome inteiro aparece numa linha de status enquanto
  a tecla está apertada. A borda e o fundo em branco sem BRIGHT fazem o
  corpo do aparelho; a placa é preta. As marcas (Tec Toy, logotipo) ficaram
  de fora, como no simulador.

## Organização

```
build.ps1          compilação
src/zpragma.inc    configuração do CRT (mapa de memória)
src/main.c         inicialização
src/relogio.c/.h   interrupção IM2, décimos de segundo, detecção 50/60 Hz
src/relogio_asm.asm  medida da duração de um quadro
src/nucleo.c/.h    troca de atividades, LIGA/DESL, esperar, tocar, ler teclas
src/sistema.c      atividades desligado, boas-vindas e diagnóstico
src/comum.c/.h     entrada de número, sorteio, pontuação e placar final
src/livro.c        atividade Livro (respostas dos livros)
src/aritmetica.c   Adição, Subtração, Multiplicação, Divisão, Aritmética, Operação
src/tons.c         Siga-me e Memória tons
src/display.c/.h   display de LEDs: segmentos, sinais especiais, piscar
src/display_asm.asm  montagem de uma célula do display e cópia para a tela
src/teclado.c/.h   leitura do teclado -> teclas do Pense Bem
src/teclado_tela.c/.h  teclado desenhado: realce e linha de status
src/teclado_tela_dados.c  desenho do teclado (gerado; não editar)
tools/gerar_teclado.py  gera teclado_tela_dados.c e a prévia build/teclado.png
src/som.c/.h       notas e músicas no beeper
src/som_asm.asm    laço de geração de som
testes/            pesquisa: disassembly, tabelas de respostas, fotos
```

Mapa de memória: tabela IM2 em `0x8000`, salto da interrupção em `0x8181`,
programa a partir de `0x8184` (tudo fora da RAM contendida), pilha no topo.

## Roteiro

1. ~~Display completo: sinal da operação no dígito 3 (+ − × ÷), `=` e `~`
   entre dígitos, piscar.~~ Feito.
2. ~~Relógio de 100 ms (5 quadros a 50 Hz, 6 a 60 Hz) com detecção
   automática.~~ Feito (60 Hz ainda não testado, ver abaixo).
3. ~~Teclado desenhado na tela com fonte própria e realce da tecla
   apertada.~~ Feito.
4. ~~LIGA/DESL, tela de boas-vindas e diagnóstico (LIGA segurado).~~ Feito;
   a boas-vindas abre as atividades já feitas.
5. Atividades, com pontuação e músicas: ~~Livro, Adição, Subtração,
   Multiplicação, Divisão, Aritmética, Operação, Siga-me, Memória
   tons~~ (feitas), Número do meio, Adivinhe o número.

## Notas técnicas

- **Teclado na tela**: o desenho é feito em `tools/gerar_teclado.py`, com
  a fonte 3x5 própria, e convertido para bitmap + atributos. O script
  recusa qualquer célula 8x8 com mais de duas cores. Para mudar o layout,
  edite o script e rode `python tools/gerar_teclado.py [código]`; o
  código opcional realça uma tecla na prévia `build/teclado.png`. O
  resultado (~2,5 KB comprimidos) vai para `src/teclado_tela_dados.c`.
  As teclas ocupam células inteiras e avançam 1 pixel sobre o vão de cada
  lado, para o texto não encostar na placa. Entre teclas de cores
  diferentes só uma pode avançar (DESL. e LIGA só para a direita), e a
  parte vermelha da tecla 0 não avança porque o PAUSA já sai 1 pixel para
  cada lado. Essa beirada não inverte no realce, o que deixa o contorno da
  tecla apertada visível.

- **Compilador**: o zsdcc desta versão do z88dk gerou código errado duas
  vezes em `display.c`. Com `-SO3`, a composição dos segmentos sumia. Mesmo
  sem otimização, `if (a != b) { b = a; ... }` virou `sub (hl)` seguido de
  `ld (b), a`, que guardava a diferença em vez do valor. O sccz80 compila
  certo; o build usa `-clib=new -O2`.
- **sccz80 e `uint8_t`**: em contas que misturam `uint8_t` e números
  negativos, o sccz80 pode fazer a divisão sem sinal. Em `gerar_mascaras`
  isso estragava as diagonais; ali tudo é `int16_t` explícito.
- **Desenho do display**: em C (sccz80) uma célula levava ~135.000
  T-states (2 quadros). A montagem e a cópia para a tela estão em
  `display_asm.asm`: ~18.000 T-states, e as 7 células cabem em 2 quadros. As
  máscaras de cada segmento são calculadas uma vez, em C, na inicialização.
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
  `E` é o índice do `1` (do 100) na tabela de caracteres da ROM. O
  sorteio das contas segue o simulador.
- **Fim de jogo e Siga-me**: também seguem a ROM. Depois do placar a ROM
  salta para o laço de escolha de atividade das boas-vindas (o simulador
  recomeça a mesma atividade em 3 s); o Siga-me termina com 15 notas (o
  simulador com 16) e volta ao `*`; o Memória tons grava até 31 notas.
  As notas sorteadas no Siga-me (teclas 1–9) e os tempos de espera seguem
  o simulador, que sorteia 0–9 com as notas deslocadas.
- **Gerador de respostas**: a fórmula do simulador JS
  (`getAnswerForQuestion`, em `gerador de respostas Pense Bem.txt`) dá as
  mesmas 14.850 respostas (99 livros × 150 perguntas) que as tabelas de
  `testes/pensebem_respostas.py`; `livro.c` usa a fórmula, que cabe em
  poucas linhas. Na revisão (seção 6) o simulador sorteia qualquer
  pergunta de 1 a 150; aqui vale o que se observou no aparelho real, uma
  pergunta de cada página de 5.
