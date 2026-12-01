/*
 * gtk_cliente.c - interface GTK minima do RECEPTOR de video (exercicio 5).
 *
 * Janela com: porta UDP, latencia do tsdemux, botoes Iniciar / Interromper e
 * rotulo de estado. O video abre numa janela SEPARADA (autovideosink), o que
 * deixa o codigo bem menor que o original (que embute o video na janela).
 *
 *   udpsrc (MPEG-TS) -> tsdemux ~~> queue -> h264parse -> avdec_h264 -> videoconvert -> autovideosink
 *
 * O ponto principal deste exemplo: "PLAYING nao garante video". O estado e
 * mostrado em etapas, detectadas por pad probes:
 *   "Aguardando pacotes..."          PLAYING, mas nada chegou ainda
 *   "Recebendo pacotes, sem video"   probe no udpsrc viu o 1o pacote
 *   "Reproduzindo"                   probe no videoconvert viu o 1o quadro decodificado
 *   "Sem pacotes ha 3 s"             udpsrc timeout (transmissor parou ou rede caiu)
 *
 * THREADS: as probes rodam na thread de streaming do GStreamer. A GTK so pode
 * ser usada na thread principal. Por isso a probe chama g_idle_add(), que
 * agenda a atualizacao do rotulo para rodar no loop principal.
 *
 * Compilar:
 *   Linux GTK 3: mkdir -p build && gcc gtk_cliente.c -o build/gtk_cliente $(pkg-config --cflags --libs gtk+-3.0 gstreamer-1.0)
 *   Linux GTK 4: mkdir -p build && gcc gtk_cliente.c -o build/gtk_cliente $(pkg-config --cflags --libs gtk4 gstreamer-1.0)
 *   Windows:     powershell -ExecutionPolicy Bypass -File scripts/compilar-simples.ps1 exercicio-5/simples/gtk_cliente.c -Gtk gtk4
 */
#include <gst/gst.h>
#include <gtk/gtk.h>

#if GTK_CHECK_VERSION(4, 0, 0)
#define COLOCAR_NA_JANELA(janela, filho) gtk_window_set_child(GTK_WINDOW(janela), (filho))
#define MOSTRAR_JANELA(janela) gtk_window_present(GTK_WINDOW(janela))
#else
#define COLOCAR_NA_JANELA(janela, filho) gtk_container_add(GTK_CONTAINER(janela), (filho))
#define MOSTRAR_JANELA(janela) gtk_widget_show_all(janela)
#endif

static struct
{
    GtkWidget *campo_porta;
    GtkWidget *campo_latencia;
    GtkWidget *botao_iniciar;
    GtkWidget *botao_parar;
    GtkWidget *rotulo_estado;
    GstElement *pipeline;
    guint vigia_bus;
} app;

static void mostrar_estado(const gchar *texto)
{
    gtk_label_set_text(GTK_LABEL(app.rotulo_estado), texto);
    g_print("[cliente] %s\n", texto);
}

/* Roda no loop principal (agendada por g_idle_add). Retorna FALSE = rodar uma vez so. */
static gboolean estado_no_loop_principal(gpointer dados)
{
    if (app.pipeline) /* se ja foi interrompido, nao sobrescrever "Parado" */
        mostrar_estado((const gchar *)dados);
    return G_SOURCE_REMOVE;
}

/* Probe de uma vez: agenda a mensagem e se remove. Roda na thread de streaming! */
static GstPadProbeReturn primeiro_buffer(GstPad *pad, GstPadProbeInfo *info, gpointer dados)
{
    (void)pad;
    (void)info;
    g_idle_add(estado_no_loop_principal, dados); /* NAO chamar gtk_* aqui */
    return GST_PAD_PROBE_REMOVE;
}

static void instalar_probe(const gchar *elemento_nome, const gchar *texto)
{
    GstElement *elemento = gst_bin_get_by_name(GST_BIN(app.pipeline), elemento_nome);
    GstPad *pad = gst_element_get_static_pad(elemento, "src");
    /* BUFFER_LIST tambem: alguns elementos (como o udpsrc) podem enviar listas de buffers. */
    gst_pad_add_probe(pad, (GstPadProbeType)(GST_PAD_PROBE_TYPE_BUFFER | GST_PAD_PROBE_TYPE_BUFFER_LIST), primeiro_buffer, (gpointer)texto, NULL);
    gst_object_unref(pad);
    gst_object_unref(elemento);
}

