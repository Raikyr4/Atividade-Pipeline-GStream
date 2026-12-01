# 5. Estrutura e funcionamento de pipelines multimídia (GStreamer)

## 5.1 Ideia geral

- Uma **pipeline** é um grafo de **elementos** ligados em sequência; os dados fluem da **fonte** (source) para o **destino** (sink), passando por **filtros** (conversores, codificadores, muxers).
- Cada elemento faz **uma coisa** (ler arquivo, decodificar, converter cor, enviar UDP). A aplicação só monta, configura e controla.

```text
[source] --> [filter] --> [filter] --> [sink]
 src pad    sink   src   sink   src    sink pad
```

## 5.2 Vocabulário (cai certo)

| Termo | O que é | Exemplo |
|---|---|---|
| **Elemento** | Bloco de processamento | `videotestsrc`, `x264enc`, `udpsink` |
| **Plugin** | Biblioteca que fornece elementos | `x264` fornece `x264enc`; `rtp` fornece `rtppcmupay` |
| **Fábrica** (factory) | Nome usado para criar o elemento | `gst_element_factory_make("videoconvert", NULL)` |
| **Bin** | Elemento que contém outros elementos | `decodebin`, `autovideosink` são bins |
| **Pipeline** | Bin de nível mais alto: tem **relógio** e **bus** | `gst_pipeline_new()` |
| **Pad** | "Porta" de entrada (**sink pad**) ou saída (**src pad**) de um elemento | |
| **Caps** (capabilities) | Descrição do formato que um pad aceita/produz | `video/x-raw,format=I420,width=640` |
| **Buffer** | Pedaço de dados (um quadro, um bloco de áudio) + timestamps (PTS, DTS, duração) | |
| **Evento** | Sinal que viaja junto do fluxo: EOS, seek, flush, segment, caps | |
| **Mensagem** | Aviso do elemento para a aplicação, pelo **bus**: ERROR, EOS, STATE_CHANGED, ELEMENT | |
| **Query** | Pergunta a um elemento: duração, posição, latência | |
| **Relógio** (clock) | Base de tempo comum para sincronizar a apresentação | |

### Elementos por papel

| Papel | Exemplos |
|---|---|
| Fonte (só src pad) | `filesrc`, `uridecodebin`, `videotestsrc`, `audiotestsrc`, `autoaudiosrc`, `autovideosrc`, `udpsrc` |
| Filtro / conversor | `videoconvert`, `videoscale`, `videorate`, `audioconvert`, `audioresample`, `capsfilter` |
| Codificador / decodificador | `x264enc`, `avdec_h264`, `mulawenc`, `mulawdec`, `opusenc`, `avenc_aac` |
| Muxer / demuxer | `qtmux`, `mp4mux`, `matroskamux`, `mpegtsmux`, `wavenc` / `qtdemux`, `tsdemux`, `decodebin` |
| Payloader / depayloader | `rtppcmupay`, `rtph264pay` / `rtppcmudepay`, `rtph264depay` |
| Parser | `h264parse` (organiza o fluxo, insere SPS/PPS) |
| Fluxo / threads | `queue` (fila + nova thread), `tee` (1 entrada, N saídas), `rtpjitterbuffer` |
| Destino (só sink pad) | `autovideosink`, `autoaudiosink`, `filesink`, `udpsink`, `fakesink`, `fpsdisplaysink` |

## 5.3 Pads: disponibilidade

| Tipo | Quando existe | Como obter | Exemplo |
|---|---|---|---|
| **Always** (estático) | Sempre | `gst_element_get_static_pad(e, "sink")` | sink do `videoconvert` |
| **Sometimes** (dinâmico) | Só depois que o elemento descobre o conteúdo | Sinal **`pad-added`** | src do `decodebin`, `uridecodebin`, `tsdemux`, `qtdemux` |
| **Request** (sob pedido) | Quando a aplicação pede | `gst_element_request_pad_simple(e, "src_%u")` | `tee` (src_%u), `qtmux` (video_%u, audio_%u), `audiomixer` |

No `gst_parse_launch` / `gst-launch-1.0`, a sintaxe `nome.` pede pads request e os pads *sometimes* são ligados automaticamente quando aparecem (*delayed linking*). Em código "na mão", você faz isso com `pad-added` e `request_pad_simple`.

