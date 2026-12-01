# Exercício 3 - versões simples para a prova

Streaming de áudio com RTP sobre UDP (PCMU / G.711 mu-law). Código completo da atividade: [`../src/principal.cpp`](../src/principal.cpp).

> **Atenção:** escritos com as mesmas pipelines e funções do exercício original (que foi testado), mas **não compilados nesta máquina**. Compile antes da prova.

| Arquivo | O que mostra |
|---|---|
| [transmissor.c](transmissor.c) | Tom de 440 Hz -> 8 kHz mono -> `mulawenc` -> `rtppcmupay` -> `udpsink`. IP e porta por argumento |
| [receptor.c](receptor.c) | `udpsrc` com caps RTP -> `rtpjitterbuffer` -> `rtppcmudepay` -> `mulawdec` -> alto-falante. Imprime as estatísticas no fim |

Os dois usam o laço de bus com espera de 1 s (`gst_bus_timed_pop_filtered(bus, GST_SECOND, ...)`), que permite parar depois de N segundos.

## Compilar e testar na mesma máquina

Linux, nesta pasta:

```bash
mkdir -p build
gcc transmissor.c -o build/transmissor $(pkg-config --cflags --libs gstreamer-1.0)
gcc receptor.c -o build/receptor $(pkg-config --cflags --libs gstreamer-1.0)
./build/receptor 5004 200 20      # terminal 1 (primeiro)
./build/transmissor 127.0.0.1 5004 15   # terminal 2
```

Windows, da raiz do repositório (um comando por vez):

```powershell
powershell -ExecutionPolicy Bypass -File scripts/compilar-simples.ps1 exercicio-3/simples/transmissor.c
```

```powershell
powershell -ExecutionPolicy Bypass -File scripts/compilar-simples.ps1 exercicio-3/simples/receptor.c
```

```powershell
$env:PATH = "$env:GSTREAMER_1_0_ROOT_MINGW_X86_64\bin;" + $env:PATH
```

```powershell
.\exercicio-3\simples\build\receptor.exe 5004 200 20
```

```powershell
.\exercicio-3\simples\build\transmissor.exe 127.0.0.1 5004 15
```

Entre duas máquinas: no transmissor use o IP do receptor (`ipconfig` / `ip addr`) e libere a porta UDP no firewall do receptor.

## Pipelines

```text
TX: audiotestsrc is-live=true ! audioconvert ! audioresample ! audio/x-raw,rate=8000,channels=1
      ! mulawenc ! rtppcmupay pt=0 ! udpsink host=IP port=5004

RX: udpsrc port=5004 caps="application/x-rtp,media=audio,clock-rate=8000,encoding-name=PCMU,payload=0"
      ! rtpjitterbuffer latency=200 do-lost=true ! rtppcmudepay ! mulawdec
      ! audioconvert ! audioresample ! autoaudiosink
```

Testar só com `gst-launch-1.0` (sem compilar):

```bash
gst-launch-1.0 udpsrc port=5004 caps="application/x-rtp,media=audio,clock-rate=8000,encoding-name=PCMU,payload=0" ! rtpjitterbuffer latency=200 ! rtppcmudepay ! mulawdec ! audioconvert ! autoaudiosink
gst-launch-1.0 audiotestsrc is-live=true ! audioconvert ! audioresample ! audio/x-raw,rate=8000,channels=1 ! mulawenc ! rtppcmupay ! udpsink host=127.0.0.1 port=5004
```

O VLC também recebe: `rtp://@:5004` (PCMU payload 0 é tipo estático, dispensa SDP).

## Como adaptar

| Pedido | O que mudar no TX | O que mudar no RX |
|---|---|---|
| Microfone | `autoaudiosrc` no lugar de `audiotestsrc ...` | nada |
| Bipe (perceber atraso) | `audiotestsrc is-live=true wave=ticks` | nada |
| Pacotes de 20 ms | `rtppcmupay max-ptime=20000000` (ns) | nada |
| G.711 A-law | `alawenc ! rtppcmapay` | caps `encoding-name=PCMA,payload=8` + `rtppcmadepay ! alawdec` |
| Opus (melhor qualidade) | `audioresample ! opusenc ! rtpopuspay` | caps `encoding-name=OPUS,clock-rate=48000,payload=96` + `rtpopusdepay ! opusdec` |
| L16 (PCM sem compressão) | `audio/x-raw,format=S16BE,rate=8000,channels=1 ! rtpL16pay` | caps `encoding-name=L16,clock-rate=8000,channels=1,payload=96` + `rtpL16depay` |
| Testar sem alto-falante | nada | `fakesink sync=true` no lugar de `autoaudiosink` |
| Simular rede ruim | `... ! netsim delay-probability=0.3 max-delay=120 drop-probability=0.01 ! udpsink` | nada |

## Pontos para explicar

- **PCMU** = G.711 mu-law: 8000 amostras/s x 8 bits = **64 kbit/s**. Compressão logarítmica (mais resolução para sons fracos).
- **RTP** acrescenta número de sequência (detectar perda e reordenar), timestamp (tocar no ritmo certo) e SSRC (identificar a fonte). O UDP só entrega datagramas.
- **Caps no udpsrc**: UDP não descreve o conteúdo; o receptor declara o formato e ele precisa bater com o transmissor.
- **`latency` do jitter buffer** é a margem de espera, não a latência fim a fim. Maior = menos cortes e mais atraso.
- **Estatísticas**: `num-pushed` (entregues), `num-lost` (nunca chegaram), `num-late` (chegaram tarde demais e foram descartados), `avg-jitter`.
- **Na mesma máquina (127.0.0.1)** quase não há jitter: 50 ms e 500 ms dão o mesmo resultado. A diferença aparece com rede real ou `netsim` (veja exercício 4).
