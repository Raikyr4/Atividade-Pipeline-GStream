/*
 * gtk_servidor.c - interface GTK minima do TRANSMISSOR de video (exercicio 5).
 *
 * Janela com: IP de destino, porta, resolucao, bitrate, botoes Iniciar / Interromper
 * e um rotulo de estado. Ao clicar em Iniciar, monta e toca a pipeline:
 *
 *   videotestsrc -> LxA@25 -> videoconvert -> x264enc -> h264parse -> mpegtsmux -> udpsink
 *
 * Regras de ouro de GStreamer + GTK (perguntas provaveis):
 *   1. NUNCA bloquear dentro de um callback de botao. Nada de gst_bus_timed_pop
 *      com espera infinita ali: a janela congelaria.
 *   2. Mensagens do bus chegam pelo gst_bus_add_watch, que roda no MESMO loop
 *      principal da GTK (o loop que g_application_run executa).
 *   3. gst_element_set_state(PLAYING) volta na hora (ASYNC): o resultado real
 *      (erro ou PLAYING) chega depois pelo bus.
 *   4. Validar os campos ANTES de criar a pipeline e mostrar o erro na janela.
 *   5. Interromper = estado NULL + gst_object_unref + remover a vigia do bus.
 *
 * Funciona com GTK 3 e GTK 4: as poucas funcoes diferentes estao nas macros abaixo.
 *
 * Compilar:
 *   Linux GTK 3: mkdir -p build && gcc gtk_servidor.c -o build/gtk_servidor $(pkg-config --cflags --libs gtk+-3.0 gstreamer-1.0)
 *   Linux GTK 4: mkdir -p build && gcc gtk_servidor.c -o build/gtk_servidor $(pkg-config --cflags --libs gtk4 gstreamer-1.0)
 *   Windows:     powershell -ExecutionPolicy Bypass -File scripts/compilar-simples.ps1 exercicio-5/simples/gtk_servidor.c -Gtk gtk4
 * (GtkComboBoxText e "deprecated" no GTK 4.10+: gera aviso, mas compila e funciona.)
 */
#include <gst/gst.h>
#include <gtk/gtk.h>
#include <stdio.h> /* sscanf */

/* ---------- Diferencas GTK 3 x GTK 4 ---------- */
#if GTK_CHECK_VERSION(4, 0, 0)
#define COLOCAR_NA_JANELA(janela, filho) gtk_window_set_child(GTK_WINDOW(janela), (filho))
#define LER_TEXTO(entrada) gtk_editable_get_text(GTK_EDITABLE(entrada))
#define ESCREVER_TEXTO(entrada, texto) gtk_editable_set_text(GTK_EDITABLE(entrada), (texto))
#define MOSTRAR_JANELA(janela) gtk_window_present(GTK_WINDOW(janela))
#else
#define COLOCAR_NA_JANELA(janela, filho) gtk_container_add(GTK_CONTAINER(janela), (filho))
#define LER_TEXTO(entrada) gtk_entry_get_text(GTK_ENTRY(entrada))
#define ESCREVER_TEXTO(entrada, texto) gtk_entry_set_text(GTK_ENTRY(entrada), (texto))
#define MOSTRAR_JANELA(janela) gtk_widget_show_all(janela)
#endif

/* Estado do programa. Global para simplificar (um servidor por janela). */
static struct
{
    GtkWidget *campo_ip;
    GtkWidget *campo_porta;
    GtkWidget *campo_resolucao;
    GtkWidget *campo_bitrate;
    GtkWidget *botao_iniciar;
    GtkWidget *botao_parar;
    GtkWidget *rotulo_estado;
    GstElement *pipeline;
    guint vigia_bus; /* id devolvido por gst_bus_add_watch (0 = nenhuma) */
} app;

static void mostrar_estado(const gchar *texto)
{
    gtk_label_set_text(GTK_LABEL(app.rotulo_estado), texto);
    g_print("[servidor] %s\n", texto);
}

/* Habilita/desabilita botoes conforme estiver transmitindo ou nao. */
static void ajustar_botoes(gboolean transmitindo)
{
    gtk_widget_set_sensitive(app.botao_iniciar, !transmitindo);
    gtk_widget_set_sensitive(app.botao_parar, transmitindo);
}

