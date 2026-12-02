# Gabarito - Prova simulada

Só leia depois de tentar a [`PROVA.md`](PROVA.md).

> Os códigos da Parte E usam os mesmos elementos e funções dos exercícios, mas **não foram compilados nesta máquina** (sem GStreamer aqui). Compile para conferir.

---

## Parte A

| Questão | Resposta | Por quê |
|---|---|---|
| A1 | **b** | Onda mecânica longitudinal; não se propaga no vácuo. Altura depende da frequência; timbre depende dos harmônicos |
| A2 | **c** | Nyquist: fs > 2 x 9 kHz = 18 kHz |
| A3 | **b** | UDP não retransmite (quem retransmite é o TCP) |
| A4 | **c** | A sequência aumenta de 1 em 1: lacuna = perda; fora de ordem = reordenar |
| A5 | **b** | Jitter é a variação do atraso, não o atraso |
| A6 | **a** | Buffer maior absorve o jitter (menos `num-late`), mas soma atraso. Não recupera perda real |
| A7 | **c** | I é o maior; P usa só o anterior; GOP começa com I |
| A8 | **b** | TS: 188 bytes, PID, transmissão. PS (packs variáveis) é o do DVD |
| A9 | **c** | O pad só aparece depois que o decodebin descobre o conteúdo |
| A10 | **b** | capsfilter não converte; o `videotestsrc` gera no formato pedido |

---

## Parte B

**B1.**
(a) 48.000 x 16 x 2 = **1.536.000 bit/s = 1.536 kbit/s**.
(b) 1.536.000 / 8 = 192.000 B/s; x 300 s = **57.600.000 bytes ~ 57,6 MB** (~54,9 MiB).
(c) 6,02 x 16 + 1,76 = **~98,1 dB**.

**B2.**
(a) f aparente = |6 - 8| = **2 kHz**.
(b) fs > 2 x 6 = **12 kHz** (na prática 16 kHz, com folga para o filtro anti-aliasing).

**B3.**
(a) 8.000 amostras/s x 0,030 s x 1 byte = **240 bytes**.
(b) O timestamp conta amostras (clock-rate 8000): **+240** por pacote. (A sequência avança +1.)
(c) Pacote = 240 + 12 + 8 + 20 = 280 B. Pacotes/s = 1 / 0,030 = 33,33. Taxa = 280 x 8 x 33,33 = **~74,7 kbit/s** (overhead 40/240 = 16,7%; com 20 ms seria 80 kbit/s e 25%).

**B4.**
(a) 1280 x 720 x 3 = 2.764.800 B por quadro; x 30 = **82.944.000 B/s ~ 82,9 MB/s**; x 8 = **~663,6 Mbit/s**.
(b) C = 663,6 / 4 = **~166**. R = 1 - 1/166 = **~0,994**: cerca de 99,4% dos dados brutos são redundantes (ou imperceptíveis).

**B5.**
(a) H = 0,5 x 1 + 0,25 x 2 + 0,125 x 3 + 0,125 x 3 = **1,75 bit/símbolo**.
(b) Huffman (juntando sempre os dois menores):

```text
0,125 + 0,125 = 0,25 ; 0,25 + 0,25 = 0,5 ; 0,5 + 0,5 = 1
tom A (0,5)   -> 0
tom B (0,25)  -> 10
tom C (0,125) -> 110
tom D (0,125) -> 111
L = 0,5x1 + 0,25x2 + 0,125x3 + 0,125x3 = 1,75 bit/símbolo
```

Comprimento médio = **1,75**: igual à entropia (acontece quando as probabilidades são potências de 1/2).
(c) C = 2 / 1,75 = **~1,14** (R = 1 - 1/1,14 = 12,5% de redundância de codificação).

---

## Parte C (respostas esperadas)

