# Compila servidor.exe, cliente.exe e teste_pipeline.exe em build/.
# Uso: ./scripts/compilar.ps1 [-Gtk gtk4|gtk3]
param([ValidateSet('gtk4', 'gtk3')][string]$Gtk = 'gtk4')
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot/ambiente.ps1"

$portatil = Join-Path $repositorio '.ferramentas/w64devkit/bin/gcc.exe'
$cc = if (Test-Path $portatil) { $portatil } else { (Get-Command gcc -ErrorAction Stop).Source }
if ((& $cc -dumpmachine) -notmatch 'x86_64') { throw 'Use um compilador MinGW-w64 x64 (mesma arquitetura do SDK).' }

# pkg-config devolve caminhos com espaco escapados ("Program\ Files"): separa respeitando isso.
function Get-Flags([string[]]$pacotes) {
    $saida = (& $pkgConfig --cflags --libs @pacotes) -join ' '
    if ($LASTEXITCODE -ne 0) { throw "pkg-config nao encontrou: $($pacotes -join ', ')" }
    $marca = [string][char]0x1F
    return ($saida -replace '\\ ', $marca).Split(' ', [StringSplitOptions]::RemoveEmptyEntries) |
        ForEach-Object { $_.Replace($marca, ' ') }
}

$moduloGtk = if ($Gtk -eq 'gtk4') { 'gtk4' } else { 'gtk+-3.0' }
$build = Join-Path $raiz 'build'
New-Item -ItemType Directory -Force $build | Out-Null
$src = Join-Path $raiz 'src'
$comuns = @('-std=c11', '-O2', '-Wall', '-Wextra', '-static-libgcc')

$alvos = @(
    @{ Nome = 'servidor'; Fontes = @('servidor.c', 'pipeline.c'); Pacotes = @($moduloGtk, 'gstreamer-1.0') },
    @{ Nome = 'cliente'; Fontes = @('cliente.c', 'pipeline.c'); Pacotes = @($moduloGtk, 'gstreamer-1.0') },
    @{ Nome = 'teste_pipeline'; Fontes = @('teste_pipeline.c', 'pipeline.c'); Pacotes = @('gstreamer-1.0') }
)
foreach ($alvo in $alvos) {
    $fontes = $alvo.Fontes | ForEach-Object { Join-Path $src $_ }
    $flags = Get-Flags $alvo.Pacotes
    & $cc @comuns @fontes -o (Join-Path $build "$($alvo.Nome).exe") @flags
    if ($LASTEXITCODE -ne 0) { throw "Compilacao de $($alvo.Nome) falhou." }
    Write-Host "$($alvo.Nome).exe OK"
}
Write-Host "Compilacao concluida ($Gtk, $(& $pkgConfig --modversion $moduloGtk))."
