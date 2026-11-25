/* Exercicio 5 - Cliente multimidia (receptor) com interface grafica GTK.
 *
 * Recebe H.264 em MPEG-TS sobre UDP e exibe o video dentro da propria janela
 * (gtk4paintablesink no GTK 4, gtksink no GTK 3) ou numa janela separada (autovideosink).
 *
 * O estado PLAYING nao prova que ha video: com udpsrc (fonte ao vivo) a pipeline entra em
 * PLAYING mesmo sem nenhum pacote. Por isso o indicador usa duas sondas (pad probes):
 * bytes que chegam no udpsrc e quadros que chegam ao sink. Assim ele diferencia
 * "nenhum pacote", "pacotes sem video decodificavel" e "video sendo exibido".
 */
#include "gtk_compat.h"
#include "pipeline.h"

typedef struct
{
    GtkWidget *janela;
    GtkWidget *spin_porta;
    GtkWidget *spin_latencia;
    GtkWidget *check_embutido;
    GtkWidget *botao_iniciar;
    GtkWidget *botao_parar;
    GtkWidget *rotulo_estado;
    GtkWidget *rotulo_detalhes;
    GtkWidget *area_video;
#if USANDO_GTK4
    GtkWidget *imagem; /* GtkPicture que exibe o GdkPaintable do gtk4paintablesink */
#else
    GtkWidget *widget_video; /* widget criado pelo gtksink */
#endif
    const char *sink_embutido; /* fabrica disponivel, ou NULL */

    GstElement *pipeline;
    guint vigia_barramento;
    guint temporizador;
    gboolean timeout_udp;
    gboolean fechando;
    gint porta;
    gint64 inicio_us;

    /* Escritos pelas threads de streaming (sondas), lidos no loop principal. */
    GMutex trava;
    guint64 bytes_recebidos;
    guint64 datagramas;
    gint64 primeiro_pacote_us;
    gint64 primeiro_quadro_us;

    /* Usados so no loop principal. */
    guint64 bytes_ultimo;
    guint64 quadros_ultimo;
    guint segundos_sem_dados;

    GMainLoop *loop;
} Cliente;

static void habilitar_campos(Cliente *app, gboolean recebendo)
{
    gtk_widget_set_sensitive(app->spin_porta, !recebendo);
    gtk_widget_set_sensitive(app->spin_latencia, !recebendo);
    gtk_widget_set_sensitive(app->check_embutido, !recebendo && app->sink_embutido != NULL);
    gtk_widget_set_sensitive(app->botao_iniciar, !recebendo);
    gtk_widget_set_sensitive(app->botao_parar, recebendo);
}

/* ---------- Area de video ---------- */

static GstElement *criar_sink_embutido(Cliente *app)
{
    if (!app->sink_embutido || !compat_check_ativo(app->check_embutido))
        return NULL; /* fpsdisplaysink usa autovideosink: janela separada */
    GstElement *sink = gst_element_factory_make(app->sink_embutido, "tela");
    if (!sink)
        return NULL;
#if USANDO_GTK4
    GdkPaintable *paintable = NULL;
    g_object_get(sink, "paintable", &paintable, NULL);
    gtk_picture_set_paintable(GTK_PICTURE(app->imagem), paintable);
    g_object_unref(paintable);
#else
    GtkWidget *widget = NULL;
    g_object_get(sink, "widget", &widget, NULL); /* referencia nossa, liberada em liberar_video() */
    gtk_widget_set_hexpand(widget, TRUE);
    gtk_widget_set_vexpand(widget, TRUE);
    gtk_box_pack_start(GTK_BOX(app->area_video), widget, TRUE, TRUE, 0);
    gtk_widget_show(widget);
    app->widget_video = widget;
#endif
    return sink;
}

static void liberar_video(Cliente *app)
{
#if USANDO_GTK4
    gtk_picture_set_paintable(GTK_PICTURE(app->imagem), NULL);
#else
    if (app->widget_video)
    {
        gtk_container_remove(GTK_CONTAINER(app->area_video), app->widget_video);
        g_object_unref(app->widget_video);
        app->widget_video = NULL;
    }
#endif
}

/* ---------- Sondas (rodam nas threads de streaming: so tocam em dados protegidos) ---------- */