**C1.** TCP retransmite perdas e entrega em ordem: um pacote perdido segura todos os seguintes (*head-of-line blocking*) até a retransmissão chegar, que normalmente chega **tarde demais** para ser tocada. O controle de congestionamento também derruba a taxa de repente. Em conversa, é melhor perder 20 ms de áudio do que atrasar tudo; por isso UDP (sem conexão, sem retransmissão, baixo overhead). O UDP não diz nada sobre tempo nem ordem; o **RTP** acrescenta:
- **número de sequência** (16 bits): detectar perda e reordenar;
- **timestamp** (32 bits, em unidades do clock-rate): tocar no ritmo certo, sincronizar e medir jitter;
- **SSRC**: identificar a fonte;
- **payload type**: qual codec (0 = PCMU, 8 = PCMA, 96-127 dinâmicos);
- **marker**: fim de quadro / início de fala.
O RTCP complementa com relatórios de perda e jitter (RR) e sincronização com relógio real (SR).

**C2.**

```text
TX: audiotestsrc is-live=true (gera o tom em tempo real)
    ! audioconvert ! audioresample (converte formato e reamostra para 8 kHz)
    ! audio/x-raw,rate=8000,channels=1 (capsfilter: exige 8 kHz mono, exigência do PCMU)
    ! mulawenc (codifica em G.711 mu-law, 64 kbit/s)
    ! rtppcmupay pt=0 max-ptime=20000000 (põe cabeçalho RTP, 20 ms por pacote)
    ! udpsink host=IP port=5004 (envia cada pacote num datagrama UDP)

RX: udpsrc port=5004 caps="application/x-rtp,media=audio,clock-rate=8000,encoding-name=PCMU,payload=0"
    ! rtpjitterbuffer latency=50|500 do-lost=true (reordena, absorve jitter, marca perdas)
    ! rtppcmudepay (tira o cabeçalho RTP) ! mulawdec (PCMU -> PCM 16 bits)
    ! audioconvert ! audioresample ! autoaudiosink (ajusta ao dispositivo e toca)
```

O UDP só entrega bytes: não informa que o conteúdo é RTP, nem codec, nem clock-rate. Sem `caps`, o `rtpjitterbuffer`/depayloader não consegue negociar (erro *not-negotiated*). As caps precisam bater com o transmissor.

**C3.** Com atrasos de até 120 ms, um buffer de 50 ms tem prazo curto: os pacotes atrasados chegam depois da hora de tocar e são descartados (`num-late` = 263), o que soma 26,8% de perda efetiva e áudio picotado. Com 500 ms, todo pacote atrasado ainda chega dentro do prazo (`num-late` = 0). Não chega a zero porque o `netsim` **descarta** ~1% dos pacotes de propósito: são perdas reais, que nenhum buffer recupera (precisaria de FEC, retransmissão ou ocultação). Custo: latência de 70 para 520 ms.
- **Ligação de voz**: precisa de < ~150 ms, então buffer pequeno (50 a ~120 ms, ou adaptativo), aceitando alguma perda com ocultação. 500 ms deixa a conversa "atropelada".
- **Jogo ao vivo para muitos espectadores** (sem interação): buffer grande (500 ms ou mais); alguns segundos de atraso são aceitáveis e evitam cortes.

**C4.** O decodificador H.264 só começa num **quadro-chave IDR** acompanhado de **SPS/PPS**. Sem `key-int-max`, o x264 gera um IDR a cada 250 quadros (10 s a 25 fps). Quem entra no meio recebe pacotes P/B que não consegue decodificar até o próximo IDR: "recebendo, sem vídeo". Não é problema de FPS.
Ajustes: `key-int-max=25` (um IDR por segundo: espera máx. ~1 s; medido 7,03 s -> 1,09 s); `h264parse config-interval=-1` (repete SPS/PPS antes de cada IDR); `tune=zerolatency` (sem lookahead/B-frames: latência de codificação ~439 ms -> ~2 ms). Complementos: `mpegtsmux alignment=7` (7 x 188 = 1316 B por datagrama), `udpsink sync=false` e, no receptor, `tsdemux latency=200` (padrão 700 ms).

---

## Parte D

