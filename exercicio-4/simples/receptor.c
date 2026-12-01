/*
 * receptor.c - versao curta do receptor do exercicio 4.
 *
 * Mesma pipeline do exercicio 3, mas usando o estilo ORIENTADO A EVENTOS
 * (GMainLoop), que e o mesmo estilo de uma interface grafica (GTK):
 *
 *   gst_bus_add_watch()       -> funcao chamada quando chega mensagem no bus
 *   g_timeout_add_seconds(1)  -> funcao chamada a cada segundo (estatisticas)
 *   g_timeout_add_seconds(N)  -> funcao chamada uma vez para encerrar
 *   g_main_loop_run()         -> fica rodando e despachando esses eventos
 *
 * Recursos extras do exercicio 4:
 *   - estatisticas do rtpjitterbuffer A CADA SEGUNDO (num-pushed, num-lost, num-late, jitter)
 *   - udpsrc timeout=3 s: avisa se nada chegar (IP/porta/firewall errados)
 *
 *   udpsrc (caps RTP PCMU) -> rtpjitterbuffer -> rtppcmudepay -> mulawdec
 *     -> audioconvert -> audioresample -> autoaudiosink
 *
 * Uso: ./build/receptor [PORTA] [LATENCIA_MS] [SEGUNDOS]
 *   ex: ./build/receptor 5004 50 30     (depois repita com 500)
 *
 * Compilar:
 *   Linux:   mkdir -p build && gcc receptor.c -o build/receptor $(pkg-config --cflags --libs gstreamer-1.0)
 *   Windows: powershell -ExecutionPolicy Bypass -File scripts/compilar-simples.ps1 exercicio-4/simples/receptor.c
 */
#include <gst/gst.h>
#include <stdlib.h>

/* Tudo que os callbacks precisam acessar. Passamos o ponteiro como "dados". */
typedef struct
{
    GMainLoop *loop;
    GstElement *jitter;
    int segundo;
} App;

/* ---------- Chamado pelo loop quando o bus tem mensagem ----------
 * Retornar TRUE mantem a vigia ativa; FALSE a remove. */
static gboolean ao_receber_mensagem(GstBus *bus, GstMessage *msg, gpointer dados)
{
    App *app = (App *)dados;
    (void)bus;

    switch (GST_MESSAGE_TYPE(msg))
    {
    case GST_MESSAGE_ERROR:
    {
        GError *falha = NULL;
        gst_message_parse_error(msg, &falha, NULL);
        g_printerr("Erro em %s: %s\n", GST_OBJECT_NAME(msg->src), falha->message);
        g_clear_error(&falha);
        g_main_loop_quit(app->loop);
        break;
    }
    case GST_MESSAGE_EOS:
        g_print("EOS\n");
        g_main_loop_quit(app->loop);
        break;
    case GST_MESSAGE_ELEMENT:
    {
        /* O udpsrc com "timeout" manda uma mensagem de ELEMENTO chamada
         * "GstUDPSrcTimeout" quando passa o tempo sem receber nada. */
        const GstStructure *s = gst_message_get_structure(msg);
        if (s && gst_structure_has_name(s, "GstUDPSrcTimeout"))
            g_print("AVISO: 3 s sem pacotes. Confira IP do transmissor, porta e firewall.\n");
        break;
    }
    default:
        break; /* outras mensagens (estado, latencia...) sao ignoradas */
    }
    return TRUE;
}

/* ---------- Chamado a cada 1 s: imprime as estatisticas ---------- */
static gboolean a_cada_segundo(gpointer dados)
{
    App *app = (App *)dados;
    GstStructure *stats = NULL;
    g_object_get(app->jitter, "stats", &stats, NULL);
    if (stats)
    {
        guint64 recebidos = 0, perdidos = 0, atrasados = 0, jitter_ns = 0;
        gst_structure_get_uint64(stats, "num-pushed", &recebidos);
        gst_structure_get_uint64(stats, "num-lost", &perdidos);
        gst_structure_get_uint64(stats, "num-late", &atrasados);
        gst_structure_get_uint64(stats, "avg-jitter", &jitter_ns);
        double perda = (recebidos + perdidos) ? 100.0 * perdidos / (recebidos + perdidos) : 0.0;
        g_print("[%3d s] recebidos=%" G_GUINT64_FORMAT " perdidos=%" G_GUINT64_FORMAT " (%.1f%%) atrasados=%"
                G_GUINT64_FORMAT " jitter=%.1f ms\n",
                ++app->segundo, recebidos, perdidos, perda, atrasados, jitter_ns / 1e6);
        gst_structure_free(stats);
    }
    return G_SOURCE_CONTINUE; /* TRUE: continuar chamando */
}