static GstPadProbeReturn ao_chegar_pacote(GstPad *pad, GstPadProbeInfo *info, gpointer dados)
{
    (void)pad;
    Cliente *app = dados;
    gsize tamanho = 0;
    guint quantidade = 1;
    if (info->type & GST_PAD_PROBE_TYPE_BUFFER_LIST)
    {
        GstBufferList *lista = GST_PAD_PROBE_INFO_BUFFER_LIST(info);
        tamanho = gst_buffer_list_calculate_size(lista);
        quantidade = gst_buffer_list_length(lista);
    }
    else
        tamanho = gst_buffer_get_size(GST_PAD_PROBE_INFO_BUFFER(info));

    g_mutex_lock(&app->trava);
    if (app->primeiro_pacote_us == 0)
        app->primeiro_pacote_us = g_get_monotonic_time();
    app->bytes_recebidos += tamanho;
    app->datagramas += quantidade;
    g_mutex_unlock(&app->trava);
    return GST_PAD_PROBE_OK;
}

static GstPadProbeReturn ao_chegar_quadro(GstPad *pad, GstPadProbeInfo *info, gpointer dados)
{
    (void)pad;
    (void)info;
    Cliente *app = dados;
    g_mutex_lock(&app->trava);
    app->primeiro_quadro_us = g_get_monotonic_time();
    g_mutex_unlock(&app->trava);
    return GST_PAD_PROBE_REMOVE; /* so interessa o primeiro quadro decodificado */
}

static void instalar_sondas(Cliente *app)
{
    GstElement *entrada = gst_bin_get_by_name(GST_BIN(app->pipeline), NOME_ENTRADA_UDP);
    GstPad *pad = gst_element_get_static_pad(entrada, "src");
    gst_pad_add_probe(pad, GST_PAD_PROBE_TYPE_BUFFER | GST_PAD_PROBE_TYPE_BUFFER_LIST, ao_chegar_pacote, app, NULL);
    gst_object_unref(pad);
    gst_object_unref(entrada);

    GstElement *medidor = gst_bin_get_by_name(GST_BIN(app->pipeline), NOME_MEDIDOR_FPS);
    pad = gst_element_get_static_pad(medidor, "sink");
    gst_pad_add_probe(pad, GST_PAD_PROBE_TYPE_BUFFER, ao_chegar_quadro, app, NULL);
    gst_object_unref(pad);
    gst_object_unref(medidor);
}

/* ---------- Controle ---------- */

static void interromper(Cliente *app)
{
    if (app->temporizador)
    {
        g_source_remove(app->temporizador);
        app->temporizador = 0;
    }
    if (app->vigia_barramento)
    {
        g_source_remove(app->vigia_barramento);
        app->vigia_barramento = 0;
    }
    if (app->pipeline)
        g_print("[cliente] Pipeline encerrada (estado NULL).\n");
    encerrar_pipeline(&app->pipeline); /* para as threads: depois disso as sondas nao rodam mais */
    if (!app->fechando)
    {
        liberar_video(app);
        habilitar_campos(app, FALSE);
    }
}

static void interromper_recepcao(GtkButton *botao, gpointer dados)
{
    (void)botao;
    Cliente *app = dados;
    interromper(app);
    compat_definir_estado(app->rotulo_estado, COR_PARADO, "Parado");
}