**D1.**
1. **Falta `caps` no `udpsrc`**: o receptor não sabe que é RTP PCMU 8 kHz.
2. **Falta `audioconvert ! audioresample`** antes do `autoaudiosink`: a placa de som pode não aceitar 8 kHz mono S16 direto (*not-negotiated*).
3. (Ambiente) O receptor precisa estar na máquina 192.168.0.20 e o firewall dela precisa liberar UDP 5004.

```text
gst-launch-1.0 udpsrc port=5004 caps="application/x-rtp,media=audio,clock-rate=8000,encoding-name=PCMU,payload=0" \
  ! rtpjitterbuffer latency=200 ! rtppcmudepay ! mulawdec ! audioconvert ! audioresample ! autoaudiosink
```

**D2.** Erros:
1. Falta `gst_init(&argc, &argv)` antes de tudo (não aparece no trecho).
2. `gst_parse_launch(..., NULL)`: sem `GError` e sem checar se `pipeline` é NULL.
3. `g_object_set(rede, ...)` **sem o `NULL` final** (comportamento indefinido / crash).
4. `timeout` é **guint64**: passar `(guint64)(3 * GST_SECOND)`. Literal sem cast em varargs é perigoso.
5. `rede` e `jitter` vêm de `gst_bin_get_by_name` (referência nova) e **não recebem `gst_object_unref`**.
6. `GST_MESSAGE_ERROR | GST_MESSAGE_EOS` sem cast `(GstMessageType)`: erro em C++.
7. Com espera de 5 s, `msg` pode ser **NULL**: `GST_MESSAGE_TYPE(msg)` derruba o programa.
8. Não usa `gst_message_parse_error` (perde a mensagem de erro) e não faz `gst_message_unref(msg)`.
9. Não volta para `GST_STATE_NULL` antes do `unref` e não libera o `bus`.
10. (Menores) `latency` é guint: `(guint)200`; falta `audioresample` antes do sink.

```c
gst_init(&argc, &argv);

GError *erro = NULL;
GstElement *pipeline = gst_parse_launch(
    "udpsrc name=rede caps=\"application/x-rtp,media=audio,clock-rate=8000,"
    "encoding-name=PCMU,payload=0\" ! rtpjitterbuffer name=jitter ! rtppcmudepay ! "
    "mulawdec ! audioconvert ! audioresample ! autoaudiosink", &erro);
if (erro) {
    g_printerr("Erro: %s\n", erro->message);
    g_clear_error(&erro);
    if (pipeline) gst_object_unref(pipeline);
    return 1;
}

GstElement *rede = gst_bin_get_by_name(GST_BIN(pipeline), "rede");
g_object_set(rede, "port", 5004, "timeout", (guint64)(3 * GST_SECOND), NULL);
gst_object_unref(rede);

GstElement *jitter = gst_bin_get_by_name(GST_BIN(pipeline), "jitter");
g_object_set(jitter, "latency", (guint)200, NULL);
gst_object_unref(jitter);

gst_element_set_state(pipeline, GST_STATE_PLAYING);

GstBus *bus = gst_element_get_bus(pipeline);
GstMessage *msg = gst_bus_timed_pop_filtered(bus, 5 * GST_SECOND,
                      (GstMessageType)(GST_MESSAGE_ERROR | GST_MESSAGE_EOS));
if (msg) {
    if (GST_MESSAGE_TYPE(msg) == GST_MESSAGE_ERROR) {
        GError *falha = NULL;
        gst_message_parse_error(msg, &falha, NULL);
        g_printerr("Erro em %s: %s\n", GST_OBJECT_NAME(msg->src), falha->message);
        g_clear_error(&falha);
    }
    gst_message_unref(msg);
}

gst_element_set_state(pipeline, GST_STATE_NULL);
gst_object_unref(bus);
gst_object_unref(pipeline);
```

---

## Parte E - Opção 1 (solução de referência)

Pipelines:

