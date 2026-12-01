# Exercício 5 - versões simples para a prova

Streaming de **vídeo** H.264 em MPEG-TS sobre UDP, linha de comando e com interface GTK. Código completo: [`../src/`](../src/) (`pipeline.c`, `servidor.c`, `cliente.c`). Análise de desempenho: [`../docs/parte1-analise.md`](../docs/parte1-analise.md).

> **Atenção:** mesmas pipelines e funções do exercício original (testado com GTK 4 no Windows), mas estes arquivos **não foram compilados nesta máquina**. Compile antes da prova.

| Arquivo | O que mostra |
|---|---|
| [video_transmissor.c](video_transmissor.c) | `videotestsrc` -> `x264enc` -> `h264parse` -> `mpegtsmux` -> `udpsink`, com os 4 ajustes da Parte 1 |
| [video_receptor.c](video_receptor.c) | `udpsrc` (caps MPEG-TS) -> `tsdemux` (pad dinâmico) -> `avdec_h264` -> tela. Mede tempo até o 1º pacote e o 1º quadro com probes |
| [gtk_servidor.c](gtk_servidor.c) | Janela GTK: IP, porta, resolução, bitrate, Iniciar/Interromper, estado. `gst_bus_add_watch` no loop da GTK |
| [gtk_cliente.c](gtk_cliente.c) | Janela GTK do receptor: porta, latência, estado em etapas (probes + `g_idle_add`), aviso de timeout |

## Compilar

Linux:

```bash
mkdir -p build
gcc video_transmissor.c -o build/video_transmissor $(pkg-config --cflags --libs gstreamer-1.0)
gcc video_receptor.c -o build/video_receptor $(pkg-config --cflags --libs gstreamer-1.0)
gcc gtk_servidor.c -o build/gtk_servidor $(pkg-config --cflags --libs gtk+-3.0 gstreamer-1.0)
gcc gtk_cliente.c -o build/gtk_cliente $(pkg-config --cflags --libs gtk+-3.0 gstreamer-1.0)
```

(troque `gtk+-3.0` por `gtk4` se a máquina tiver GTK 4.)

Windows, da raiz do repositório (o SDK do GStreamer 1.28 já traz GTK 4):

```powershell
powershell -ExecutionPolicy Bypass -File scripts/compilar-simples.ps1 exercicio-5/simples/gtk_servidor.c -Gtk gtk4
```

```powershell
powershell -ExecutionPolicy Bypass -File scripts/compilar-simples.ps1 exercicio-5/simples/gtk_cliente.c -Gtk gtk4
```

```powershell
$env:PATH = "$env:GSTREAMER_1_0_ROOT_MINGW_X86_64\bin;" + $env:PATH
```

Teste rápido: abra o cliente (ou `video_receptor 5000 200`), depois o servidor (ou `video_transmissor 127.0.0.1 5000`). O VLC também recebe em `udp://@:5000`.

## Pipelines

```text
TX: videotestsrc is-live=true ! video/x-raw,width=640,height=360,framerate=25/1 ! videoconvert
      ! x264enc bitrate=500 speed-preset=ultrafast tune=zerolatency key-int-max=25
      ! h264parse config-interval=-1 ! mpegtsmux alignment=7 ! udpsink host=IP port=5000 sync=false

RX: udpsrc port=5000 caps="video/mpegts,systemstream=true,packetsize=188"
      ! tsdemux latency=200 ! queue ! h264parse ! avdec_h264 ! videoconvert ! autovideosink
```

## Por que cada ajuste (resultado medido na Parte 1)

| Ajuste | Problema que resolve | Medido |
|---|---|---|
| `key-int-max=25` | Sem ele o x264 gera um IDR a cada 250 quadros (10 s). Quem entra no meio espera o próximo IDR para ver imagem | 1º quadro: **7,03 s -> 1,09 s** |
| `config-interval=-1` | Repete SPS/PPS antes de cada IDR (decodificador precisa deles para começar) | Sozinho não muda; ajuda junto com `key-int-max` |
| `tune=zerolatency` | Sem ele o x264 segura ~11 quadros (lookahead) | Latência de codificação: **~2 ms -> ~439 ms** sem ele |
| `alignment=7` | 7 x 188 = 1316 bytes por datagrama, cabe na MTU (1500) | Latência TX 10,5 -> 1,4 ms |
| `sync=false` | O `udpsink` não espera o relógio para enviar | Menos atraso no envio |
| `tsdemux latency=200` | Padrão é 700 ms de espera no demux | Latência RX **~755 -> ~258 ms** |

Conclusão do exercício: o "não aparece vídeo" era **GOP longo** (falta de quadro-chave), não falta de FPS. Quando aparecia, o FPS era 25 nos dois casos.

## Como adaptar

| Pedido | O que mudar |
|---|---|
| Webcam em vez de imagem de teste | `autovideosrc` (ou `v4l2src` / `mfvideosrc`) no lugar de `videotestsrc` |
| Vídeo de arquivo | `uridecodebin uri=file:///...` + `videoconvert` (o parse liga o pad dinâmico) |
| RTP em vez de MPEG-TS | TX: `x264enc ... ! rtph264pay config-interval=-1 pt=96 ! udpsink`. RX: `udpsrc caps="application/x-rtp,media=video,encoding-name=H264,clock-rate=90000,payload=96" ! rtpjitterbuffer ! rtph264depay ! h264parse ! avdec_h264 ! videoconvert ! autovideosink` |
| Mostrar FPS no cliente | `fpsdisplaysink` no lugar de `autovideosink` |
| Áudio junto | Ramo `audiotestsrc ! audioconvert ! avenc_aac ! queue ! mux.` com `mpegtsmux name=mux` |
| Campo de FPS na janela | Mais um `gtk_spin_button_new_with_range(1, 60, 1)` e usar o valor no `g_strdup_printf` (e em `key-int-max`) |
| Mostrar taxa enviada | `g_timeout_add_seconds(1, ...)` lendo `bytes-served` (guint64) do `udpsink` com `g_object_get` |
| Escolher padrão (ball, smpte, snow) | Outro `GtkComboBoxText` e `pattern=%s` no texto |

## GTK 3 x GTK 4 (as únicas diferenças usadas aqui)

| Ação | GTK 3 | GTK 4 |
|---|---|---|
| Pôr widget na janela | `gtk_container_add` | `gtk_window_set_child` |
| Ler texto de GtkEntry | `gtk_entry_get_text` | `gtk_editable_get_text` |
| Mostrar janela | `gtk_widget_show_all` | `gtk_window_present` |
| Pôr widget numa GtkBox | `gtk_box_pack_start` | `gtk_box_append` |

O resto (`GtkGrid`, `GtkLabel`, `GtkEntry`, `GtkSpinButton`, `GtkButton`, `GtkComboBoxText`, `g_signal_connect`, `GtkApplication`) é igual.

## Pontos para explicar

- **Nada bloqueante nos callbacks**: `gst_element_set_state` retorna na hora; erros chegam pelo bus (`gst_bus_add_watch`), no mesmo loop da GTK.
- **PLAYING não é vídeo na tela**: o receptor pode estar em PLAYING recebendo pacotes e ainda sem IDR para decodificar.
- **Threads**: probes rodam na thread de streaming; para mexer na janela, `g_idle_add`.
- **Liberação**: Interromper e fechar a janela levam a pipeline a NULL, fazem `unref` e removem a vigia do bus.
- **MPEG-TS**: contêiner de transmissão com pacotes fixos de 188 bytes; o receptor pode entrar a qualquer momento (lê PAT/PMT, espera IDR).