static gboolean ao_mensagem(GstBus *barramento, GstMessage *msg, gpointer dados)
{
    (void)barramento;
    Cliente *app = dados;
    switch (GST_MESSAGE_TYPE(msg))
    {
    case GST_MESSAGE_ERROR:
    {
        GError *erro = NULL;
        gchar *depuracao = NULL;
        gst_message_parse_error(msg, &erro, &depuracao);
        g_printerr("[cliente] ERRO de %s: %s\n%s\n", GST_OBJECT_NAME(msg->src), erro->message,
                   depuracao ? depuracao : "");
        gchar *texto = g_strdup_printf("Erro: %s", erro->message);
        app->vigia_barramento = 0;
        interromper(app);
        compat_definir_estado(app->rotulo_estado, COR_ERRO, texto);
        g_free(texto);
        g_clear_error(&erro);
        g_free(depuracao);
        return G_SOURCE_REMOVE;
    }
    case GST_MESSAGE_WARNING:
    {
        GError *erro = NULL;
        gst_message_parse_warning(msg, &erro, NULL);
        g_printerr("[cliente] Aviso de %s: %s\n", GST_OBJECT_NAME(msg->src), erro->message);
        g_clear_error(&erro);
        break;
    }
    case GST_MESSAGE_ELEMENT:
        /* udpsrc timeout: nenhum pacote no intervalo configurado. */
        if (gst_message_has_name(msg, "GstUDPSrcTimeout"))
        {
            app->timeout_udp = TRUE;
            g_print("[cliente] Nenhum pacote UDP nos ultimos %d s.\n", TIMEOUT_UDP_PADRAO_S);
        }
        break;
    case GST_MESSAGE_STATE_CHANGED:
        if (GST_MESSAGE_SRC(msg) == GST_OBJECT(app->pipeline))
        {
            GstState antigo, novo;
            gst_message_parse_state_changed(msg, &antigo, &novo, NULL);
            g_print("[cliente] Estado: %s -> %s\n", gst_element_state_get_name(antigo),
                    gst_element_state_get_name(novo));
        }
        break;
    case GST_MESSAGE_EOS:
        app->vigia_barramento = 0;
        interromper(app);
        compat_definir_estado(app->rotulo_estado, COR_PARADO, "Fim do fluxo");
        return G_SOURCE_REMOVE;
    default:
        break;
    }
    return G_SOURCE_CONTINUE;
}

static gchar *segundos_desde(gint64 inicio, gint64 evento)
{
    if (evento == 0)
        return g_strdup("-");
    return g_strdup_printf("%.1f s", (double)(evento - inicio) / G_USEC_PER_SEC);
}

/* A cada segundo decide o estado real da recepcao. */
static gboolean atualizar_estatisticas(gpointer dados)
{
    Cliente *app = dados;
    g_mutex_lock(&app->trava);
    guint64 bytes = app->bytes_recebidos;
    guint64 datagramas = app->datagramas;
    gint64 primeiro_pacote = app->primeiro_pacote_us;
    gint64 primeiro_quadro = app->primeiro_quadro_us;
    g_mutex_unlock(&app->trava);

    guint64 quadros = ler_contador(app->pipeline, NOME_MEDIDOR_FPS, "frames-rendered");
    guint64 descartados = ler_contador(app->pipeline, NOME_MEDIDOR_FPS, "frames-dropped");
    guint64 fps = quadros - app->quadros_ultimo;
    double kbps = (double)(bytes - app->bytes_ultimo) * 8.0 / 1000.0;
    app->segundos_sem_dados = (bytes == app->bytes_ultimo) ? app->segundos_sem_dados + 1 : 0;
    if (bytes != app->bytes_ultimo)
        app->timeout_udp = FALSE;

    /* O estado do GStreamer sozinho nao basta: o indicador usa os contadores. */
    gchar *texto = NULL;
    if (bytes == 0)
    {
        texto = g_strdup_printf("Aguardando pacotes na porta UDP %d%s", app->porta,
                                app->timeout_udp ? " (nada chegou ainda: confira IP, porta e firewall)" : "");
        compat_definir_estado(app->rotulo_estado, COR_AGUARDANDO, texto);
    }
    else if (app->segundos_sem_dados >= TIMEOUT_UDP_PADRAO_S)
    {
        texto = g_strdup_printf("Fluxo interrompido: sem pacotes ha %u s", app->segundos_sem_dados);
        compat_definir_estado(app->rotulo_estado, COR_ERRO, texto);
    }
    else if (app->segundos_sem_dados > 0)
        compat_definir_estado(app->rotulo_estado, COR_AGUARDANDO, "Nenhum pacote no ultimo segundo");
    else if (quadros == 0)
        compat_definir_estado(app->rotulo_estado, COR_AGUARDANDO,
                              "Recebendo pacotes, mas sem video: aguardando quadro-chave com SPS/PPS");
    else if (fps == 0)
        compat_definir_estado(app->rotulo_estado, COR_AGUARDANDO, "Recebendo, mas nenhum quadro exibido no ultimo segundo");
    else
    {
        texto = g_strdup_printf("Reproduzindo video: %" G_GUINT64_FORMAT " fps", fps);
        compat_definir_estado(app->rotulo_estado, COR_OK, texto);
    }
    g_free(texto);

    gint64 agora = g_get_monotonic_time();
    gchar *t_pacote = segundos_desde(app->inicio_us, primeiro_pacote);
    gchar *t_quadro = segundos_desde(app->inicio_us, primeiro_quadro);
    GstState atual = GST_STATE_NULL, pendente = GST_STATE_VOID_PENDING;
    gst_element_get_state(app->pipeline, &atual, &pendente, 0);
    gchar *detalhes = g_strdup_printf(
        "Tempo: %" G_GINT64_FORMAT " s   Taxa: %.0f kbps   Datagramas: %" G_GUINT64_FORMAT "\n"
        "Quadros exibidos: %" G_GUINT64_FORMAT "   descartados pelo sink: %" G_GUINT64_FORMAT "\n"
        "1o pacote apos %s   1o quadro apos %s\n"
        "Estado GStreamer: %s%s%s",
        (agora - app->inicio_us) / G_USEC_PER_SEC, kbps, datagramas, quadros, descartados, t_pacote, t_quadro,
        gst_element_state_get_name(atual), pendente != GST_STATE_VOID_PENDING ? " -> " : "",
        pendente != GST_STATE_VOID_PENDING ? gst_element_state_get_name(pendente) : "");
    gtk_label_set_text(GTK_LABEL(app->rotulo_detalhes), detalhes);
    g_free(detalhes);
    g_free(t_pacote);
    g_free(t_quadro);

    app->bytes_ultimo = bytes;
    app->quadros_ultimo = quadros;
    return G_SOURCE_CONTINUE;
}