## 5.4 Caps e negociação

- Ao ligar dois pads, os elementos **negociam** um formato que os dois aceitem (interseção das caps).
- **capsfilter** (ou caps escritas entre `!` no texto) **restringe** a negociação; ele **não converte**. Quem converte é o elemento anterior (`videoscale`, `videorate`, `videoconvert`, `audioresample`, `audioconvert`).
- Erro típico: `not-negotiated` = nenhum formato comum (ex.: pedir `GRAY8` sem um `videoconvert` antes).
- Caps brutas: `video/x-raw` (pixels), `audio/x-raw` (PCM). Caps codificadas: `video/x-h264`, `audio/x-mulaw`, `application/x-rtp`, `video/mpegts`.
- UDP não carrega caps: o `udpsrc` precisa da propriedade `caps` declarando o formato.

## 5.5 Estados

```text
NULL  <-->  READY  <-->  PAUSED  <-->  PLAYING
```

| Estado | Significado |
|---|---|
| **NULL** | Estado inicial/final. Nada alocado |
| **READY** | Recursos globais abertos (arquivo, dispositivo, socket), sem fluxo |
| **PAUSED** | Fluxo preparado: o sink recebeu o **primeiro buffer** (*preroll*) e espera. Vídeo mostra o 1º quadro parado. O relógio não anda |
| **PLAYING** | Relógio rodando, dados fluindo e sendo apresentados |

- `gst_element_set_state` muda o estado da pipeline inteira (ela passa pelos intermediários).
- Retornos: `SUCCESS`, `ASYNC` (termina depois, normal ao ir para PAUSED/PLAYING), `NO_PREROLL` (fontes ao vivo: não há preroll em PAUSED), `FAILURE`.
- **Fonte ao vivo** (`is-live=true`, câmera, microfone, `udpsrc`): só produz em PLAYING; não faz preroll.
- Sempre terminar com **NULL** antes do `gst_object_unref`, para liberar dispositivos, sockets e threads.

## 5.6 Bus e mensagens

- O **bus** leva mensagens das threads de streaming para a thread da aplicação. Os dados **não** passam pelo bus.
- Duas formas de ler:

| Forma | Função | Quando usar |
|---|---|---|
| Bloqueante / polling | `gst_bus_timed_pop_filtered(bus, tempo, ERROR \| EOS)` | Programas de linha de comando (exercícios 1, 2, 3) |
| Por eventos | `gst_bus_add_watch(bus, callback, dados)` + `GMainLoop` | Interfaces gráficas e programas com timers (exercícios 4 e 5) |

- Mensagens importantes: `ERROR` (parse com `gst_message_parse_error`), `EOS` (fim do fluxo), `STATE_CHANGED`, `WARNING`, `ELEMENT` (ex.: `GstUDPSrcTimeout`), `LATENCY`, `QOS`.
- **EOS** (End Of Stream) é um **evento** que percorre a pipeline até os sinks; quando todos os sinks recebem, a pipeline posta a **mensagem** EOS no bus. Muxers precisam do EOS para fechar arquivos (`gst-launch-1.0 -e`).

## 5.7 Threads, queue e tee

- Cada fonte cria uma **thread de streaming** que empurra (*push*) os buffers pelos elementos seguintes.
- **`queue`** cria uma **fronteira de thread**: o lado de cima coloca na fila, uma nova thread tira e empurra adiante. Também desacopla ramos e absorve variações curtas. Propriedades: `max-size-buffers`, `max-size-time`, `leaky` (descartar quando cheia).
- **`tee`** copia o mesmo buffer (por referência, sem copiar memória) para vários ramos. **Cada ramo precisa de um `queue`**: sem isso, um sink que espera o relógio trava o outro ramo, ou a pipeline nem chega a PAUSED (deadlock de preroll).
- Antes de muxers com várias entradas (áudio + vídeo), um `queue` por ramo.
- Callbacks de pad probe e `pad-added` rodam em threads de streaming: não mexer em GUI ali (usar `g_idle_add`).

## 5.8 Tempo e sincronização