```text
TX: audiotestsrc is-live=true wave=sine freq=440 ! audioconvert ! audioresample
      ! audio/x-raw,format=S16LE,rate=8000,channels=1 ! tee name=t
      t. ! queue ! alawenc ! rtppcmapay pt=8 max-ptime=20000000 ! udpsink host=IP port=PORTA
      t. ! queue ! wavenc ! filesink location=ARQUIVO.wav

RX: udpsrc port=PORTA caps="application/x-rtp,media=audio,clock-rate=8000,encoding-name=PCMA,payload=8"
      ! rtpjitterbuffer latency=MS do-lost=true ! rtppcmadepay ! alawdec ! audioconvert ! audioresample ! autoaudiosink
```

Pontos-chave: `queue` em cada ramo do `tee`; caps antes do `tee` para os dois ramos receberem 8 kHz mono; **EOS** antes de parar (senão o WAV fica com cabeçalho de tamanho 0); caps do receptor com **PCMA / payload 8**.

```c
/* prova.c - transmissor RTP PCMA + gravacao WAV, e receptor com estatisticas.
 * Linux:   gcc prova.c -o prova $(pkg-config --cflags --libs gstreamer-1.0)
 * Windows: powershell -ExecutionPolicy Bypass -File scripts/compilar-simples.ps1 prova-simulada/prova.c
 */
#include <gst/gst.h>
#include <stdlib.h>
#include <string.h>

/* Le e imprime as estatisticas do rtpjitterbuffer. */
static void mostrar_estatisticas(GstElement *jitter, const gchar *rotulo)
{
    GstStructure *s = NULL;
    g_object_get(jitter, "stats", &s, NULL);
    if (!s)
        return;
    guint64 recebidos = 0, perdidos = 0, atrasados = 0;
    gst_structure_get_uint64(s, "num-pushed", &recebidos);
    gst_structure_get_uint64(s, "num-lost", &perdidos);
    gst_structure_get_uint64(s, "num-late", &atrasados);
    double perda = (recebidos + perdidos) ? 100.0 * perdidos / (recebidos + perdidos) : 0.0;
    g_print("[%s] recebidos=%" G_GUINT64_FORMAT " perdidos=%" G_GUINT64_FORMAT " (%.1f%%) atrasados=%"
            G_GUINT64_FORMAT "\n", rotulo, recebidos, perdidos, perda, atrasados);
    gst_structure_free(s);
}

/* Trata uma mensagem ERROR/EOS. Retorna TRUE se era erro. */
static gboolean tratar_mensagem(GstMessage *msg)
{
    gboolean foi_erro = GST_MESSAGE_TYPE(msg) == GST_MESSAGE_ERROR;
    if (foi_erro)
    {
        GError *falha = NULL;
        gst_message_parse_error(msg, &falha, NULL);
        g_printerr("Erro em %s: %s\n", GST_OBJECT_NAME(msg->src), falha->message);
        g_clear_error(&falha);
    }
    gst_message_unref(msg);
    return foi_erro;
}

/* Espera ate "segundos" (laco de 1 s). Se jitter != NULL, imprime estatisticas a cada 2 s.
 * Retorna 1 se terminou por erro ou EOS, 0 se o tempo acabou. */
static int esperar(GstBus *bus, int segundos, GstElement *jitter, int *erro)
{
    for (int passados = 0; passados < segundos;)
    {
        GstMessage *msg = gst_bus_timed_pop_filtered(
            bus, GST_SECOND, (GstMessageType)(GST_MESSAGE_ERROR | GST_MESSAGE_EOS));
        if (msg)
        {
            *erro = tratar_mensagem(msg);
            return 1;
        }
        passados++;
        if (jitter && passados % 2 == 0)
        {
            gchar *rotulo = g_strdup_printf("%d s", passados);
            mostrar_estatisticas(jitter, rotulo);
            g_free(rotulo);
        }
    }
    return 0;
}

/* Monta a pipeline a partir do texto; imprime o erro se falhar. */
static GstElement *montar(const gchar *descricao)
{
    GError *erro = NULL;
    GstElement *pipeline = gst_parse_launch(descricao, &erro);
    if (erro)
    {
        g_printerr("Erro ao montar: %s\n", erro->message);
        g_clear_error(&erro);
        if (pipeline)
            gst_object_unref(pipeline);
        return NULL;
    }
    return pipeline;
}

static int transmissor(const gchar *ip, int porta, int segundos, const gchar *wav)
{
    gchar *descricao = g_strdup_printf(
        "audiotestsrc is-live=true wave=sine freq=440 ! audioconvert ! audioresample "
        "! audio/x-raw,format=S16LE,rate=8000,channels=1 ! tee name=t "
        "t. ! queue ! alawenc ! rtppcmapay pt=8 max-ptime=20000000 ! udpsink host=%s port=%d "
        "t. ! queue ! wavenc ! filesink name=arquivo",
        ip, porta);
    GstElement *pipeline = montar(descricao);
    g_free(descricao);
    if (!pipeline)
        return 1;

    /* Caminho por propriedade: aceita espacos no nome. */
    GstElement *arquivo = gst_bin_get_by_name(GST_BIN(pipeline), "arquivo");
    g_object_set(arquivo, "location", wav, NULL);
    gst_object_unref(arquivo);

    if (gst_element_set_state(pipeline, GST_STATE_PLAYING) == GST_STATE_CHANGE_FAILURE)
    {
        g_printerr("Falha ao iniciar.\n");
        gst_object_unref(pipeline);
        return 1;
    }
    g_print("Transmitindo PCMA para %s:%d e gravando %s por %d s\n", ip, porta, wav, segundos);

    GstBus *bus = gst_element_get_bus(pipeline);
    int erro = 0;
    if (!esperar(bus, segundos, NULL, &erro))
    {
        /* Tempo acabou: pedir EOS. A fonte ao vivo envia EOS pelos dois ramos;
         * o wavenc reescreve o cabecalho e a pipeline posta EOS no bus. */
        gst_element_send_event(pipeline, gst_event_new_eos());
        GstMessage *msg = gst_bus_timed_pop_filtered(
            bus, 5 * GST_SECOND, (GstMessageType)(GST_MESSAGE_ERROR | GST_MESSAGE_EOS));
        if (msg)
            erro = tratar_mensagem(msg);
        else
            g_printerr("EOS nao chegou em 5 s; o WAV pode estar incompleto.\n");
    }
    if (!erro)
        g_print("WAV fechado: %s\n", wav);

    gst_element_set_state(pipeline, GST_STATE_NULL);
    gst_object_unref(bus);
    gst_object_unref(pipeline);
    return erro;
}

static int receptor(int porta, int latencia, int segundos)
{
    GstElement *pipeline = montar(
        "udpsrc name=rede caps=\"application/x-rtp,media=(string)audio,clock-rate=(int)8000,"
        "encoding-name=(string)PCMA,payload=(int)8\" "
        "! rtpjitterbuffer name=jitter ! rtppcmadepay ! alawdec "
        "! audioconvert ! audioresample ! autoaudiosink");
    if (!pipeline)
        return 1;

    GstElement *rede = gst_bin_get_by_name(GST_BIN(pipeline), "rede");
    g_object_set(rede, "port", porta, NULL);
    gst_object_unref(rede);

    GstElement *jitter = gst_bin_get_by_name(GST_BIN(pipeline), "jitter");
    g_object_set(jitter, "latency", (guint)latencia, "do-lost", TRUE, NULL);

    if (gst_element_set_state(pipeline, GST_STATE_PLAYING) == GST_STATE_CHANGE_FAILURE)
    {
        g_printerr("Falha ao iniciar (porta em uso?).\n");
        gst_object_unref(jitter);
        gst_object_unref(pipeline);
        return 1;
    }
    g_print("Recebendo PCMA na porta %d, jitter buffer %d ms, por %d s\n", porta, latencia, segundos);

    GstBus *bus = gst_element_get_bus(pipeline);
    int erro = 0;
    esperar(bus, segundos, jitter, &erro);
    mostrar_estatisticas(jitter, "final");

    gst_element_set_state(pipeline, GST_STATE_NULL);
    gst_object_unref(jitter);
    gst_object_unref(bus);
    gst_object_unref(pipeline);
    return erro;
}

int main(int argc, char *argv[])
{
    gst_init(&argc, &argv);

    if (argc == 6 && strcmp(argv[1], "transmissor") == 0)
    {
        int porta = atoi(argv[3]);
        int segundos = atoi(argv[4]);
        if (!g_hostname_is_ip_address(argv[2]) || porta < 1 || porta > 65535 || segundos <= 0)
        {
            g_printerr("IP, porta (1-65535) ou segundos (> 0) invalidos.\n");
            return 1;
        }
        return transmissor(argv[2], porta, segundos, argv[5]);
    }
    if (argc == 5 && strcmp(argv[1], "receptor") == 0)
    {
        int porta = atoi(argv[2]);
        int latencia = atoi(argv[3]);
        int segundos = atoi(argv[4]);
        if (porta < 1 || porta > 65535 || latencia < 0 || segundos <= 0)
        {
            g_printerr("Porta, latencia ou segundos invalidos.\n");
            return 1;
        }
        return receptor(porta, latencia, segundos);
    }

    g_printerr("Uso:\n  %s transmissor IP PORTA SEGUNDOS ARQUIVO.wav\n  %s receptor PORTA LATENCIA_MS SEGUNDOS\n",
               argv[0], argv[0]);
    return 1;
}
```

