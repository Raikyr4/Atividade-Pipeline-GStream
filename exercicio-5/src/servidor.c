/* Exercicio 5 - Servidor multimidia (transmissor) com interface grafica GTK.
 *
 * Le IP, porta e parametros de qualidade da janela, monta a pipeline com as funcoes de
 * pipeline.c e envia H.264 em MPEG-TS sobre UDP. O GstBus e tratado no loop principal
 * do GLib (gst_bus_add_watch), entao nenhum evento da interface fica bloqueado.
 */
#include "gtk_compat.h"
#include "pipeline.h"

#include <stdio.h>

typedef struct
{
    GtkWidget *janela;
    GtkWidget *entrada_ip;
    GtkWidget *spin_porta;
    GtkWidget *combo_padrao;
    GtkWidget *combo_resolucao;
    GtkWidget *combo_fps;
    GtkWidget *spin_bitrate;
    GtkWidget *combo_preset;
    GtkWidget *check_keyint;
    GtkWidget *check_zerolatency;
    GtkWidget *check_config;
    GtkWidget *check_alinhamento;
    GtkWidget *check_sync;
    GtkWidget *botao_iniciar;
    GtkWidget *botao_parar;
    GtkWidget *rotulo_estado;
    GtkWidget *rotulo_detalhes;
    GtkWidget *rotulo_pipeline;

    GstElement *pipeline;
    guint vigia_barramento;
    guint temporizador;
    gint64 inicio_us;
    guint64 bytes_anteriores;
    gboolean em_playing;
    gboolean fechando;
    ConfigTransmissor config;
    GMainLoop *loop;
} Servidor;

static void habilitar_campos(Servidor *app, gboolean transmitindo)
{
    GtkWidget *campos[] = {app->entrada_ip,   app->spin_porta,   app->combo_padrao,      app->combo_resolucao,
                           app->combo_fps,    app->spin_bitrate, app->combo_preset,      app->check_keyint,
                           app->check_zerolatency, app->check_config, app->check_alinhamento, app->check_sync};
    for (size_t i = 0; i < G_N_ELEMENTS(campos); ++i)
        gtk_widget_set_sensitive(campos[i], !transmitindo);
    gtk_widget_set_sensitive(app->botao_iniciar, !transmitindo);
    gtk_widget_set_sensitive(app->botao_parar, transmitindo);
}

/* Recupera os valores da interface. A validacao fica em validar_config_transmissor(). */
static void ler_interface(Servidor *app, ConfigTransmissor *cfg)
{
    config_transmissor_padrao(cfg);
    gchar *ip = g_strstrip(g_strdup(compat_entrada_texto(app->entrada_ip)));
    g_strlcpy(cfg->host, ip, sizeof cfg->host);
    g_free(ip);
    cfg->porta = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(app->spin_porta));
    g_strlcpy(cfg->padrao, compat_combo_id(app->combo_padrao), sizeof cfg->padrao);
    if (sscanf(compat_combo_id(app->combo_resolucao), "%dx%d", &cfg->largura, &cfg->altura) != 2)
        cfg->largura = cfg->altura = 0;
    cfg->fps = (gint)g_ascii_strtoll(compat_combo_id(app->combo_fps), NULL, 10);
    cfg->bitrate_kbps = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(app->spin_bitrate));
    g_strlcpy(cfg->preset, compat_combo_id(app->combo_preset), sizeof cfg->preset);
    cfg->key_int_max = compat_check_ativo(app->check_keyint);
    cfg->zerolatency = compat_check_ativo(app->check_zerolatency);
    cfg->config_interval = compat_check_ativo(app->check_config);
    cfg->alinhamento = compat_check_ativo(app->check_alinhamento);
    cfg->sem_sync = compat_check_ativo(app->check_sync);
}

/* Libera pipeline, vigia do barramento e temporizador. */
static void interromper(Servidor *app)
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
        g_print("[servidor] Pipeline encerrada (estado NULL).\n");
    encerrar_pipeline(&app->pipeline);
    app->em_playing = FALSE;
    if (!app->fechando)
        habilitar_campos(app, FALSE);
}

