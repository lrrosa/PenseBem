<#
.SYNOPSIS
    Compila o Pense Bem com o z88dk: ZX Spectrum 48K / TK90X, MSX e Master
    System.

.DESCRIPTION
    Gera em build\zx\:
      pensebem.tap  fita com carregador BASIC (emuladores, DivMMC etc.)
      pensebem.wav  áudio da fita, para carregar num TK90X/Spectrum real
    e em build\msx\:
      pensebem.rom  cartucho de 32 KB (MSX1 ou superior, 16 KB de RAM)
    e em build\sms\:
      pensebem.sms  cartucho de 32 KB para Master System

.PARAMETER Maquina
    zx, msx, sms ou todas (padrão).

.PARAMETER Z88dk
    Pasta do z88dk. Padrão: variável de ambiente Z88DK ou G:\nethackNext\z88dk.

.PARAMETER SemWav
    Não gera o .wav do ZX (compila mais rápido).
#>
param(
    [ValidateSet('zx', 'msx', 'sms', 'todas')]
    [string]$Maquina = 'todas',
    [string]$Z88dk = $(if ($env:Z88DK) { $env:Z88DK } else { 'G:\nethackNext\z88dk' }),
    [switch]$SemWav
)

$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot

$zcc = Join-Path $Z88dk 'bin\zcc.exe'
if (-not (Test-Path $zcc)) {
    throw "zcc não encontrado em '$zcc'. Use -Z88dk <pasta> ou defina a variável Z88DK."
}
$env:ZCCCFG = (Join-Path $Z88dk 'lib\config') + '\'
$env:PATH = (Join-Path $Z88dk 'bin') + ';' + $env:PATH

# Fontes comuns (src) mais as da máquina (src\zx, src\msx ou src\sms).
function Fontes([string]$pasta) {
    foreach ($p in 'src', "src/$pasta") {
        Get-ChildItem $p -File | Where-Object { $_.Extension -in '.c', '.asm' } |
            ForEach-Object { "$p/" + $_.Name }
    }
}

function Compilar([string]$pasta, [string[]]$opcoes, [string[]]$saidas) {
    New-Item -ItemType Directory -Force "build/$pasta" | Out-Null
    Remove-Item "build/$pasta/pensebem*" -ErrorAction SilentlyContinue

    $comuns = @(
        '-vn',
        '-Isrc',                        # cabeçalhos comuns
        "-pragma-include:src/$pasta/zpragma.inc",
        '-m',                           # gera o .map
        '-o', "build/$pasta/pensebem",
        '-create-app'
    )
    & $zcc @opcoes @comuns @(Fontes $pasta)
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

    Get-ChildItem "build/$pasta" -File | Where-Object { $_.Name -in $saidas } |
        ForEach-Object { '{0,-20} {1,8:N0} bytes' -f "$pasta/$($_.Name)", $_.Length }
}

if ($Maquina -in 'zx', 'todas') {
    $opcoes = @(
        '+zx',
        '-startup=31',                  # sem stdio: o jogo desenha tudo sozinho
        # Compilador sccz80 (newlib). O zsdcc desta versão do z88dk gerou
        # código errado duas vezes (display.c), inclusive sem otimização;
        # ver "Notas técnicas" no README.
        '-clib=new', '-O2'
    )
    if (-not $SemWav) { $opcoes += '-Cz--audio' }
    Compilar 'zx' $opcoes 'pensebem.tap', 'pensebem.wav'
}

if ($Maquina -in 'msx', 'todas') {
    $opcoes = @(
        '+msx',
        '-subtype=rom',                 # cartucho em 0x4000-0xBFFF
        '-O2'                           # biblioteca clássica, sccz80
    )
    Compilar 'msx' $opcoes 'pensebem.rom'
}

if ($Maquina -in 'sms', 'todas') {
    $opcoes = @(
        '+sms',
        '-O2'                           # biblioteca clássica, sccz80
    )
    Compilar 'sms' $opcoes 'pensebem.sms'
}
