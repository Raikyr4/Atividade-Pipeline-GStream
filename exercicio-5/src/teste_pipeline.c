/* Exercicio 5 - teste automatico das funcoes de pipeline.c (sem interface grafica).
 *
 * Para cada cenario, inicia o transmissor, espera ATRASO_S segundos e so entao inicia o receptor
 * (como um cliente que abre depois do servidor). Mede o tempo ate o primeiro pacote e ate o
 * primeiro quadro decodificado, alem do FPS medio. O receptor usa fakesink (sem janela).
 *
 * Uso: teste_pipeline [--porta N] [--duracao S]
 * Codigo de saida 0 quando a pipeline modificada exibe video.
 */
#include "pipeline.h"

#include <string.h>

#define ATRASO_S 2

typedef struct
{
    GMutex trava;
    gint64 inicio_us;
    gint64 primeiro_pacote_us;
    gint64 primeiro_quadro_us;
    guint64 bytes;
    gboolean erro;
} Medida;

static GstPadProbeReturn ao_pacote(GstPad *pad, GstPadProbeInfo *info, gpointer dados)
{
    (void)pad;
    Medida *m = dados;
    g_mutex_lock(&m->trava);
    if (!m->primeiro_pacote_us)
        m->primeiro_pacote_us = g_get_monotonic_time();
    m->bytes += gst_buffer_get_size(GST_PAD_PROBE_INFO_BUFFER(info));
    g_mutex_unlock(&m->trava);
    return GST_PAD_PROBE_OK;
}

static GstPadProbeReturn ao_quadro(GstPad *pad, GstPadProbeInfo *info, gpointer dados)
{
    (void)pad;
    (void)info;
    Medida *m = dados;
    g_mutex_lock(&m->trava);
    m->primeiro_quadro_us = g_get_monotonic_time();
    g_mutex_unlock(&m->trava);
    return GST_PAD_PROBE_REMOVE;
}

static gboolean ao_mensagem(GstBus *bus, GstMessage *msg, gpointer dados)
{
    (void)bus;
    Medida *m = dados;
    if (GST_MESSAGE_TYPE(msg) == GST_MESSAGE_ERROR)
    {
        GError *erro = NULL;
        gst_message_parse_error(msg, &erro, NULL);
        g_printerr("  ERRO de %s: %s\n", GST_OBJECT_NAME(msg->src), erro->message);
        g_clear_error(&erro);
        m->erro = TRUE;
    }
    return G_SOURCE_CONTINUE;
}

static gboolean sair_do_loop(gpointer loop)
{
    g_main_loop_quit(loop);
    return G_SOURCE_REMOVE;
}

/* Roda o loop principal por alguns segundos (mensagens do barramento sao tratadas nele). */
static void aguardar(GMainLoop *loop, guint segundos)
{
    g_timeout_add_seconds(segundos, sair_do_loop, loop);
    g_main_loop_run(loop);
}

static void sonda(GstElement *pipeline, const char *nome, const char *pad_nome, GstPadProbeCallback cb, Medida *m)
{
    GstElement *e = gst_bin_get_by_name(GST_BIN(pipeline), nome);
    GstPad *pad = gst_element_get_static_pad(e, pad_nome);
    gst_pad_add_probe(pad, GST_PAD_PROBE_TYPE_BUFFER, cb, m, NULL);
    gst_object_unref(pad);
    gst_object_unref(e);
}

static guint vigiar(GstElement *pipeline, Medida *m)
{
    GstBus *bus = gst_element_get_bus(pipeline);
    guint id = gst_bus_add_watch(bus, ao_mensagem, m);
    gst_object_unref(bus);
    return id;
}

