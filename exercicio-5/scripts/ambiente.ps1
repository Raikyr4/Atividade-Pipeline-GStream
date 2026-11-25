# Localiza o SDK MinGW x64 do GStreamer (Runtime + Development). Ele ja traz GTK 4,
# compilado com o mesmo toolchain, e o pkg-config usado na compilacao.
$raiz = Split-Path $PSScriptRoot -Parent
$repositorio = Split-Path $raiz -Parent
$gstSdk = $env:GSTREAMER_1_0_ROOT_MINGW_X86_64
if (-not $gstSdk) { $gstSdk = 'C:/Program Files/gstreamer/1.0/mingw_x86_64' }
$gstSdk = $gstSdk.TrimEnd('\', '/')
if (-not (Test-Path (Join-Path $gstSdk 'include/gstreamer-1.0/gst/gst.h'))) {
    throw 'SDK GStreamer MinGW x64 nao encontrado. Instale Runtime e Development e configure GSTREAMER_1_0_ROOT_MINGW_X86_64.'
}
$env:PATH = "$(Join-Path $gstSdk 'bin');$env:PATH"
$env:PKG_CONFIG_PATH = Join-Path $gstSdk 'lib/pkgconfig'
$pkgConfig = Join-Path $gstSdk 'bin/pkg-config.exe'
