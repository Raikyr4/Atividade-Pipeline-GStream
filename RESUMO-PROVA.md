# Resumo para a prova - Sistemas Multimídia

Resumo de tudo que cai, em ordem. Detalhes em [`teoria/`](teoria/README.md). Códigos de partida em `exercicio-N/simples/`.

**Prova prática**: aplicação em C/C++ com GStreamer, consulta só aos repositórios do GitHub, **sem IA**. Estratégia: partir de um arquivo de `simples/` parecido com o pedido, adaptar a pipeline, compilar cedo e compilar sempre.

---

## 1. Som e áudio digital

- Som = onda de pressão. **Frequência** (Hz) = tom; **amplitude** (dB) = volume. Audição: 20 Hz a 20 kHz. Voz: 300 Hz a 3,4 kHz.
- Digitalizar = **amostragem** (discretiza o tempo) + **quantização** (discretiza a amplitude).
- **Nyquist**: fs > 2 x fmax. Acima de fs/2 ocorre **aliasing** (5 kHz amostrado a 8 kHz vira 3 kHz). Filtro anti-aliasing antes do A/D.
- Taxas: 8 kHz (telefone), 16 kHz (voz HD), 44,1 kHz (CD), 48 kHz (vídeo/Opus).
- **Bits por amostra**: 2^N níveis, ~**6 dB por bit** (8 bits ~48 dB, 16 bits ~96 dB). Menos bits = mais ruído de quantização.
- **PCM** = amostras sem compressão (`audio/x-raw`, WAV). Parâmetros: taxa, bits, canais, formato (`S16LE`, `U8`, `F32LE`).

```text
taxa PCM = taxa_amostragem x bits x canais
CD:       44100 x 16 x 2 = 1.411.200 bit/s   (1 min ~ 10,6 MB)
Telefone:  8000 x  8 x 1 =    64.000 bit/s
```

- **Compressão sem perda** (FLAC, ALAC): volta idêntico, ~50-60%.
- **Com perda** (MP3, AAC, Vorbis, Opus): modelo **psicoacústico** (mascaramento em frequência e no tempo), ~10x menor.
- **G.711**: PCMU (mu-law, PT 0) e PCMA (A-law, PT 8), 8 kHz, 8 bits logarítmico, 64 kbit/s, latência quase zero.
- Mais compressão = menos banda, porém mais CPU, mais latência e mais sensível a perdas.
- **Codec** (como codifica: AAC, H.264, PCM) x **contêiner** (onde guarda as faixas: MP4, MOV, MKV, WAV, MPEG-TS). `mp4mux` não aceita PCM; MOV aceita.

## 2. Streaming multimídia

- Reproduzir **enquanto chega**. Sob demanda (HTTP/TCP: HLS, DASH), ao vivo, interativo (RTP/UDP, < ~150 ms).

```text
captura -> pré-proc. -> CODIFICA -> EMPACOTA -> TRANSMITE ~~rede~~> RECEBE -> jitter buffer -> DESEMPACOTA -> DECODIFICA -> exibe (relógio)
audiotestsrc  audioresample  mulawenc  rtppcmupay  udpsink          udpsrc   rtpjitterbuffer  rtppcmudepay   mulawdec    autoaudiosink
videotestsrc  videoconvert   x264enc   mpegtsmux   udpsink          udpsrc   tsdemux(latency) tsdemux        avdec_h264  autovideosink
```

