/*
 * 03_converter_mov_manual.c - o MESMO exercicio 2, montado elemento por elemento.
 *
 *              +-> [video] videoconvert -> capsfilter(I420) -> x264enc -> h264parse -> queue --+
 *   filesrc -> decodebin                                                                       +-> qtmux -> filesink
 *              +-> [audio] audioconvert -> audioresample -> capsfilter(PCM) -> queue ----------+
 *
 * Tres tipos de pad aparecem aqui (pergunta classica):
 *   ALWAYS    (estatico): existe sempre. Ex.: sink do videoconvert. -> gst_element_get_static_pad
 *   SOMETIMES (dinamico): aparece em tempo de execucao. Ex.: src do decodebin. -> sinal "pad-added"
 *   REQUEST   (pedido):  criado quando pedimos. Ex.: video_%u / audio_%u do qtmux, src_%u do tee.
 *                         -> gst_element_request_pad_simple
 *
 * Uso: ./build/03_converter_mov_manual ENTRADA SAIDA.mov [A|B]
 *
 * Compilar:
 *   Linux:   mkdir -p build && gcc 03_converter_mov_manual.c -o build/03_converter_mov_manual $(pkg-config --cflags --libs gstreamer-1.0)
 *   Windows: powershell -ExecutionPolicy Bypass -File scripts/compilar-simples.ps1 exercicio-2/simples/03_converter_mov_manual.c
 */
#include <gst/gst.h>
#include <string.h>

/* Guarda os primeiros elementos de cada ramo para o callback do decodebin. */
typedef struct
{
    GstElement *inicio_video; /* videoconvert */
    GstElement *inicio_audio; /* audioconvert */
} Ramos;

/* Decodebin criou um pad: decidir se e video ou audio pelas caps e ligar ao ramo certo. */
static void ao_criar_pad(GstElement *dec, GstPad *pad, gpointer dados)
{
    Ramos *ramos = (Ramos *)dados;
    (void)dec;

    GstCaps *caps = gst_pad_get_current_caps(pad);
    if (!caps)
        caps = gst_pad_query_caps(pad, NULL);
    if (gst_caps_is_empty(caps))
    {
        gst_caps_unref(caps);
        return;
    }
    const gchar *tipo = gst_structure_get_name(gst_caps_get_structure(caps, 0));

    GstElement *alvo = NULL;
    if (g_str_has_prefix(tipo, "video/"))
        alvo = ramos->inicio_video;
    else if (g_str_has_prefix(tipo, "audio/"))
        alvo = ramos->inicio_audio;

    if (alvo)
    {
        GstPad *destino = gst_element_get_static_pad(alvo, "sink");
        if (!gst_pad_is_linked(destino)) /* so a primeira faixa de cada tipo */
        {
            GstPadLinkReturn r = gst_pad_link(pad, destino);
            g_print("Pad %s -> %s\n", tipo, r == GST_PAD_LINK_OK ? "ligado" : "FALHOU");
        }
        gst_object_unref(destino);
    }
    else
        g_print("Pad ignorado: %s\n", tipo);

    gst_caps_unref(caps);
}

/* Liga o src de "origem" a um pad REQUEST novo do muxer (ex.: "video_%u"). */
static gboolean ligar_no_mux(GstElement *origem, GstElement *mux, const gchar *modelo)
{
    /* gst_element_request_pad_simple existe desde o GStreamer 1.20.
     * Em versoes mais antigas o nome era gst_element_get_request_pad (mesmos argumentos). */
#if GST_CHECK_VERSION(1, 20, 0)
    GstPad *pad_mux = gst_element_request_pad_simple(mux, modelo);
#else
    GstPad *pad_mux = gst_element_get_request_pad(mux, modelo);
#endif
    GstPad *pad_origem = gst_element_get_static_pad(origem, "src");
    gboolean ok = pad_mux && gst_pad_link(pad_origem, pad_mux) == GST_PAD_LINK_OK;
    gst_object_unref(pad_origem);
    if (pad_mux)
        gst_object_unref(pad_mux); /* o muxer continua dono do pad */
    return ok;
}

