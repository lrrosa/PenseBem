<#
.SYNOPSIS
    Compila o Pense Bem para ZX Spectrum 48K / TK90X com o z88dk.

.DESCRIPTION
    Gera em build\:
      pensebem.tap  fita com carregador BASIC (emuladores, DivMMC etc.)
      pensebem.wav  áudio da fita, para carregar num TK90X/Spectrum real

.PARAMETER Z88dk
    Pasta do z88dk. Padrão: variável de ambiente Z88DK ou G:\nethackNext\z88dk.

.PARAMETER SemWav
    Não gera o .wav (compila mais rápido).
#>
param(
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

New-Item -ItemType Directory -Force build | Out-Null
Remove-Item build\pensebem* -ErrorAction SilentlyContinue

$fontes = Get-ChildItem src -File | Where-Object { $_.Extension -in '.c', '.asm' } |
    ForEach-Object { 'src/' + $_.Name }

$opcoes = @(
    '+zx', '-vn',
    '-startup=31',                  # sem stdio: o jogo desenha tudo sozinho
    # Compilador sccz80 (newlib). O zsdcc desta versão do z88dk gerou
    # código errado duas vezes (display.c), inclusive sem otimização;
    # ver "Notas técnicas" no README.
    '-clib=new', '-O2',
    '-pragma-include:src/zpragma.inc',
    '-m',                           # gera o .map
    '-o', 'build/pensebem',
    '-create-app'
)
if (-not $SemWav) { $opcoes += '-Cz--audio' }

& $zcc @opcoes @fontes
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Get-ChildItem build -File -Include pensebem.tap, pensebem.wav -Recurse |
    ForEach-Object { '{0,-16} {1,8:N0} bytes' -f $_.Name, $_.Length }