- Vídeo bruto 640x360 I420 25 fps = 640 x 360 x 1,5 x 25 = 8,64 MB/s (~69 Mbit/s). H.264 a 500 kbit/s ~138x menor.
- **YUV 4:2:0 (I420)**: cor em 1/4 da resolução, 1,5 byte/pixel. RGB = 3; GRAY8 = 1.
- Compressão de vídeo: redundância **espacial** (DCT, como JPEG) e **temporal** (compensação de movimento).
- Quadros **I** (independente; **IDR** permite começar a decodificar), **P** (usa anteriores), **B** (usa anteriores e futuros, mais latência).
- **GOP** = do I até o próximo I. `key-int-max` limita. GOP longo: melhor compressão, mas espera maior para quem entra e erro dura mais.
- **SPS/PPS**: configuração do H.264; `h264parse config-interval=-1` repete antes de cada IDR.
- **MPEG-TS**: contêiner de transmissão, pacotes de **188 bytes**, PAT/PMT; `alignment=7` = 1316 bytes por datagrama (cabe na MTU 1500).
- Receptor precisa saber o formato: **caps** no `udpsrc` ou **SDP**.
- Sincronização por **PTS** e relógio da pipeline (lip sync). Sink com `sync=true` espera o relógio.

## 3. UDP e RTP

**UDP** (cabeçalho 8 bytes: portas origem/destino, comprimento, checksum): sem conexão, sem garantia de entrega/ordem, sem retransmissão, sem controle de congestionamento. Suporta multicast.

**Por que UDP e não TCP no tempo real**: retransmissão chega tarde demais; entrega em ordem causa *head-of-line blocking* (uma perda trava tudo); controle de congestionamento derruba a taxa; handshake atrasa. Melhor perder 20 ms do que atrasar tudo.

**RTP** (RFC 3550, sobre UDP), cabeçalho fixo **12 bytes**:

| Campo | Para que |
|---|---|
| V=2, P, X, CC | versão, padding, extensão, nº de CSRC |
| **M** marker | fim de quadro de vídeo / início de fala |
| **PT** payload type (7 bits) | codec: 0 PCMU, 8 PCMA, 96-127 dinâmicos (via SDP) |
| **Sequência** (16 bits) | detectar **perda** e **reordenar** |
| **Timestamp** (32 bits) | ritmo de reprodução e **jitter**; em unidades do clock-rate (áudio = taxa; vídeo = 90000) |
| **SSRC** (32 bits) | identificar a fonte |

- PCMU 20 ms por pacote: sequência +1, timestamp **+160**, payload 160 bytes.
- **Overhead**: 160 + 12 (RTP) + 8 (UDP) + 20 (IP) = 200 bytes x 50/s = **80 kbit/s** na rede para 64 kbit/s de áudio.
- **RTCP** (porta RTP+1, <= 5% da banda): SR (enviados + relação com relógio real, sincroniza áudio/vídeo), RR (fração perdida, jitter).
- **Payloader** (`rtppcmupay`) põe cabeçalho e divide pela MTU; **depayloader** (`rtppcmudepay`) remove e remonta.
- Caps de recepção PCMU: `application/x-rtp,media=audio,clock-rate=8000,encoding-name=PCMU,payload=0`.
- Relacionados: SDP (descreve sessão), RTSP (controle PLAY/PAUSE), SIP (chamadas VoIP), SRTP (criptografado), WebRTC.
- Firewall do receptor precisa liberar UDP na porta. Wi-Fi da faculdade pode isolar clientes: use hotspot ou cabo.

## 4. Latência, jitter, buffering e perda

- **Latência** = atraso total (captura + codificação + empacotamento + rede + buffer + decodificação + apresentação). Conversa boa: até ~150 ms (ITU-T G.114).
- **Jitter** = **variação** do atraso entre pacotes (não é o atraso). Causa: filas nos roteadores, Wi-Fi. RFC 3550: `J = J + (|D| - J)/16`.
- **Jitter buffer**: segura pacotes por `latency` ms, reordena, entrega no ritmo. Chegou tarde = descartado (`num-late`). Nunca chegou = `num-lost`.
- **Troca**: buffer grande = menos cortes, mais atraso. Buffer pequeno = menos atraso, mais cortes. **Não recupera perda.**
- **Perda**: congestionamento, enlace ruim, buffer cheio, atraso além do prazo. Detectada pela **lacuna na sequência**. Áudio: clique/corte. Vídeo: artefato que se propaga até o próximo I.
- Contra perda: **ocultação** (PLC), **FEC** (redundância), **retransmissão** seletiva (NACK, se RTT pequeno), intercalação, pacotes menores, mais IDR, reduzir bitrate.

