# Abre cliente e servidor com --iniciar e salva uma imagem de cada janela em evidencias/.
# O cliente abre primeiro; o servidor entra -AtrasoServidor segundos depois.
param([int]$AtrasoServidor = 4, [int]$Espera = 6)
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot/ambiente.ps1"
$ev = Join-Path $raiz 'evidencias'
New-Item -ItemType Directory -Force $ev | Out-Null

Add-Type -AssemblyName System.Drawing
Add-Type @'
using System;
using System.Runtime.InteropServices;
public static class Janela {
    [StructLayout(LayoutKind.Sequential)] public struct RECT { public int L, T, R, B; }
    [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
    [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h, IntPtr hdc, uint flags);
    [DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr h, IntPtr after, int x, int y, int w, int hh, uint f);
    [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
}
'@
[Janela]::SetProcessDPIAware() | Out-Null  # coordenadas reais com escala de tela acima de 100%

function Save-Janela($processo, $arquivo) {
    $processo.Refresh()
    $h = $processo.MainWindowHandle
    if ($h -eq [IntPtr]::Zero) { Write-Warning "Janela de $($processo.ProcessName) nao encontrada."; return }
    $r = New-Object Janela+RECT
    [Janela]::GetWindowRect($h, [ref]$r) | Out-Null
    $bmp = New-Object System.Drawing.Bitmap ($r.R - $r.L), ($r.B - $r.T)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $hdc = $g.GetHdc()
    [Janela]::PrintWindow($h, $hdc, 2) | Out-Null   # 2 = PW_RENDERFULLCONTENT (conteudo acelerado)
    $g.ReleaseHdc($hdc); $g.Dispose()
    $bmp.Save($arquivo, [System.Drawing.Imaging.ImageFormat]::Png); $bmp.Dispose()
    Write-Host "Salvo $arquivo"
}

$total = $AtrasoServidor + $Espera + 4
$cliente = Start-Process (Join-Path $raiz 'build/cliente.exe') -ArgumentList '--iniciar', "--encerrar-apos=$total" `
    -RedirectStandardOutput (Join-Path $ev 'gui_cliente.txt') -RedirectStandardError (Join-Path $env:TEMP 'cliente_err.txt') -PassThru
Start-Sleep -Seconds $AtrasoServidor
$servidor = Start-Process (Join-Path $raiz 'build/servidor.exe') -ArgumentList '--iniciar', "--encerrar-apos=$($Espera + 2)" `
    -RedirectStandardOutput (Join-Path $ev 'gui_servidor.txt') -RedirectStandardError (Join-Path $env:TEMP 'servidor_err.txt') -PassThru
Start-Sleep -Seconds $Espera
$servidor.Refresh(); $cliente.Refresh()
[Janela]::SetWindowPos($servidor.MainWindowHandle, [IntPtr]::Zero, 0, 0, 0, 0, 0x0001 -bor 0x0004) | Out-Null
[Janela]::SetWindowPos($cliente.MainWindowHandle, [IntPtr]::Zero, 520, 0, 0, 0, 0x0001 -bor 0x0004) | Out-Null
Start-Sleep -Milliseconds 800
Save-Janela $servidor (Join-Path $ev 'gui_servidor.png')
Save-Janela $cliente (Join-Path $ev 'gui_cliente.png')
$cliente.WaitForExit(($total + 5) * 1000) | Out-Null
