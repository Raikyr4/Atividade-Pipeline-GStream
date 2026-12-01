/*
 * transmissor.c - versao curta do transmissor do exercicio 4 (audio entre DISPOSITIVOS).
 *
 * Diferencas para o exercicio 3:
 *   - IP de destino OBRIGATORIO (outra maquina), validado.
 *   - Escolha da fonte: seno, bipe (bom para perceber o atraso) ou mic (microfone).
 *   - max-ptime = 20 ms: cada pacote RTP leva 20 ms de audio (padrao de VoIP).
 *       20 ms x 8000 amostras/s = 160 amostras = 160 bytes de PCMU por pacote.
 *       ~50 pacotes por segundo. Perder um pacote corta so 20 ms de som.
 *   - "simular": insere netsim, que atrasa e descarta pacotes de proposito
 *     (para ver o jitter buffer trabalhar mesmo em rede local).
 *
 *   FONTE -> audioconvert -> audioresample -> 8000 Hz mono -> mulawenc
 *     -> rtppcmupay pt=0 max-ptime=20ms -> [netsim] -> udpsink host=IP port=PORTA
 *
 * Uso: ./build/transmissor IP_DESTINO [PORTA] [seno|bipe|mic] [simular]
 *   ex: ./build/transmissor 192.168.0.20 5004 bipe
 *       ./build/transmissor 127.0.0.1 5004 seno simular
 *
 * Compilar:
 *   Linux:   mkdir -p build && gcc transmissor.c -o build/transmissor $(pkg-config --cflags --libs gstreamer-1.0)
 *   Windows: powershell -ExecutionPolicy Bypass -File scripts/compilar-simples.ps1 exercicio-4/simples/transmissor.c
 */
#include <gst/gst.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char *argv[])
{
    gst_init(&argc, &argv);

    if (argc < 2)
    {
        g_printerr("Uso: %s IP_DESTINO [PORTA] [seno|bipe|mic] [simular]\n", argv[0]);
        return 1;
    }
    const gchar *destino = argv[1];
    int porta = (argc > 2) ? atoi(argv[2]) : 5004;
    const gchar *tipo_fonte = (argc > 3) ? argv[3] : "seno";
    gboolean simular = (argc > 4) && strcmp(argv[4], "simular") == 0;

    if (!g_hostname_is_ip_address(destino))
    {
        g_printerr("IP invalido: %s (ex.: 192.168.0.20)\n", destino);
        return 1;
    }
    if (porta < 1 || porta > 65535)
    {
        g_printerr("Porta invalida: %d\n", porta);
        return 1;
    }

    /* Trecho de texto da fonte conforme a escolha. */
    const gchar *fonte;
    if (strcmp(tipo_fonte, "bipe") == 0)
        fonte = "audiotestsrc is-live=true wave=ticks"; /* um clique por segundo */
    else if (strcmp(tipo_fonte, "mic") == 0)
        fonte = "autoaudiosrc"; /* microfone padrao do sistema (ja e "ao vivo") */
    else
        fonte = "audiotestsrc is-live=true wave=sine freq=440";

    /* netsim (gst-plugins-bad): 30% dos pacotes atrasados de 0 a 120 ms e 1% descartados.
     * Sem "simular" fica uma string vazia e o udpsink vem direto. */
    const gchar *rede_ruim = simular
        ? "! netsim delay-probability=0.3 min-delay=0 max-delay=120 drop-probability=0.01 "
        : "";

    /* g_strdup_printf monta a pipeline. O IP ja foi validado, entao e seguro
     * coloca-lo no texto (nao tem espacos nem "!" que quebrariam a sintaxe).
     * max-ptime e em NANOssegundos: 20 ms = 20000000 ns. */
    gchar *descricao = g_strdup_printf(
        "%s ! audioconvert ! audioresample ! audio/x-raw,rate=8000,channels=1 "
        "! mulawenc ! rtppcmupay pt=0 max-ptime=20000000 "
        "%s"
        "! udpsink host=%s port=%d",
        fonte, rede_ruim, destino, porta);
    g_print("Pipeline: %s\n", descricao);

    GError *erro = NULL;
    GstElement *pipeline = gst_parse_launch(descricao, &erro);
    g_free(descricao);
    if (erro)
    {
        /* Ex.: "no element netsim" se gst-plugins-bad nao estiver instalado. */
        g_printerr("Erro ao montar: %s\n", erro->message);
        g_clear_error(&erro);
        if (pipeline)
            gst_object_unref(pipeline);
        return 1;
    }

    if (gst_element_set_state(pipeline, GST_STATE_PLAYING) == GST_STATE_CHANGE_FAILURE)
    {
        g_printerr("Falha ao iniciar (microfone indisponivel?).\n");
        gst_object_unref(pipeline);
        return 1;
    }
    g_print("Transmitindo '%s' para %s:%d%s. Ctrl+C para parar.\n", tipo_fonte, destino, porta,
            simular ? " com rede simulada" : "");

    /* Espera para sempre por erro/EOS. Erros tipicos aqui:
     * "Error sending UDP packets" = rede inacessivel (Wi-Fi caiu, IP errado de sub-rede). */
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