Teste: `./prova receptor 5004 200 20` num terminal e `./prova transmissor 127.0.0.1 5004 15 saida.wav` no outro. Confira o WAV: deve ter ~15 x 16.000 = 240.000 bytes de dados (8 kHz x 16 bits mono = 16.000 B/s) e abrir em qualquer player. Para testar só a rede no VLC: `rtp://@:5004` (PCMA payload 8 também é tipo estático).

## Parte E - Opção 2 (pontos principais)

```text
TX: videotestsrc is-live=true pattern=PADRAO ! video/x-raw,width=640,height=360,framerate=25/1 ! videoconvert ! tee name=t
      t. ! queue ! videoconvert ! autovideosink
      t. ! queue ! videoscale ! video/x-raw,width=320,height=180 ! videoconvert
         ! x264enc tune=zerolatency speed-preset=ultrafast bitrate=300 key-int-max=25
         ! h264parse config-interval=-1 ! mpegtsmux alignment=7 ! udpsink name=rede host=IP port=PORTA sync=false

RX: udpsrc port=PORTA caps="video/mpegts,systemstream=true,packetsize=188" ! tsdemux latency=200 ! queue
      ! h264parse ! avdec_h264 ! videoconvert ! autovideosink        (ou VLC: udp://@:PORTA)
```