- **PTS** (presentation timestamp): quando o buffer deve ser apresentado. **DTS**: quando deve ser decodificado (diferem quando há B-frames). Unidade: **nanossegundos** (`GST_SECOND` = 1.000.000.000).
- **running time** = tempo desde que a pipeline foi para PLAYING. O sink apresenta o buffer quando o relógio atinge o PTS convertido para running time + latência.
- `sync=true` (padrão nos sinks): espera o relógio. `sync=false`: entrega assim que chega (útil em `udpsink` ao vivo e `fakesink` de testes).
- **Latência da pipeline**: a pipeline pergunta a latência de cada elemento (query) e configura os sinks para atrasarem a apresentação desse total, mantendo áudio e vídeo sincronizados.

## 5.9 Pad probes

- `gst_pad_add_probe(pad, GST_PAD_PROBE_TYPE_BUFFER, funcao, dados, NULL)`: chama `funcao` para cada buffer que passa no pad.
- Retornos: `GST_PAD_PROBE_OK` (deixa passar), `GST_PAD_PROBE_DROP` (descarta), `GST_PAD_PROBE_REMOVE` (remove a probe).
- Usos nos exercícios: contar quadros e medir FPS pelos PTS (exercício 1), detectar o 1º pacote e o 1º quadro (exercício 5).

## 5.10 Montar a pipeline: dois estilos

```c
/* 1) Texto (igual ao gst-launch-1.0) */
GstElement *p = gst_parse_launch("videotestsrc ! videoconvert ! autovideosink", &erro);

/* 2) Na mão */
GstElement *p = gst_pipeline_new("p");
GstElement *a = gst_element_factory_make("videotestsrc", "a");
GstElement *b = gst_element_factory_make("videoconvert", "b");
GstElement *c = gst_element_factory_make("autovideosink", "c");
gst_bin_add_many(GST_BIN(p), a, b, c, NULL);
gst_element_link_many(a, b, c, NULL);
```

| Texto (`gst_parse_launch`) | Na mão |
|---|---|
| Curto, igual ao terminal | Mais código |
| Pads dinâmicos e request ligados sozinhos | Você controla cada ligação (`pad-added`, request pads) |
| Propriedades no texto; depois `gst_bin_get_by_name` + `g_object_set` | `g_object_set` direto no ponteiro |
| Cuidado ao colocar texto do usuário no meio (validar IP, caminhos com espaço vão por propriedade) | Sem problema de sintaxe |

## 5.11 Ferramentas de linha de comando

| Comando | Para que |
|---|---|
| `gst-launch-1.0 a ! b ! c` | Testar uma pipeline sem programar. `-v` mostra as caps negociadas; `-e` envia EOS no Ctrl+C |
| `gst-inspect-1.0 x264enc` | Ver pads, caps e **propriedades (com tipos e faixas)** de um elemento. Sem argumento lista todos |
| `gst-discoverer-1.0 arquivo` | Mostrar contêiner, codecs, resolução, duração |
| `GST_DEBUG=3` (ou `GST_DEBUG=x264enc:5`) | Variável de ambiente com log de depuração |
| `GST_DEBUG_DUMP_DOT_DIR=pasta` | Gera o grafo `.dot` da pipeline |
| `GST_TRACERS=latency` | Mede latência entre elementos (usado no exercício 5) |

## 5.12 Pipelines dos exercícios (revisão)

```text
Ex1  uridecodebin ~> queue ! videoconvert ! tee
       tee. ! queue ! videoconvert ! autovideosink
       tee. ! queue ! videoscale ! videorate ! videoconvert ! GRAY8,320x180,10/1 ! videoconvert ! autovideosink

Ex2  filesrc ! decodebin
       ~> videoconvert ! I420 ! x264enc ! h264parse ! queue ! qtmux ! filesink
       ~> audioconvert ! audioresample ! S16LE,44100|8000,2|1 ! queue ! qtmux

Ex3/4 TX audiotestsrc ! audioconvert ! audioresample ! 8000,mono ! mulawenc ! rtppcmupay ! udpsink
      RX udpsrc caps=RTP/PCMU ! rtpjitterbuffer ! rtppcmudepay ! mulawdec ! audioconvert ! autoaudiosink

Ex5  TX videotestsrc ! caps ! videoconvert ! x264enc ! h264parse ! mpegtsmux ! udpsink
     RX udpsrc caps=mpegts ! tsdemux ~> queue ! h264parse ! avdec_h264 ! videoconvert ! sink
```

(`~>` = ligação por pad dinâmico.)