**Resultados dos exercícios (citar na prova):**

| Exercício 4 | Buffer | Perda | num-late | Latência |
|---|---:|---:|---:|---:|
| loopback | 50 ms | 0% | 0 | 70 ms |
| loopback | 500 ms | 0% | 0 | 520 ms |
| loopback + netsim (0-120 ms, 1% drop) | 50 ms | 26,8% | 263 | 70 ms |
| loopback + netsim | 500 ms | 1,4% | 0 | 520 ms |

| Exercício 5 | Antes | Depois |
|---|---:|---:|
| 1º quadro com receptor entrando depois (`key-int-max=25`) | ~7 s | ~1,1 s |
| Latência de codificação sem / com `tune=zerolatency` | ~439 ms | ~2 ms |
| Latência do receptor, `tsdemux latency` 700 -> 200 ms | ~755 ms | ~258 ms |

Conclusão do 5: "sem vídeo" era falta de quadro-chave (GOP de 250), não FPS baixo.

## 5. Pipelines (GStreamer)

- **Elemento** (bloco), **pad** (porta src/sink), **caps** (formato), **buffer** (dados + PTS), **bin** (contém elementos), **pipeline** (bin com relógio e bus), **bus** (mensagens para a aplicação), **evento** (EOS, seek, no fluxo), **query** (latência, duração).
- **Pads**: *always* (`get_static_pad`), *sometimes* (`pad-added`: `decodebin`, `uridecodebin`, `tsdemux`), *request* (`request_pad_simple`: `tee`, `qtmux`).
- **Estados**: NULL -> READY -> PAUSED (preroll, 1º buffer no sink) -> PLAYING. `set_state` pode voltar ASYNC. Fonte ao vivo não faz preroll. Terminar em NULL antes do unref.
- **capsfilter não converte**, só restringe. Convertem: `videoconvert` (cor), `videoscale` (tamanho), `videorate` (fps), `audioconvert` (formato/canais), `audioresample` (taxa). Erro `not-negotiated` = faltou conversor.
- **queue** = nova thread. **tee** = um `queue` por ramo, senão trava.
- **EOS** fecha arquivos (muxer grava índice). `gst-launch-1.0 -e`.
- Bus: `gst_bus_timed_pop_filtered` (bloqueante, linha de comando) x `gst_bus_add_watch` + `GMainLoop` (eventos, GUI).
- Probes: `gst_pad_add_probe(... BUFFER ...)`; retornos OK / DROP / REMOVE. Rodam na thread de streaming: GUI só com `g_idle_add`.
- Ferramentas: `gst-launch-1.0 -v`, `gst-inspect-1.0 elemento` (propriedades e tipos), `gst-discoverer-1.0 arquivo`, `GST_DEBUG=3`.

## 6. Prática: os 6 passos de todo programa

```c
gst_init(&argc, &argv);                                          // 1 iniciar
GstElement *p = gst_parse_launch("a ! b ! c", &erro);            // 2 montar (ou factory_make + bin_add_many + link_many)
GstElement *e = gst_bin_get_by_name(GST_BIN(p), "nome");         // 3 configurar
g_object_set(e, "port", 5004, NULL); gst_object_unref(e);
gst_element_set_state(p, GST_STATE_PLAYING);                     // 4 tocar
msg = gst_bus_timed_pop_filtered(bus, GST_CLOCK_TIME_NONE,       // 5 esperar ERROR/EOS
          (GstMessageType)(GST_MESSAGE_ERROR | GST_MESSAGE_EOS));
gst_element_set_state(p, GST_STATE_NULL); gst_object_unref(p);   // 6 liberar
```