/* tsdemux criou um pad: ligar o de H.264 ao queue. */
static void ao_criar_pad(GstElement *demux, GstPad *pad, gpointer dados)
{
    GstElement *fila = (GstElement *)dados;
    GstPad *destino = gst_element_get_static_pad(fila, "sink");
    GstCaps *caps = gst_pad_get_current_caps(pad);
    if (!caps)
        caps = gst_pad_query_caps(pad, NULL);
    (void)demux;

    if (!gst_caps_is_empty(caps) && !gst_pad_is_linked(destino) &&
        g_str_has_prefix(gst_structure_get_name(gst_caps_get_structure(caps, 0)), "video/x-h264"))
        gst_pad_link(pad, destino);

    gst_caps_unref(caps);
    gst_object_unref(destino);
}

static void parar_pipeline(void)
{
    if (app.vigia_bus)
    {
        g_source_remove(app.vigia_bus);
        app.vigia_bus = 0;
    }
    if (app.pipeline)
    {
        gst_element_set_state(app.pipeline, GST_STATE_NULL); /* fecha a janela de video e o socket */
        gst_object_unref(app.pipeline);
        app.pipeline = NULL;
    }
}

static void ajustar_botoes(gboolean recebendo)
{
    gtk_widget_set_sensitive(app.botao_iniciar, !recebendo);
    gtk_widget_set_sensitive(app.botao_parar, recebendo);
}

static gboolean ao_receber_mensagem(GstBus *bus, GstMessage *msg, gpointer dados)
{
    (void)bus;
    (void)dados;

    switch (GST_MESSAGE_TYPE(msg))
    {
    case GST_MESSAGE_ERROR:
    {
        GError *falha = NULL;
        gst_message_parse_error(msg, &falha, NULL);
        gchar *texto = g_strdup_printf("Erro: %s", falha->message);
        mostrar_estado(texto);
        g_free(texto);
        g_clear_error(&falha);
        app.vigia_bus = 0; /* esta vigia sera removida pelo "return FALSE" */
        parar_pipeline();
        ajustar_botoes(FALSE);
        return FALSE;
    }
    case GST_MESSAGE_ELEMENT:
    {
        const GstStructure *s = gst_message_get_structure(msg);
        if (s && gst_structure_has_name(s, "GstUDPSrcTimeout"))
        {
            mostrar_estado("Sem pacotes ha 3 s (transmissor parado, IP/porta ou firewall?)");
            /* As probes se removem depois do 1o buffer: reinstalar para detectar a volta. */
            instalar_probe("rede", "Recebendo pacotes, sem video (esperando quadro-chave)");
            instalar_probe("conversor", "Reproduzindo");
        }
        break;
    }
    default:
        break;
    }
    return TRUE;
}

static void ao_clicar_iniciar(GtkWidget *botao, gpointer dados)
{
    (void)botao;
    (void)dados;

    int porta = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(app.campo_porta));
    int latencia = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(app.campo_latencia));

    /* timeout do udpsrc em nanossegundos dentro do texto: 3 s = 3000000000. */
    gchar *descricao = g_strdup_printf(
        "udpsrc name=rede port=%d timeout=3000000000 "
        "caps=\"video/mpegts,systemstream=(boolean)true,packetsize=(int)188\" "
        "! tsdemux name=demux latency=%d "
        "queue name=fila ! h264parse ! avdec_h264 ! videoconvert name=conversor ! autovideosink",
        porta, latencia);

    GError *erro = NULL;
    app.pipeline = gst_parse_launch(descricao, &erro);
    g_free(descricao);
    if (erro)
    {
        gchar *texto = g_strdup_printf("Erro ao montar: %s", erro->message);
        mostrar_estado(texto);
        g_free(texto);
        g_clear_error(&erro);
        parar_pipeline();
        return;
    }

    GstElement *demux = gst_bin_get_by_name(GST_BIN(app.pipeline), "demux");
    GstElement *fila = gst_bin_get_by_name(GST_BIN(app.pipeline), "fila");
    g_signal_connect(demux, "pad-added", G_CALLBACK(ao_criar_pad), fila);
    gst_object_unref(demux);
    gst_object_unref(fila);

    instalar_probe("rede", "Recebendo pacotes, sem video (esperando quadro-chave)");
    instalar_probe("conversor", "Reproduzindo");

    GstBus *bus = gst_element_get_bus(app.pipeline);
    app.vigia_bus = gst_bus_add_watch(bus, ao_receber_mensagem, NULL);
    gst_object_unref(bus);

    if (gst_element_set_state(app.pipeline, GST_STATE_PLAYING) == GST_STATE_CHANGE_FAILURE)
    {
        mostrar_estado("Erro: PLAYING recusado (porta em uso por outro programa?)");
        parar_pipeline();
        return;
    }
    mostrar_estado("Aguardando pacotes...");
    ajustar_botoes(TRUE);
}