static void interromper_transmissao(GtkButton *botao, gpointer dados)
{
    (void)botao;
    Servidor *app = dados;
    interromper(app);
    compat_definir_estado(app->rotulo_estado, COR_PARADO, "Parado");
}

static gboolean ao_mensagem(GstBus *barramento, GstMessage *msg, gpointer dados)
{
    (void)barramento;
    Servidor *app = dados;
    switch (GST_MESSAGE_TYPE(msg))
    {
    case GST_MESSAGE_ERROR:
    {
        GError *erro = NULL;
        gchar *depuracao = NULL;
        gst_message_parse_error(msg, &erro, &depuracao);
        g_printerr("[servidor] ERRO de %s: %s\n%s\n", GST_OBJECT_NAME(msg->src), erro->message,
                   depuracao ? depuracao : "");
        gchar *texto = g_strdup_printf("Erro: %s", erro->message);
        app->vigia_barramento = 0; /* esta vigia termina ao retornar G_SOURCE_REMOVE */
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
        g_printerr("[servidor] Aviso de %s: %s\n", GST_OBJECT_NAME(msg->src), erro->message);
        g_clear_error(&erro);
        break;
    }
    case GST_MESSAGE_EOS:
        g_print("[servidor] Fim do fluxo (EOS).\n");
        app->vigia_barramento = 0;
        interromper(app);
        compat_definir_estado(app->rotulo_estado, COR_PARADO, "Fim do fluxo");
        return G_SOURCE_REMOVE;
    case GST_MESSAGE_STATE_CHANGED:
        if (GST_MESSAGE_SRC(msg) == GST_OBJECT(app->pipeline))
        {
            GstState antigo, novo;
            gst_message_parse_state_changed(msg, &antigo, &novo, NULL);
            g_print("[servidor] Estado: %s -> %s\n", gst_element_state_get_name(antigo),
                    gst_element_state_get_name(novo));
            app->em_playing = (novo == GST_STATE_PLAYING);
        }
        break;
    default:
        break;
    }
    return G_SOURCE_CONTINUE;
}

/* A cada segundo: taxa real enviada pelo udpsink (propriedade bytes-served). */
static gboolean atualizar_estatisticas(gpointer dados)
{
    Servidor *app = dados;
    guint64 bytes = ler_contador(app->pipeline, NOME_SAIDA_UDP, "bytes-served");
    double kbps = (double)(bytes - app->bytes_anteriores) * 8.0 / 1000.0;
    gint64 segundos = (g_get_monotonic_time() - app->inicio_us) / G_USEC_PER_SEC;

    if (!app->em_playing)
        compat_definir_estado(app->rotulo_estado, COR_AGUARDANDO, "Iniciando a pipeline...");
    else if (bytes > app->bytes_anteriores)
    {
        gchar *texto = g_strdup_printf("Transmitindo para %s:%d", app->config.host, app->config.porta);
        compat_definir_estado(app->rotulo_estado, COR_OK, texto);
        g_free(texto);
    }
    else
        compat_definir_estado(app->rotulo_estado, COR_AGUARDANDO, "PLAYING, mas nada foi enviado no ultimo segundo");

    gchar *detalhes = g_strdup_printf("Tempo: %02" G_GINT64_FORMAT ":%02" G_GINT64_FORMAT
                                      "   Taxa real: %.0f kbps (alvo %d)   Total enviado: %.1f MB\n"
                                      "O UDP nao confirma a entrega: verifique a recepcao no cliente.",
                                      segundos / 60, segundos % 60, kbps, app->config.bitrate_kbps,
                                      (double)bytes / (1024.0 * 1024.0));
    gtk_label_set_text(GTK_LABEL(app->rotulo_detalhes), detalhes);
    g_free(detalhes);
    app->bytes_anteriores = bytes;
    return G_SOURCE_CONTINUE;
}

