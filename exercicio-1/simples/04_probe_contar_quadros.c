/*
 * 04_probe_contar_quadros.c - PAD PROBE: "espiar" os buffers que passam num pad.
 *
 * Uma probe e uma funcao chamada para cada buffer (quadro) que atravessa um pad.
 * Serve para MEDIR sem alterar o fluxo: contar quadros, ler timestamps (PTS),
 * detectar o primeiro quadro, calcular o FPS pelos timestamps.
 *
 *   videotestsrc -> capsfilter(320x240, FPS) -> videoconvert [probe no src] -> autovideosink
 *
 * FPS medido = (quadros - 1) / (PTS_ultimo - PTS_primeiro) em segundos.
 * (N quadros formam N-1 intervalos. PTS esta em nanossegundos: GST_SECOND = 1e9.)
 * Esse e o FPS NOMINAL (dos timestamps), nao o ritmo real da CPU/tela. Para o
 * ritmo real, compare g_get_monotonic_time() no primeiro e no ultimo buffer.
 *
 * Uso: ./build/04_probe_contar_quadros [fps] [segundos]
 *
 * Compilar:
 *   Linux:   mkdir -p build && gcc 04_probe_contar_quadros.c -o build/04_probe_contar_quadros $(pkg-config --cflags --libs gstreamer-1.0)
 *   Windows: powershell -ExecutionPolicy Bypass -File scripts/compilar-simples.ps1 exercicio-1/simples/04_probe_contar_quadros.c
 */
#include <gst/gst.h>
#include <stdlib.h>

/* Dados compartilhados entre a probe (thread de streaming) e o main.
 * O main so le depois de parar a pipeline (estado NULL), entao nao ha disputa. */
typedef struct
{
    guint64 quadros;
    GstClockTime primeiro_pts;
    GstClockTime ultimo_pts;
} Medicao;

/* Assinatura obrigatoria de uma probe. Retornar GST_PAD_PROBE_OK deixa o buffer seguir.
 * (GST_PAD_PROBE_DROP descartaria o buffer; GST_PAD_PROBE_REMOVE remove a probe.) */
static GstPadProbeReturn ao_passar_buffer(GstPad *pad, GstPadProbeInfo *info, gpointer dados)
{
    Medicao *m = (Medicao *)dados;
    GstBuffer *buffer = GST_PAD_PROBE_INFO_BUFFER(info);
    (void)pad;

    if (!buffer)
        return GST_PAD_PROBE_OK;

    GstClockTime pts = GST_BUFFER_PTS(buffer); /* instante de apresentacao do quadro */
    if (m->quadros == 0)
        m->primeiro_pts = pts;
    m->ultimo_pts = pts;
    m->quadros++;

    /* GST_TIME_FORMAT / GST_TIME_ARGS imprimem o tempo como h:mm:ss.nnnnnnnnn */
    if (m->quadros % 25 == 1)
        g_print("quadro %" G_GUINT64_FORMAT " PTS=%" GST_TIME_FORMAT " tamanho=%" G_GSIZE_FORMAT " bytes\n",
                m->quadros, GST_TIME_ARGS(pts), gst_buffer_get_size(buffer));

    return GST_PAD_PROBE_OK;
}

int main(int argc, char *argv[])
{
    gst_init(&argc, &argv);

    int fps = (argc > 1) ? atoi(argv[1]) : 25;
    int segundos = (argc > 2) ? atoi(argv[2]) : 4;
    if (fps <= 0 || segundos <= 0)
    {
        g_printerr("Uso: %s [fps] [segundos]\n", argv[0]);
        return 1;
    }

    /* g_strdup_printf monta o texto com numeros (como printf, mas devolve uma string nova).
     * num-buffers = fps * segundos -> a fonte gera exatamente esse numero de quadros. */
    gchar *descricao = g_strdup_printf(
        "videotestsrc num-buffers=%d ! video/x-raw,width=320,height=240,framerate=%d/1 "
        "! videoconvert name=conversor ! autovideosink",
        fps * segundos, fps);

    GError *erro = NULL;
    GstElement *pipeline = gst_parse_launch(descricao, &erro);
    g_free(descricao);
    if (erro)
    {
        g_printerr("Erro: %s\n", erro->message);
        g_clear_error(&erro);
        if (pipeline)
            gst_object_unref(pipeline);
        return 1;
    }

    /* Instalar a probe no pad "src" (saida) do videoconvert.
     * Pads "always" (estaticos) pegamos com gst_element_get_static_pad. */
    Medicao medicao = {0, GST_CLOCK_TIME_NONE, GST_CLOCK_TIME_NONE};
    GstElement *conversor = gst_bin_get_by_name(GST_BIN(pipeline), "conversor");
    GstPad *pad = gst_element_get_static_pad(conversor, "src");
    gst_pad_add_probe(pad, GST_PAD_PROBE_TYPE_BUFFER, ao_passar_buffer, &medicao, NULL);
    gst_object_unref(pad);
    gst_object_unref(conversor);

    gst_element_set_state(pipeline, GST_STATE_PLAYING);

    GstBus *bus = gst_element_get_bus(pipeline);
    GstMessage *msg = gst_bus_timed_pop_filtered(
        bus, GST_CLOCK_TIME_NONE, (GstMessageType)(GST_MESSAGE_ERROR | GST_MESSAGE_EOS));
    if (msg)
    {
        if (GST_MESSAGE_TYPE(msg) == GST_MESSAGE_ERROR)
        {
            GError *falha = NULL;
            gst_message_parse_error(msg, &falha, NULL);
            g_printerr("Erro: %s\n", falha->message);
            g_clear_error(&falha);
        }
        gst_message_unref(msg);
    }

    /* Parar ANTES de ler a medicao: garante que a probe nao esta mais rodando. */
    gst_element_set_state(pipeline, GST_STATE_NULL);

    if (medicao.quadros > 1 && medicao.ultimo_pts > medicao.primeiro_pts)
    {
        double duracao_s = (double)(medicao.ultimo_pts - medicao.primeiro_pts) / GST_SECOND;
        g_print("Quadros: %" G_GUINT64_FORMAT "  FPS medido pelos PTS: %.2f\n",
                medicao.quadros, (medicao.quadros - 1) / duracao_s);
    }

    gst_object_unref(bus);
    gst_object_unref(pipeline);
    return 0;
}