/* Para e libera a pipeline. Pode ser chamada varias vezes sem problema. */
static void parar_pipeline(void)
{
    if (app.vigia_bus)
    {
        g_source_remove(app.vigia_bus);
        app.vigia_bus = 0;
    }
    if (app.pipeline)
    {
        gst_element_set_state(app.pipeline, GST_STATE_NULL); /* fecha socket, para threads */
        gst_object_unref(app.pipeline);
        app.pipeline = NULL;
    }
}

/* ---------- Mensagens do bus (rodam no loop da GTK: pode mexer na janela) ---------- */
static gboolean ao_receber_mensagem(GstBus *bus, GstMessage *msg, gpointer dados)
{
    (void)bus;
    (void)dados;

    if (GST_MESSAGE_TYPE(msg) == GST_MESSAGE_ERROR)
    {
        GError *falha = NULL;
        gst_message_parse_error(msg, &falha, NULL);
        gchar *texto = g_strdup_printf("Erro: %s", falha->message);
        mostrar_estado(texto);
        g_free(texto);
        g_clear_error(&falha);

        /* Retornar FALSE remove esta vigia. Zeramos o id para parar_pipeline
         * nao tentar remove-la de novo (daria aviso "Source ID not found"). */
        app.vigia_bus = 0;
        parar_pipeline();
        ajustar_botoes(FALSE);
        return FALSE;
    }

    /* So nos interessa a mudanca de estado da PIPELINE (nao de cada elemento). */
    if (GST_MESSAGE_TYPE(msg) == GST_MESSAGE_STATE_CHANGED && GST_MESSAGE_SRC(msg) == GST_OBJECT(app.pipeline))
    {
        GstState antigo, novo, pendente;
        gst_message_parse_state_changed(msg, &antigo, &novo, &pendente);
        if (novo == GST_STATE_PLAYING)
            mostrar_estado("Transmitindo");
    }
    return TRUE;
}

/* ---------- Botao Iniciar ---------- */
static void ao_clicar_iniciar(GtkWidget *botao, gpointer dados)
{
    (void)botao;
    (void)dados;

    /* 1. Ler os valores da interface. */
    const gchar *ip = LER_TEXTO(app.campo_ip);
    int porta = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(app.campo_porta));
    int bitrate = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(app.campo_bitrate));
    gchar *resolucao = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(app.campo_resolucao));
    int largura = 0, altura = 0;
    if (resolucao)
    {
        sscanf(resolucao, "%dx%d", &largura, &altura); /* "640x360" -> 640 e 360 */
        g_free(resolucao);
    }

    /* 2. Validar antes de criar qualquer coisa. */
    if (!g_hostname_is_ip_address(ip))
    {
        mostrar_estado("Erro: IP de destino invalido (ex.: 192.168.0.10)");
        return;
    }
    if (largura <= 0 || altura <= 0)
    {
        mostrar_estado("Erro: escolha uma resolucao");
        return;
    }

    /* 3. Montar a pipeline. O IP foi validado, entao pode ir no texto. */
    gchar *descricao = g_strdup_printf(
        "videotestsrc is-live=true pattern=ball "
        "! video/x-raw,width=%d,height=%d,framerate=25/1 ! videoconvert "
        "! x264enc bitrate=%d speed-preset=ultrafast tune=zerolatency key-int-max=25 "
        "! h264parse config-interval=-1 ! mpegtsmux alignment=7 "
        "! udpsink host=%s port=%d sync=false",
        largura, altura, bitrate, ip, porta);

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

    /* 4. Vigiar o bus pelo loop principal (nao bloqueia). */
    GstBus *bus = gst_element_get_bus(app.pipeline);
    app.vigia_bus = gst_bus_add_watch(bus, ao_receber_mensagem, NULL);
    gst_object_unref(bus);

    /* 5. PLAYING. Volta na hora; erros posteriores chegam pelo bus. */
    if (gst_element_set_state(app.pipeline, GST_STATE_PLAYING) == GST_STATE_CHANGE_FAILURE)
    {
        mostrar_estado("Erro: a pipeline recusou PLAYING");
        parar_pipeline();
        return;
    }
    mostrar_estado("Iniciando...");
    ajustar_botoes(TRUE);
}

/* ---------- Botao Interromper ---------- */
static void ao_clicar_parar(GtkWidget *botao, gpointer dados)
{
    (void)botao;
    (void)dados;
    parar_pipeline();
    mostrar_estado("Parado");
    ajustar_botoes(FALSE);
}

