# Compila UM exemplo das pastas exercicio-N/simples/ no Windows,
# usando o SDK MinGW x64 do GStreamer (Runtime + Development).
#
# Uso (a partir da raiz do repositorio):
#   powershell -ExecutionPolicy Bypass -File scripts/compilar-simples.ps1 exercicio-3/simples/receptor.c
#   powershell -ExecutionPolicy Bypass -File scripts/compilar-simples.ps1 exercicio-5/simples/gtk_servidor.c -Gtk gtk4
#
# O executavel vai para a pasta build/ ao lado do fonte (build/ esta no .gitignore).
# Depois rode, por exemplo: .\exercicio-3\simples\build\receptor.exe 5004 200 20
param(
    [Parameter(Mandatory = $true)][string]$Arquivo,
    [ValidateSet('nenhum', 'gtk4', 'gtk3')][string]$Gtk = 'nenhum'
)
$ErrorActionPreference = 'Stop'
$repositorio = Split-Path $PSScriptRoot -Parent

# 1. Localiza o SDK (mesma regra dos scripts dos exercicios).
$gstSdk = $env:GSTREAMER_1_0_ROOT_MINGW_X86_64
if (-not $gstSdk) { $gstSdk = 'C:/Program Files/gstreamer/1.0/mingw_x86_64' }
$gstSdk = $gstSdk.TrimEnd('\', '/')
if (-not (Test-Path (Join-Path $gstSdk 'include/gstreamer-1.0/gst/gst.h'))) {
    throw 'SDK GStreamer MinGW x64 nao encontrado. Instale Runtime e Development e configure GSTREAMER_1_0_ROOT_MINGW_X86_64.'
}

# 2. Coloca as DLLs do SDK no PATH e aponta o pkg-config para os .pc do SDK.
$env:PATH = "$(Join-Path $gstSdk 'bin');$env:PATH"
$env:PKG_CONFIG_PATH = Join-Path $gstSdk 'lib/pkgconfig'
$pkgConfig = Join-Path $gstSdk 'bin/pkg-config.exe'

# 3. Compilador: w64devkit portatil do repositorio, se existir; senao o gcc do PATH (precisa ser x64).
$portatil = Join-Path $repositorio '.ferramentas/w64devkit/bin/gcc.exe'
$cc = if (Test-Path $portatil) { $portatil } else { (Get-Command gcc -ErrorAction Stop).Source }
if ((& $cc -dumpmachine) -notmatch 'x86_64') { throw 'Use um gcc MinGW-w64 x64 (mesma arquitetura do SDK).' }

# 4. Pacotes do pkg-config: sempre gstreamer-1.0; GTK so para os exemplos com interface.
$pacotes = @('gstreamer-1.0')
if ($Gtk -eq 'gtk4') { $pacotes += 'gtk4' }
if ($Gtk -eq 'gtk3') { $pacotes += 'gtk+-3.0' }

# pkg-config devolve "Program\ Files" com a barra antes do espaco: separa respeitando isso.
$texto = (& $pkgConfig --cflags --libs @pacotes) -join ' '
if ($LASTEXITCODE -ne 0) { throw "pkg-config nao encontrou: $($pacotes -join ', ')" }
$marca = [string][char]0x1F
$flags = ($texto -replace '\\ ', $marca).Split(' ', [StringSplitOptions]::RemoveEmptyEntries) |
    ForEach-Object { $_.Replace($marca, ' ') }

# 5. Compila.
$fonte = (Resolve-Path $Arquivo).Path
$pastaBuild = Join-Path (Split-Path $fonte -Parent) 'build'
New-Item -ItemType Directory -Force $pastaBuild | Out-Null
$exe = Join-Path $pastaBuild ([IO.Path]::GetFileNameWithoutExtension($fonte) + '.exe')
& $cc -std=c11 -Wall -Wextra $fonte -o $exe @flags
if ($LASTEXITCODE -ne 0) { throw 'Compilacao falhou.' }
Write-Host "OK: $exe"
# Este script roda em outro processo: o PATH acima nao vale para o seu terminal.
Write-Host "Antes de executar, no seu terminal: `$env:PATH = '$(Join-Path $gstSdk 'bin');' + `$env:PATH"