Probe do primeiro buffer enviado (no pad `sink` do `udpsink`, que é estático):

```c
static gint64 inicio_us;

static GstPadProbeReturn primeiro(GstPad *pad, GstPadProbeInfo *info, gpointer dados)
{
    (void)pad; (void)info; (void)dados;
    g_print("1o buffer enviado apos %.3f s\n", (g_get_monotonic_time() - inicio_us) / 1e6);
    return GST_PAD_PROBE_REMOVE;                 /* so uma vez */
}

/* depois do gst_parse_launch: */
GstElement *rede = gst_bin_get_by_name(GST_BIN(pipeline), "rede");
GstPad *pad = gst_element_get_static_pad(rede, "sink");
gst_pad_add_probe(pad, GST_PAD_PROBE_TYPE_BUFFER, primeiro, NULL, NULL);
gst_object_unref(pad);
gst_object_unref(rede);
inicio_us = g_get_monotonic_time();
gst_element_set_state(pipeline, GST_STATE_PLAYING);
/* esperar N segundos com o laco de 1 s, depois NULL + unref */
```

Cuidados: `pattern` vem do usuário e vai no texto, então aceite só letras (ou use `gst_util_set_object_arg` no elemento pelo nome); resolução par; `queue` nos dois ramos; `sync=false` no `udpsink`.

---

## Tabela de pontuação

| Faixa | Situação |
|---|---|
| 9-10 | Pronto para a prova |
| 7-8,9 | Revise os pontos errados em `teoria/` |
| < 7 | Releia `RESUMO-PROVA.md` e refaça as partes B e D |