int main(int argc, char *argv[])
{
    gst_init(&argc, &argv);

    if (argc < 3)
    {
        g_printerr("Uso: %s ENTRADA SAIDA.mov [A|B]\n", argv[0]);
        return 1;
    }
    gboolean opcao_b = argc > 3 && (strcmp(argv[3], "B") == 0 || strcmp(argv[3], "b") == 0);

    /* ---------- Criar ---------- */
    GstElement *pipeline = gst_pipeline_new("conversor");
    GstElement *fonte = gst_element_factory_make("filesrc", NULL);
    GstElement *dec = gst_element_factory_make("decodebin", NULL);
    /* ramo de video */
    GstElement *vconv = gst_element_factory_make("videoconvert", NULL);
    GstElement *vcaps = gst_element_factory_make("capsfilter", NULL);
    GstElement *enc = gst_element_factory_make("x264enc", NULL);
    GstElement *parse = gst_element_factory_make("h264parse", NULL);
    GstElement *vfila = gst_element_factory_make("queue", NULL);
    /* ramo de audio */
    GstElement *aconv = gst_element_factory_make("audioconvert", NULL);
    GstElement *ares = gst_element_factory_make("audioresample", NULL);
    GstElement *acaps = gst_element_factory_make("capsfilter", NULL);
    GstElement *afila = gst_element_factory_make("queue", NULL);
    /* saida */
    GstElement *mux = gst_element_factory_make("qtmux", NULL);
    GstElement *arquivo = gst_element_factory_make("filesink", NULL);

    if (!pipeline || !fonte || !dec || !vconv || !vcaps || !enc || !parse || !vfila || !aconv || !ares ||
        !acaps || !afila || !mux || !arquivo)
    {
        g_printerr("Elemento ausente (plugins x264, isomp4, base?).\n");
        return 1;
    }

    /* ---------- Propriedades ---------- */
    g_object_set(fonte, "location", argv[1], NULL);
    g_object_set(arquivo, "location", argv[2], NULL);

    /* gst_caps_from_string aceita o mesmo texto do gst-launch. */
    GstCaps *caps_video = gst_caps_from_string("video/x-raw,format=I420");
    g_object_set(vcaps, "caps", caps_video, NULL);
    gst_caps_unref(caps_video);

    GstCaps *caps_audio = gst_caps_from_string(opcao_b ? "audio/x-raw,format=S16LE,rate=8000,channels=1"
                                                       : "audio/x-raw,format=S16LE,rate=44100,channels=2");
    g_object_set(acaps, "caps", caps_audio, NULL);
    gst_caps_unref(caps_audio);

    /* "tune" e um FLAG e "speed-preset" um ENUM: o jeito facil e passar o texto. */
    gst_util_set_object_arg(G_OBJECT(enc), "tune", "zerolatency");
    gst_util_set_object_arg(G_OBJECT(enc), "speed-preset", "ultrafast");
    g_object_set(enc, "bitrate", (guint)2000, NULL); /* kbit/s; propriedade guint */

    /* ---------- Adicionar e ligar o que e estatico ---------- */
    gst_bin_add_many(GST_BIN(pipeline), fonte, dec, vconv, vcaps, enc, parse, vfila, aconv, ares, acaps, afila,
                     mux, arquivo, NULL);

    gboolean ok = gst_element_link(fonte, dec) &&
                  gst_element_link_many(vconv, vcaps, enc, parse, vfila, NULL) &&
                  gst_element_link_many(aconv, ares, acaps, afila, NULL) &&
                  gst_element_link(mux, arquivo) &&
                  ligar_no_mux(vfila, mux, "video_%u") &&
                  ligar_no_mux(afila, mux, "audio_%u");
    if (!ok)
    {
        g_printerr("Falha ao ligar elementos.\n");
        gst_object_unref(pipeline);
        return 1;
    }

    /* decodebin -> ramos: so quando os pads aparecerem. A struct precisa
     * viver ate o fim da pipeline: como esta no main, ela vive. */
    Ramos ramos = {vconv, aconv};
    g_signal_connect(dec, "pad-added", G_CALLBACK(ao_criar_pad), &ramos);

    /* ---------- Rodar ---------- */
    g_print("Convertendo %s -> %s (PCM %s)\n", argv[1], argv[2], opcao_b ? "B: 8 kHz mono" : "A: 44,1 kHz estereo");
    if (gst_element_set_state(pipeline, GST_STATE_PLAYING) == GST_STATE_CHANGE_FAILURE)
    {
        g_printerr("Falha ao iniciar.\n");
        gst_object_unref(pipeline);
        return 1;
    }

    /* Observacao: se o arquivo NAO tiver audio, o ramo de audio nunca recebe
     * dados nem EOS e o qtmux espera para sempre. Use um video com audio. */
    GstBus *bus = gst_element_get_bus(pipeline);
    GstMessage *msg = gst_bus_timed_pop_filtered(
        bus, GST_CLOCK_TIME_NONE, (GstMessageType)(GST_MESSAGE_ERROR | GST_MESSAGE_EOS));
    int resultado = 0;
    if (msg)
    {
        if (GST_MESSAGE_TYPE(msg) == GST_MESSAGE_ERROR)
        {
            GError *falha = NULL;
            gst_message_parse_error(msg, &falha, NULL);
            g_printerr("Erro em %s: %s\n", GST_OBJECT_NAME(msg->src), falha->message);
            g_clear_error(&falha);
            resultado = 1;
        }
        else
            g_print("Concluido: %s\n", argv[2]);
        gst_message_unref(msg);
    }

    gst_element_set_state(pipeline, GST_STATE_NULL);
    gst_object_unref(bus);
    gst_object_unref(pipeline);
    return resultado;
}