Compilar: `gcc x.c -o x $(pkg-config --cflags --libs gstreamer-1.0)` (+ `gtk+-3.0` para GUI). Windows: `scripts/compilar-simples.ps1 x.c`.

**Pipelines prontas para adaptar:**

```text
Vídeo teste:   videotestsrc pattern=ball ! video/x-raw,width=640,height=360,framerate=25/1 ! videoconvert ! autovideosink
Arquivo:       uridecodebin uri=file:///... ! videoconvert ! autovideosink
Dois ramos:    ... ! tee name=t  t. ! queue ! ...  t. ! queue ! videoscale ! videorate ! videoconvert ! video/x-raw,format=GRAY8,width=320,height=180,framerate=10/1 ! ...
WAV:           audiotestsrc num-buffers=N ! audioconvert ! audio/x-raw,format=S16LE,rate=44100,channels=2 ! wavenc ! filesink location=a.wav
MOV:           filesrc ! decodebin name=d  qtmux name=m ! filesink  d. ! videoconvert ! x264enc ! h264parse ! queue ! m.  d. ! audioconvert ! audioresample ! audio/x-raw,... ! queue ! m.
Áudio TX:      audiotestsrc is-live=true ! audioconvert ! audioresample ! audio/x-raw,rate=8000,channels=1 ! mulawenc ! rtppcmupay max-ptime=20000000 ! udpsink host=IP port=5004
Áudio RX:      udpsrc port=5004 caps="application/x-rtp,media=audio,clock-rate=8000,encoding-name=PCMU,payload=0" ! rtpjitterbuffer latency=200 ! rtppcmudepay ! mulawdec ! audioconvert ! audioresample ! autoaudiosink
Vídeo TX:      videotestsrc is-live=true ! video/x-raw,width=640,height=360,framerate=25/1 ! videoconvert ! x264enc tune=zerolatency speed-preset=ultrafast bitrate=500 key-int-max=25 ! h264parse config-interval=-1 ! mpegtsmux alignment=7 ! udpsink host=IP port=5000 sync=false
Vídeo RX:      udpsrc port=5000 caps="video/mpegts,systemstream=true,packetsize=188" ! tsdemux latency=200 ! queue ! h264parse ! avdec_h264 ! videoconvert ! autovideosink
```

**Onde está cada coisa:**

| Preciso de... | Arquivo |
|---|---|
| Esqueleto / elementos na mão | `exercicio-1/simples/01_esqueleto.c`, `02_elementos_na_mao.c` |
| `pad-added` + `tee` | `exercicio-1/simples/03_video_dois_ramos.c` |
| Probe / FPS / PTS | `exercicio-1/simples/04_probe_contar_quadros.c` |
| PCM, WAV, Nyquist | `exercicio-2/simples/01_audio_pcm_wav.c` |
| Muxer com request pads | `exercicio-2/simples/03_converter_mov_manual.c` |
| RTP áudio TX/RX | `exercicio-3/simples/` |
| `GMainLoop`, timer, stats por segundo, timeout UDP | `exercicio-4/simples/receptor.c` |
| Vídeo pela rede + 1º quadro | `exercicio-5/simples/video_*.c` |
| Interface GTK | `exercicio-5/simples/gtk_servidor.c`, `gtk_cliente.c` |
| Trechos de API e tipos de propriedades | `teoria/06-cola-api-gstreamer.md` |

**Armadilhas:** lista do `g_object_set` termina com `NULL`; tipo certo (`guint64` em `timeout`, ns em `max-ptime`); `unref` de tudo que vem de `get_by_name`/`get_static_pad`; caps do `udpsrc` iguais às do transmissor; receptor antes do transmissor; resolução par para H.264; `queue` depois de cada saída do `tee`; nunca bloquear dentro de callback GTK.