/* Retorna o numero de quadros exibidos. */
static guint64 cenario(GMainLoop *loop, const char *nome, const ConfigTransmissor *tx, guint duracao)
{
    Medida m;
    memset(&m, 0, sizeof m);
    g_mutex_init(&m.trava);
    GError *erro = NULL;

    gchar *descricao = descrever_transmissor(tx);
    g_print("\n== %s\n  %s\n", nome, descricao);
    g_free(descricao);

    GstElement *transmissor = criar_pipeline_transmissor(tx, &erro);
    if (!transmissor)
    {
        g_printerr("  %s\n", erro->message);
        g_clear_error(&erro);
        return 0;
    }
    guint vigia_tx = vigiar(transmissor, &m);
    iniciar_pipeline(transmissor, NULL);
    aguardar(loop, ATRASO_S); /* o receptor entra depois do transmissor */

    ConfigReceptor rx;
    config_receptor_padrao(&rx);
    rx.porta = tx->porta;
    GstElement *fake = gst_element_factory_make("fakesink", NULL);
    g_object_set(fake, "sync", TRUE, NULL);
    GstElement *receptor = criar_pipeline_receptor(&rx, fake, &erro);
    if (!receptor)
    {
        g_printerr("  %s\n", erro->message);
        g_clear_error(&erro);
        g_source_remove(vigia_tx);
        encerrar_pipeline(&transmissor);
        return 0;
    }
    sonda(receptor, NOME_ENTRADA_UDP, "src", ao_pacote, &m);
    sonda(receptor, NOME_MEDIDOR_FPS, "sink", ao_quadro, &m);
    guint vigia_rx = vigiar(receptor, &m);
    m.inicio_us = g_get_monotonic_time();
    iniciar_pipeline(receptor, NULL);
    aguardar(loop, duracao);

    guint64 quadros = ler_contador(receptor, NOME_MEDIDOR_FPS, "frames-rendered");
    guint64 descartados = ler_contador(receptor, NOME_MEDIDOR_FPS, "frames-dropped");
    guint64 enviados = ler_contador(transmissor, NOME_SAIDA_UDP, "bytes-served");
    g_source_remove(vigia_rx);
    g_source_remove(vigia_tx);
    encerrar_pipeline(&receptor);
    encerrar_pipeline(&transmissor);

    double t_pacote = m.primeiro_pacote_us ? (double)(m.primeiro_pacote_us - m.inicio_us) / G_USEC_PER_SEC : -1;
    double t_quadro = m.primeiro_quadro_us ? (double)(m.primeiro_quadro_us - m.inicio_us) / G_USEC_PER_SEC : -1;
    double fps_video = (t_quadro >= 0 && duracao > t_quadro) ? (double)quadros / (duracao - t_quadro) : 0;
    g_print("  enviados: %.1f KB | recebidos: %.1f KB\n", enviados / 1024.0, m.bytes / 1024.0);
    if (t_pacote >= 0)
        g_print("  1o pacote apos %.2f s\n", t_pacote);
    else
        g_print("  nenhum pacote recebido\n");
    if (t_quadro >= 0)
        g_print("  1o quadro apos %.2f s | %" G_GUINT64_FORMAT " quadros exibidos (%.1f fps desde o 1o) | "
                "%" G_GUINT64_FORMAT " descartados\n",
                t_quadro, quadros, fps_video, descartados);
    else
        g_print("  NENHUM quadro exibido em %u s (ausencia de video)\n", duracao);
    if (m.erro)
        g_print("  houve erro no barramento\n");
    g_mutex_clear(&m.trava);
    return quadros;
}

int main(int argc, char *argv[])
{
    gint porta = 5600;
    gint duracao = 10;
    GOptionEntry opcoes[] = {{"porta", 'p', 0, G_OPTION_ARG_INT, &porta, "Porta UDP do teste", "N"},
                             {"duracao", 'd', 0, G_OPTION_ARG_INT, &duracao, "Segundos de recepcao", "S"},
                             {NULL, 0, 0, 0, NULL, NULL, NULL}};
    GOptionContext *contexto = g_option_context_new("- testa as pipelines do exercicio 5");
    g_option_context_add_main_entries(contexto, opcoes, NULL);
    g_option_context_add_group(contexto, gst_init_get_option_group());
    GError *erro = NULL;
    if (!g_option_context_parse(contexto, &argc, &argv, &erro) || duracao < 3)
    {
        g_printerr("%s\n", erro ? erro->message : "--duracao deve ser >= 3");
        return 2;
    }
    g_option_context_free(contexto);
    gst_init(&argc, &argv);

    GMainLoop *loop = g_main_loop_new(NULL, FALSE);
    g_print("Receptor entra %d s depois do transmissor; recepcao por %d s.\n", ATRASO_S, duracao);

    /* Atividade anterior: so tune=zerolatency, sem os outros ajustes da Parte 1.3. */
    ConfigTransmissor original;
    config_transmissor_padrao(&original);
    original.porta = porta;
    original.key_int_max = original.config_interval = original.alinhamento = original.sem_sync = FALSE;
    guint64 q_original = cenario(loop, "Pipeline original (atividade anterior)", &original, (guint)duracao);

    ConfigTransmissor modificada;
    config_transmissor_padrao(&modificada);
    modificada.porta = porta;
    guint64 q_modificada = cenario(loop, "Pipeline modificada (Parte 1.3)", &modificada, (guint)duracao);

    g_print("\nResultado: original %s video; modificada %s video.\n", q_original ? "exibiu" : "NAO exibiu",
            q_modificada ? "exibiu" : "NAO exibiu");
    g_main_loop_unref(loop);
    return q_modificada > 0 ? 0 : 1;
}