static void ao_clicar_parar(GtkWidget *botao, gpointer dados)
{
    (void)botao;
    (void)dados;
    parar_pipeline();
    mostrar_estado("Parado");
    ajustar_botoes(FALSE);
}

/* Janela fechada: parar a pipeline JA, antes de a janela (e o rotulo) sumir.
 * Sem isso uma mensagem do bus atrasada poderia escrever num rotulo destruido. */
static void ao_fechar(GtkWidget *janela, gpointer dados)
{
    (void)janela;
    (void)dados;
    parar_pipeline();
}

static void ao_ativar(GtkApplication *aplicacao, gpointer dados)
{
    (void)dados;
    GtkWidget *janela = gtk_application_window_new(aplicacao);
    gtk_window_set_title(GTK_WINDOW(janela), "Cliente de video (receptor)");

    GtkWidget *grade = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grade), 8);
    gtk_grid_set_column_spacing(GTK_GRID(grade), 8);
    gtk_widget_set_margin_top(grade, 12);
    gtk_widget_set_margin_bottom(grade, 12);
    gtk_widget_set_margin_start(grade, 12);
    gtk_widget_set_margin_end(grade, 12);

    app.campo_porta = gtk_spin_button_new_with_range(1, 65535, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(app.campo_porta), 5000);
    app.campo_latencia = gtk_spin_button_new_with_range(0, 5000, 50);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(app.campo_latencia), 200);

    app.botao_iniciar = gtk_button_new_with_label("Iniciar");
    app.botao_parar = gtk_button_new_with_label("Interromper");
    app.rotulo_estado = gtk_label_new("Parado");

    g_signal_connect(app.botao_iniciar, "clicked", G_CALLBACK(ao_clicar_iniciar), NULL);
    g_signal_connect(app.botao_parar, "clicked", G_CALLBACK(ao_clicar_parar), NULL);

    gtk_grid_attach(GTK_GRID(grade), gtk_label_new("Porta UDP"), 0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grade), app.campo_porta, 1, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grade), gtk_label_new("Latencia tsdemux (ms)"), 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grade), app.campo_latencia, 1, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grade), app.botao_iniciar, 0, 2, 1, 1);
    gtk_grid_attach(GTK_GRID(grade), app.botao_parar, 1, 2, 1, 1);
    gtk_grid_attach(GTK_GRID(grade), app.rotulo_estado, 0, 3, 2, 1);

    COLOCAR_NA_JANELA(janela, grade);
    g_signal_connect(janela, "destroy", G_CALLBACK(ao_fechar), NULL);
    ajustar_botoes(FALSE);
    MOSTRAR_JANELA(janela);
}

int main(int argc, char *argv[])
{
    gst_init(&argc, &argv);
    GtkApplication *aplicacao = gtk_application_new("br.edu.multimidia.cliente", (GApplicationFlags)0);
    g_signal_connect(aplicacao, "activate", G_CALLBACK(ao_ativar), NULL);
    int status = g_application_run(G_APPLICATION(aplicacao), argc, argv);
    parar_pipeline();
    g_object_unref(aplicacao);
    return status;
}