/* ---------- Chamado uma vez depois de N segundos ---------- */
static gboolean ao_acabar_tempo(gpointer dados)
{
    App *app = (App *)dados;
    g_print("Tempo esgotado.\n");
    g_main_loop_quit(app->loop);
    return G_SOURCE_REMOVE; /* FALSE: nao repetir */
}

int main(int argc, char *argv[])
{
    gst_init(&argc, &argv);

    int porta = (argc > 1) ? atoi(argv[1]) : 5004;
    int latencia = (argc > 2) ? atoi(argv[2]) : 200;
    int segundos = (argc > 3) ? atoi(argv[3]) : 30;
    if (porta < 1 || porta > 65535 || latencia < 0 || segundos < 0)
    {
        g_printerr("Uso: %s [PORTA] [LATENCIA_MS] [SEGUNDOS]\n", argv[0]);
        return 1;
    }

    const gchar *descricao =
        "udpsrc name=rede "
        "caps=\"application/x-rtp,media=(string)audio,clock-rate=(int)8000,"
        "encoding-name=(string)PCMU,payload=(int)0\" "
        "! rtpjitterbuffer name=jitter "
        "! rtppcmudepay ! mulawdec ! audioconvert ! audioresample ! autoaudiosink";

    GError *erro = NULL;
    GstElement *pipeline = gst_parse_launch(descricao, &erro);
    if (erro)
    {
        g_printerr("Erro ao montar: %s\n", erro->message);
        g_clear_error(&erro);
        if (pipeline)
            gst_object_unref(pipeline);
        return 1;
    }

    App app;
    app.loop = g_main_loop_new(NULL, FALSE);
    app.jitter = gst_bin_get_by_name(GST_BIN(pipeline), "jitter");
    app.segundo = 0;

    GstElement *rede = gst_bin_get_by_name(GST_BIN(pipeline), "rede");
    /* timeout e guint64 em NANOssegundos: o cast e obrigatorio em funcoes varargs. */
    g_object_set(rede, "port", porta, "timeout", (guint64)(3 * GST_SECOND), NULL);
    gst_object_unref(rede);
    g_object_set(app.jitter, "latency", (guint)latencia, "do-lost", TRUE, NULL);

    /* Registrar os eventos no loop principal (contexto padrao da GLib). */
    GstBus *bus = gst_element_get_bus(pipeline);
    guint vigia = gst_bus_add_watch(bus, ao_receber_mensagem, &app);
    gst_object_unref(bus);
    g_timeout_add_seconds(1, a_cada_segundo, &app);
    if (segundos > 0)
        g_timeout_add_seconds((guint)segundos, ao_acabar_tempo, &app);

    if (gst_element_set_state(pipeline, GST_STATE_PLAYING) == GST_STATE_CHANGE_FAILURE)
    {
        g_printerr("Falha ao iniciar (porta %d em uso?).\n", porta);
    }
    else
    {
        g_print("Ouvindo porta %d, jitter buffer %d ms. Inicie o transmissor.\n", porta, latencia);
        g_main_loop_run(app.loop); /* bloqueia aqui ate algum callback chamar g_main_loop_quit */
    }

    /* Resumo final e limpeza. */
    a_cada_segundo(&app);
    gst_element_set_state(pipeline, GST_STATE_NULL);
    g_source_remove(vigia);
    gst_object_unref(app.jitter);
    gst_object_unref(pipeline);
    g_main_loop_unref(app.loop);
    return 0;
}