static void iniciar_transmissao(GtkButton *botao, gpointer dados)
{
    (void)botao;
    Servidor *app = dados;
    if (app->pipeline)
        return;
    g_print("Iniciando transmissao...\n");

    /* 1. Recuperar os valores da interface. */
    ler_interface(app, &app->config);

    /* 2. Configurar e iniciar a pipeline (valida os campos antes de criar). */
    GError *erro = NULL;
    app->pipeline = criar_pipeline_transmissor(&app->config, &erro);
    if (!app->pipeline)
    {
        compat_definir_estado(app->rotulo_estado, COR_ERRO, erro->message);
        g_printerr("[servidor] %s\n", erro->message);
        g_clear_error(&erro);
        return;
    }

    GstBus *barramento = gst_element_get_bus(app->pipeline);
    app->vigia_barramento = gst_bus_add_watch(barramento, ao_mensagem, app);
    gst_object_unref(barramento);

    if (!iniciar_pipeline(app->pipeline, &erro))
    {
        compat_definir_estado(app->rotulo_estado, COR_ERRO, erro->message);
        g_clear_error(&erro);
        interromper(app);
        return;
    }

    gchar *descricao = descrever_transmissor(&app->config);
    g_print("[servidor] Equivalente gst-launch:\n  %s\n", descricao);
    gtk_label_set_text(GTK_LABEL(app->rotulo_pipeline), descricao);
    g_free(descricao);

    app->inicio_us = g_get_monotonic_time();
    app->bytes_anteriores = 0;
    app->temporizador = g_timeout_add_seconds(1, atualizar_estatisticas, app);
    habilitar_campos(app, TRUE);
    compat_definir_estado(app->rotulo_estado, COR_AGUARDANDO, "Iniciando a pipeline...");
}

static void ao_fechar(GtkWidget *janela, gpointer dados)
{
    (void)janela;
    Servidor *app = dados;
    app->fechando = TRUE;
    interromper(app);
    g_main_loop_quit(app->loop);
}

static GtkWidget *novo_check(const char *texto)
{
    GtkWidget *check = gtk_check_button_new_with_label(texto);
    compat_check_definir(check, TRUE);
    return check;
}

