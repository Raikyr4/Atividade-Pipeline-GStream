/*
 * video_receptor.c - recebe VIDEO H.264 em MPEG-TS sobre UDP (sem interface).
 *
 *   udpsrc port caps=video/mpegts -> tsdemux latency ~~> queue -> h264parse
 *     -> avdec_h264 -> videoconvert -> autovideosink
 *
 * Conceitos:
 *   - caps no udpsrc: o UDP nao diz o que esta trazendo; declaramos MPEG-TS
 *     (pacotes de 188 bytes).
 *   - tsdemux tem pad DINAMICO: so cria o pad de video depois de ler as
 *     tabelas PAT/PMT do fluxo. Ligamos no "pad-added".
 *   - tsdemux latency: margem de espera do demux (padrao 700 ms). No exercicio,
 *     200 ms baixou a latencia do receptor de ~755 ms para ~258 ms.
 *   - PLAYING nao significa video na tela. Medimos duas coisas com pad probes:
 *       1o PACOTE  (src do udpsrc)       -> a rede esta funcionando
 *       1o QUADRO  (src do videoconvert) -> chegou um IDR e o decodificador produziu imagem
 *     A diferenca entre os dois e o tempo esperando um quadro-chave.
 *
 * Uso: ./build/video_receptor [PORTA] [LATENCIA_TSDEMUX_MS]
 *   ex: ./build/video_receptor 5000 200
 *
 * Compilar:
 *   Linux:   mkdir -p build && gcc video_receptor.c -o build/video_receptor $(pkg-config --cflags --libs gstreamer-1.0)
 *   Windows: powershell -ExecutionPolicy Bypass -File scripts/compilar-simples.ps1 exercicio-5/simples/video_receptor.c
 */
#include <gst/gst.h>
#include <stdlib.h>

static gint64 inicio_us; /* instante do PLAYING, em microssegundos */

/* tsdemux criou um pad: ligar so se for H.264. "dados" = o queue. */
static void ao_criar_pad(GstElement *demux, GstPad *pad, gpointer dados)
{
    GstElement *fila = (GstElement *)dados;
    GstPad *destino = gst_element_get_static_pad(fila, "sink");
    GstCaps *caps = gst_pad_get_current_caps(pad);
    if (!caps)
        caps = gst_pad_query_caps(pad, NULL);
    (void)demux;

    if (!gst_caps_is_empty(caps))
    {
        const gchar *tipo = gst_structure_get_name(gst_caps_get_structure(caps, 0));
        if (g_str_has_prefix(tipo, "video/x-h264") && !gst_pad_is_linked(destino))
        {
            if (gst_pad_link(pad, destino) == GST_PAD_LINK_OK)
                g_print("Pad H.264 do tsdemux ligado.\n");
            else
                g_printerr("Falha ao ligar o pad H.264.\n");
        }
        else
            g_print("Pad ignorado: %s\n", tipo);
    }
    gst_caps_unref(caps);
    gst_object_unref(destino);
}

/* Probe de UMA vez: imprime o tempo e se remove (GST_PAD_PROBE_REMOVE).
 * "dados" e o texto a mostrar. Roda na thread de streaming: so imprime. */
static GstPadProbeReturn primeiro_buffer(GstPad *pad, GstPadProbeInfo *info, gpointer dados)
{
    (void)pad;
    (void)info;
    double segundos = (g_get_monotonic_time() - inicio_us) / 1e6;
    g_print(">>> %s apos %.2f s\n", (const gchar *)dados, segundos);
    return GST_PAD_PROBE_REMOVE;
}

/* Instala a probe de primeiro buffer no pad src de um elemento com nome. */
static void instalar_probe(GstElement *pipeline, const gchar *nome, const gchar *texto)
{
    GstElement *elemento = gst_bin_get_by_name(GST_BIN(pipeline), nome);
    GstPad *pad = gst_element_get_static_pad(elemento, "src");
    /* BUFFER_LIST tambem: alguns elementos (como o udpsrc) podem enviar listas de buffers. */
    gst_pad_add_probe(pad, (GstPadProbeType)(GST_PAD_PROBE_TYPE_BUFFER | GST_PAD_PROBE_TYPE_BUFFER_LIST), primeiro_buffer, (gpointer)texto, NULL);
    gst_object_unref(pad);
    gst_object_unref(elemento);
}

int main(int argc, char *argv[])
{
    gst_init(&argc, &argv);

    int porta = (argc > 1) ? atoi(argv[1]) : 5000;
    int latencia = (argc > 2) ? atoi(argv[2]) : 200;
    if (porta < 1 || porta > 65535 || latencia < 0)
    {
        g_printerr("Uso: %s [PORTA] [LATENCIA_TSDEMUX_MS]\n", argv[0]);
        return 1;
    }

    /* tsdemux fica SEM "!" depois dele: a ligacao com o queue e no pad-added.
     * (gst_parse_launch tambem faria isso sozinho com "tsdemux ! queue", mas
     * aqui mostramos como se faz na mao, igual ao exercicio.) */
    gchar *descricao = g_strdup_printf(
        "udpsrc name=rede port=%d caps=\"video/mpegts,systemstream=(boolean)true,packetsize=(int)188\" "
        "! tsdemux name=demux latency=%d "
        "queue name=fila ! h264parse ! avdec_h264 ! videoconvert name=conversor ! autovideosink",
        porta, latencia);

    GError *erro = NULL;
    GstElement *pipeline = gst_parse_launch(descricao, &erro);
    g_free(descricao);
    if (erro)
    {
        g_printerr("Erro ao montar (avdec_h264 = gst-libav instalado?): %s\n", erro->message);
        g_clear_error(&erro);
        if (pipeline)
            gst_object_unref(pipeline);
        return 1;
    }

    GstElement *demux = gst_bin_get_by_name(GST_BIN(pipeline), "demux");
    GstElement *fila = gst_bin_get_by_name(GST_BIN(pipeline), "fila");
    g_signal_connect(demux, "pad-added", G_CALLBACK(ao_criar_pad), fila);
    gst_object_unref(demux);
    gst_object_unref(fila);

    instalar_probe(pipeline, "rede", "1o pacote UDP");
    instalar_probe(pipeline, "conversor", "1o quadro decodificado");

    inicio_us = g_get_monotonic_time();
    if (gst_element_set_state(pipeline, GST_STATE_PLAYING) == GST_STATE_CHANGE_FAILURE)
    {
        g_printerr("Falha ao iniciar (porta %d em uso por outro receptor/VLC?).\n", porta);
        gst_object_unref(pipeline);
        return 1;
    }
    g_print("Aguardando MPEG-TS na porta %d (tsdemux latency=%d ms)...\n", porta, latencia);

    GstBus *bus = gst_element_get_bus(pipeline);
    GstMessage *msg = gst_bus_timed_pop_filtered(
        bus, GST_CLOCK_TIME_NONE, (GstMessageType)(GST_MESSAGE_ERROR | GST_MESSAGE_EOS));
    if (msg)
    {
        if (GST_MESSAGE_TYPE(msg) == GST_MESSAGE_ERROR)
        {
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
    return 0;
}