/* Cria um rotulo alinhado a esquerda (para a coluna de nomes dos campos). */
static GtkWidget *rotulo(const gchar *texto)
{
    GtkWidget *r = gtk_label_new(texto);
    gtk_widget_set_halign(r, GTK_ALIGN_START);
    return r;
}

/* ---------- Montar a janela (sinal "activate" da GtkApplication) ---------- */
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
    gtk_window_set_title(GTK_WINDOW(janela), "Servidor de video (transmissor)");
    gtk_window_set_default_size(GTK_WINDOW(janela), 380, -1);

    /* GtkGrid: tabela de linhas e colunas. gtk_grid_attach(grade, widget, coluna, linha, largura, altura). */
    GtkWidget *grade = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grade), 8);
    gtk_grid_set_column_spacing(GTK_GRID(grade), 8);
    gtk_widget_set_margin_top(grade, 12);
    gtk_widget_set_margin_bottom(grade, 12);
    gtk_widget_set_margin_start(grade, 12);
    gtk_widget_set_margin_end(grade, 12);

    app.campo_ip = gtk_entry_new();
    ESCREVER_TEXTO(app.campo_ip, "127.0.0.1");

    /* gtk_spin_button_new_with_range(minimo, maximo, passo): ja limita a faixa valida. */
    app.campo_porta = gtk_spin_button_new_with_range(1, 65535, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(app.campo_porta), 5000);

    app.campo_resolucao = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.campo_resolucao), "320x240");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.campo_resolucao), "640x360");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.campo_resolucao), "1280x720");
    gtk_combo_box_set_active(GTK_COMBO_BOX(app.campo_resolucao), 1);

    app.campo_bitrate = gtk_spin_button_new_with_range(50, 20000, 50);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(app.campo_bitrate), 500);

    app.botao_iniciar = gtk_button_new_with_label("Iniciar");
    app.botao_parar = gtk_button_new_with_label("Interromper");
    app.rotulo_estado = gtk_label_new("Parado");

    /* g_signal_connect(objeto, "sinal", funcao, dados): liga o clique a funcao. */
    g_signal_connect(app.botao_iniciar, "clicked", G_CALLBACK(ao_clicar_iniciar), NULL);
    g_signal_connect(app.botao_parar, "clicked", G_CALLBACK(ao_clicar_parar), NULL);

    gtk_grid_attach(GTK_GRID(grade), rotulo("IP de destino"), 0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grade), app.campo_ip, 1, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grade), rotulo("Porta UDP"), 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grade), app.campo_porta, 1, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grade), rotulo("Resolucao"), 0, 2, 1, 1);
    gtk_grid_attach(GTK_GRID(grade), app.campo_resolucao, 1, 2, 1, 1);
    gtk_grid_attach(GTK_GRID(grade), rotulo("Bitrate (kbit/s)"), 0, 3, 1, 1);
    gtk_grid_attach(GTK_GRID(grade), app.campo_bitrate, 1, 3, 1, 1);
    gtk_grid_attach(GTK_GRID(grade), app.botao_iniciar, 0, 4, 1, 1);
    gtk_grid_attach(GTK_GRID(grade), app.botao_parar, 1, 4, 1, 1);
    gtk_grid_attach(GTK_GRID(grade), app.rotulo_estado, 0, 5, 2, 1); /* ocupa 2 colunas */

    COLOCAR_NA_JANELA(janela, grade);
    g_signal_connect(janela, "destroy", G_CALLBACK(ao_fechar), NULL);
    ajustar_botoes(FALSE);
    MOSTRAR_JANELA(janela);
}

int main(int argc, char *argv[])
{
    /* gst_init antes da GTK: deixa o GStreamer pronto para os callbacks. */
    gst_init(&argc, &argv);

    GtkApplication *aplicacao = gtk_application_new("br.edu.multimidia.servidor", (GApplicationFlags)0);
    g_signal_connect(aplicacao, "activate", G_CALLBACK(ao_ativar), NULL);

    /* Roda o loop principal ate a janela ser fechada. */
    int status = g_application_run(G_APPLICATION(aplicacao), argc, argv);

    /* Janela fechada: garantir que a pipeline foi liberada. */
    parar_pipeline();
    g_object_unref(aplicacao);
    return status;
}