static void montar_janela(Servidor *app)
{
    static const char *const ids_padrao[] = {"ball", "smpte", "snow", "pinwheel", NULL};
    static const char *const txt_padrao[] = {"Bola (ball)", "Barras SMPTE", "Ruido (snow, pior caso)",
                                             "Catavento (pinwheel)", NULL};
    static const char *const ids_res[] = {"320x240", "640x360", "1280x720", NULL};
    static const char *const txt_res[] = {"320 x 240", "640 x 360", "1280 x 720", NULL};
    static const char *const ids_fps[] = {"15", "25", "30", NULL};
    static const char *const txt_fps[] = {"15 fps", "25 fps", "30 fps", NULL};
    static const char *const ids_preset[] = {"ultrafast", "superfast", "veryfast", "faster", "fast", "medium", NULL};

    app->janela = compat_janela_nova();
    gtk_window_set_title(GTK_WINDOW(app->janela), "Servidor Multimidia - Transmissor");
    gtk_window_set_default_size(GTK_WINDOW(app->janela), 480, -1);
    g_signal_connect(app->janela, "destroy", G_CALLBACK(ao_fechar), app);

    GtkWidget *caixa = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    compat_margem(caixa, 12);
    compat_janela_filho(app->janela, caixa);

    /* Destino */
    GtkWidget *grade = compat_grade_nova();
    app->entrada_ip = gtk_entry_new();
    compat_entrada_definir(app->entrada_ip, "127.0.0.1");
    gtk_entry_set_placeholder_text(GTK_ENTRY(app->entrada_ip), "IP do receptor, ex.: 192.168.0.10");
    app->spin_porta = gtk_spin_button_new_with_range(1, 65535, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(app->spin_porta), PORTA_PADRAO);
    compat_grade_linha(grade, 0, "IP de destino", app->entrada_ip);
    compat_grade_linha(grade, 1, "Porta UDP", app->spin_porta);
    compat_box_adicionar(caixa, compat_frame_novo("Destino", grade));

    /* Qualidade */
    grade = compat_grade_nova();
    app->combo_padrao = compat_combo_novo(ids_padrao, txt_padrao, "ball");
    app->combo_resolucao = compat_combo_novo(ids_res, txt_res, "640x360");
    app->combo_fps = compat_combo_novo(ids_fps, txt_fps, "25");
    app->spin_bitrate = gtk_spin_button_new_with_range(100, 8000, 100);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(app->spin_bitrate), 500);
    app->combo_preset = compat_combo_novo(ids_preset, ids_preset, "ultrafast");
    compat_grade_linha(grade, 0, "Imagem de teste", app->combo_padrao);
    compat_grade_linha(grade, 1, "Resolucao", app->combo_resolucao);
    compat_grade_linha(grade, 2, "Taxa de quadros", app->combo_fps);
    compat_grade_linha(grade, 3, "Bitrate (kbps)", app->spin_bitrate);
    compat_grade_linha(grade, 4, "speed-preset (x264)", app->combo_preset);
    compat_box_adicionar(caixa, compat_frame_novo("Qualidade", grade));

    /* Ajustes investigados na Parte 1.3: desmarcar tudo volta a pipeline da atividade anterior. */
    GtkWidget *ajustes = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
    compat_margem(ajustes, 8);
    app->check_keyint = novo_check("x264enc key-int-max = FPS (1 quadro-chave por segundo)");
    app->check_zerolatency = novo_check("x264enc tune=zerolatency (sem B-frames nem lookahead)");
    app->check_config = novo_check("h264parse config-interval=-1 (SPS/PPS em todo quadro-chave)");
    app->check_alinhamento = novo_check("mpegtsmux alignment=7 (1316 bytes por datagrama)");
    app->check_sync = novo_check("udpsink sync=false (envia assim que codifica)");
    compat_box_adicionar(ajustes, app->check_keyint);
    compat_box_adicionar(ajustes, app->check_zerolatency);
    compat_box_adicionar(ajustes, app->check_config);
    compat_box_adicionar(ajustes, app->check_alinhamento);
    compat_box_adicionar(ajustes, app->check_sync);
    compat_box_adicionar(caixa, compat_frame_novo("Ajustes da pipeline (Parte 1.3)", ajustes));

    /* Botoes */
    GtkWidget *botoes = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_box_set_homogeneous(GTK_BOX(botoes), TRUE);
    app->botao_iniciar = gtk_button_new_with_label("Iniciar");
    app->botao_parar = gtk_button_new_with_label("Interromper");
    g_signal_connect(app->botao_iniciar, "clicked", G_CALLBACK(iniciar_transmissao), app);
    g_signal_connect(app->botao_parar, "clicked", G_CALLBACK(interromper_transmissao), app);
    compat_box_adicionar(botoes, app->botao_iniciar);
    compat_box_adicionar(botoes, app->botao_parar);
    compat_box_adicionar(caixa, botoes);

    /* Estado */
    app->rotulo_estado = compat_rotulo_info();
    app->rotulo_detalhes = compat_rotulo_info();
    app->rotulo_pipeline = compat_rotulo_info();
    compat_box_adicionar(caixa, app->rotulo_estado);
    compat_box_adicionar(caixa, app->rotulo_detalhes);
    compat_box_adicionar(caixa, app->rotulo_pipeline);
    compat_definir_estado(app->rotulo_estado, COR_PARADO, "Parado");

    habilitar_campos(app, FALSE);
}

int main(int argc, char *argv[])
{
    gst_init(&argc, &argv);
    compat_gtk_init(&argc, &argv);

    OpcoesDemo opcoes = compat_ler_opcoes(argc, argv);

    Servidor app = {0};
    app.loop = g_main_loop_new(NULL, FALSE);
    montar_janela(&app);
    compat_mostrar(app.janela);
    compat_aplicar_opcoes(&opcoes, app.janela, app.botao_iniciar);

    g_main_loop_run(app.loop); /* loop de eventos: interface e GstBus no mesmo contexto */
    g_main_loop_unref(app.loop);
    return 0;
}