static void iniciar_recepcao(GtkButton *botao, gpointer dados)
{
    (void)botao;
    Cliente *app = dados;
    if (app->pipeline)
        return;
    g_print("Iniciando recepcao...\n");

    ConfigReceptor cfg;
    config_receptor_padrao(&cfg);
    cfg.porta = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(app->spin_porta));
    cfg.latencia_ms = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(app->spin_latencia));
    app->porta = cfg.porta;

    GError *erro = NULL;
    app->pipeline = criar_pipeline_receptor(&cfg, criar_sink_embutido(app), &erro);
    if (!app->pipeline)
    {
        liberar_video(app);
        compat_definir_estado(app->rotulo_estado, COR_ERRO, erro->message);
        g_clear_error(&erro);
        return;
    }

    g_mutex_lock(&app->trava);
    app->bytes_recebidos = app->datagramas = 0;
    app->primeiro_pacote_us = app->primeiro_quadro_us = 0;
    g_mutex_unlock(&app->trava);
    app->bytes_ultimo = app->quadros_ultimo = 0;
    app->segundos_sem_dados = 0;
    app->timeout_udp = FALSE;
    instalar_sondas(app);

    GstBus *barramento = gst_element_get_bus(app->pipeline);
    app->vigia_barramento = gst_bus_add_watch(barramento, ao_mensagem, app);
    gst_object_unref(barramento);

    app->inicio_us = g_get_monotonic_time();
    if (!iniciar_pipeline(app->pipeline, &erro))
    {
        compat_definir_estado(app->rotulo_estado, COR_ERRO, erro->message);
        g_clear_error(&erro);
        interromper(app);
        return;
    }
    gchar *descricao = descrever_receptor(&cfg);
    g_print("[cliente] Equivalente gst-launch:\n  %s\n", descricao);
    g_free(descricao);

    app->temporizador = g_timeout_add_seconds(1, atualizar_estatisticas, app);
    habilitar_campos(app, TRUE);
    compat_definir_estado(app->rotulo_estado, COR_AGUARDANDO, "Iniciando a pipeline...");
}

static void ao_fechar(GtkWidget *janela, gpointer dados)
{
    (void)janela;
    Cliente *app = dados;
    app->fechando = TRUE;
    interromper(app);
    g_main_loop_quit(app->loop);
}

