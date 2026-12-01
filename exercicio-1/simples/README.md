# Exercício 1 - versões simples para a prova

Códigos curtos, em C, com comentários linha a linha. Servem de ponto de partida para adaptar na prova. O código completo da atividade continua em [`../src/principal.cpp`](../src/principal.cpp).

> **Atenção:** estes arquivos foram escritos com as mesmas funções e elementos já usados (e testados) nos exercícios das aulas, mas **não foram compilados nesta máquina** (sem GStreamer/gcc instalados aqui). Compile um por um antes da prova para conferir.

| Arquivo | O que mostra |
|---|---|
| [01_esqueleto.c](01_esqueleto.c) | Os 6 passos de todo programa: `gst_init`, montar, configurar, PLAYING, esperar ERROR/EOS no bus, NULL + unref |
| [02_elementos_na_mao.c](02_elementos_na_mao.c) | A mesma pipeline com `gst_element_factory_make`, `gst_bin_add_many`, `gst_element_link_many`, `g_object_set` e `GstCaps` |
| [03_video_dois_ramos.c](03_video_dois_ramos.c) | Versão curta do exercício: arquivo, `uridecodebin` + `pad-added`, `tee` com dois ramos (original e 320x180 / 10 fps / cinza) |
| [04_probe_contar_quadros.c](04_probe_contar_quadros.c) | Pad probe: contar quadros, ler PTS e calcular o FPS real |

## Compilar

Linux (pacote `libgstreamer1.0-dev` + `pkg-config`), dentro desta pasta:

```bash
mkdir -p build
gcc 01_esqueleto.c -o build/01_esqueleto $(pkg-config --cflags --libs gstreamer-1.0)
./build/01_esqueleto
```

Windows (SDK MinGW x64 do GStreamer), a partir da **raiz do repositório**:

```powershell
powershell -ExecutionPolicy Bypass -File scripts/compilar-simples.ps1 exercicio-1/simples/03_video_dois_ramos.c
```

```powershell
$env:PATH = "$env:GSTREAMER_1_0_ROOT_MINGW_X86_64\bin;" + $env:PATH
```

```powershell
.\exercicio-1\simples\build\03_video_dois_ramos.exe exercicio-1\midia\exemplo.webm
```

Se compilar como C++ (`g++`), o código já usa casts explícitos (`(GstMessageType)(A | B)`, `(GstElement *)dados`), que o C++ exige.

## Pipeline do exemplo 03

```text
                                             +-> queue -> videoconvert -> autovideosink             (original)
uridecodebin ~~> queue -> videoconvert -> tee
  (pad dinâmico)                             +-> queue -> videoscale -> videorate -> videoconvert
                                                 -> GRAY8, 320x180, 10/1 -> videoconvert -> autovideosink (processado)
```

Mesma ideia em linha de comando, para testar rápido:

```bash
gst-launch-1.0 uridecodebin uri=file:///caminho/video.mp4 ! videoconvert ! tee name=t \
  t. ! queue ! videoconvert ! autovideosink \
  t. ! queue ! videoscale ! videorate ! videoconvert ! video/x-raw,format=GRAY8,width=320,height=180,framerate=10/1 ! videoconvert ! autovideosink
```

## Como adaptar (ideias que podem cair)

| Pedido | O que mudar |
|---|---|
| Outra resolução / FPS | Valores do capsfilter (`width`, `height`, `framerate=N/1`) |
| Imagem de teste em vez de arquivo | Trocar `uridecodebin` por `videotestsrc pattern=smpte` (não precisa de pad-added) |
| Webcam | `autovideosrc` (ou `v4l2src` no Linux, `mfvideosrc` / `ksvideosrc` no Windows) |
| Inverter / girar | `videoflip method=horizontal-flip` ou `rotate-180` |
| Texto na tela | `textoverlay text="Ola"` antes do sink |
| Mostrar FPS | `fpsdisplaysink` no lugar de `autovideosink` |
| Sem janela (teste) | `fakesink` |
| Terceiro ramo | Mais um `divisor. ! queue ! ...` |
| Salvar um ramo em arquivo | `... ! x264enc ! h264parse ! mp4mux ! filesink location=saida.mp4` (precisa de EOS para fechar o arquivo) |

## Pontos para explicar

- **Pad dinâmico**: `uridecodebin`/`decodebin` só criam o pad de saída depois de ler o arquivo. Por isso a ligação é feita no callback `pad-added`, conferindo as caps (`video/x-raw`).
- **`tee` precisa de `queue` em cada ramo**: o `queue` é uma fronteira de thread. Sem ele, um sink que espera o relógio bloqueia o outro ramo.
- **capsfilter não converte**: ele só restringe o formato. Quem converte é `videoscale` (resolução), `videorate` (FPS, descartando ou repetindo quadros) e `videoconvert` (formato de cor).
- **Bus x pads**: mensagens de controle (erro, EOS, estado) vão pelo bus; os quadros vão pelos pads.
- **Estados**: NULL -> READY -> PAUSED (preroll: primeiro quadro pronto) -> PLAYING. Voltar a NULL libera recursos.