static void montar_janela(Cliente *app)
{
    app->janela = compat_janela_nova();
    gtk_window_set_title(GTK_WINDOW(app->janela), "Cliente Multimidia - Receptor");
    gtk_window_set_default_size(GTK_WINDOW(app->janela), 720, 640);
    g_signal_connect(app->janela, "destroy", G_CALLBACK(ao_fechar), app);

    GtkWidget *caixa = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    compat_margem(caixa, 12);
    compat_janela_filho(app->janela, caixa);

    GtkWidget *grade = compat_grade_nova();
    app->spin_porta = gtk_spin_button_new_with_range(1, 65535, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(app->spin_porta), PORTA_PADRAO);
    compat_grade_linha(grade, 0, "Porta UDP de recepcao", app->spin_porta);
    app->spin_latencia = gtk_spin_button_new_with_range(0, 5000, 50);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(app->spin_latencia), LATENCIA_TSDEMUX_PADRAO_MS);
    gtk_widget_set_tooltip_text(app->spin_latencia, "Margem do tsdemux contra jitter. Menor = menos atraso; "
                                                    "maior = mais tolerante a rede instavel. Padrao do GStreamer: 700.");
    compat_grade_linha(grade, 1, "Latencia do tsdemux (ms)", app->spin_latencia);

#if USANDO_GTK4
    const char *fabrica = "gtk4paintablesink";
#else
    const char *fabrica = "gtksink";
#endif
    GstElementFactory *f = gst_element_factory_find(fabrica);
    app->sink_embutido = f ? fabrica : NULL;
    if (f)
        gst_object_unref(f);
    gchar *rotulo = app->sink_embutido
                        ? g_strdup_printf("Exibir o video nesta janela (%s)", fabrica)
                        : g_strdup_printf("Exibir nesta janela (%s indisponivel: usando janela separada)", fabrica);
    app->check_embutido = gtk_check_button_new_with_label(rotulo);
    g_free(rotulo);
    compat_check_definir(app->check_embutido, app->sink_embutido != NULL);
    gtk_grid_attach(GTK_GRID(grade), app->check_embutido, 0, 2, 2, 1);
    compat_box_adicionar(caixa, compat_frame_novo("Recepcao (MPEG-TS/H.264 sobre UDP)", grade));

    GtkWidget *botoes = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_box_set_homogeneous(GTK_BOX(botoes), TRUE);
    app->botao_iniciar = gtk_button_new_with_label("Iniciar");
    app->botao_parar = gtk_button_new_with_label("Interromper");
    g_signal_connect(app->botao_iniciar, "clicked", G_CALLBACK(iniciar_recepcao), app);
    g_signal_connect(app->botao_parar, "clicked", G_CALLBACK(interromper_recepcao), app);
    compat_box_adicionar(botoes, app->botao_iniciar);
    compat_box_adicionar(botoes, app->botao_parar);
    compat_box_adicionar(caixa, botoes);

    app->rotulo_estado = compat_rotulo_info();
    app->rotulo_detalhes = compat_rotulo_info();
    compat_box_adicionar(caixa, app->rotulo_estado);
    compat_box_adicionar(caixa, app->rotulo_detalhes);
    compat_definir_estado(app->rotulo_estado, COR_PARADO, "Parado");

    /* Area de reproducao */
#if USANDO_GTK4
    app->imagem = gtk_picture_new();
    gtk_widget_set_size_request(app->imagem, 480, 270);
    app->area_video = app->imagem;
#else
    app->area_video = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_size_request(app->area_video, 480, 270);
#endif
    gtk_widget_set_hexpand(app->area_video, TRUE);
    gtk_widget_set_vexpand(app->area_video, TRUE);
    GtkWidget *quadro = compat_frame_novo("Video", app->area_video);
    gtk_widget_set_vexpand(quadro, TRUE);
#if USANDO_GTK4
    gtk_box_append(GTK_BOX(caixa), quadro);
#else
    gtk_box_pack_start(GTK_BOX(caixa), quadro, TRUE, TRUE, 0);
#endif

    habilitar_campos(app, FALSE);
}

int main(int argc, char *argv[])
{
    gst_init(&argc, &argv);
    compat_gtk_init(&argc, &argv);

    OpcoesDemo opcoes = compat_ler_opcoes(argc, argv);

    Cliente app = {0};
    g_mutex_init(&app.trava);
    app.loop = g_main_loop_new(NULL, FALSE);
    montar_janela(&app);
    compat_mostrar(app.janela);
    compat_aplicar_opcoes(&opcoes, app.janela, app.botao_iniciar);

    g_main_loop_run(app.loop);
    g_main_loop_unref(app.loop);
    g_mutex_clear(&app.trava);
    return 0;
}
