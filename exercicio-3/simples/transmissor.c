/*
 * transmissor.c - versao curta do transmissor do exercicio 3 (audio RTP sobre UDP).
 *
 *   audiotestsrc (seno 440 Hz) -> audioconvert -> audioresample -> audio/x-raw 8000 Hz mono
 *     -> mulawenc (G.711 mu-law = PCMU) -> rtppcmupay (pacotes RTP, payload type 0)
 *     -> udpsink host=IP port=PORTA
 *
 * Etapas do streaming que aparecem aqui:
 *   CAPTURA/GERACAO -> audiotestsrc (ou autoaudiosrc para microfone)
 *   CODIFICACAO     -> mulawenc: 16 bits viram 8 bits por amostra (compressao logaritmica)
 *                      8000 amostras/s x 8 bits = 64 kbit/s
 *   EMPACOTAMENTO   -> rtppcmupay: poe o cabecalho RTP (seq, timestamp, SSRC, PT=0)
 *   TRANSMISSAO     -> udpsink: envia cada pacote RTP num datagrama UDP
 *
 * Uso: ./build/transmissor [IP_DESTINO] [PORTA] [SEGUNDOS]
 *   ex: ./build/transmissor 127.0.0.1 5004 15
 *   SEGUNDOS = 0 roda ate fechar (Ctrl+C).
 *
 * Compilar:
 *   Linux:   mkdir -p build && gcc transmissor.c -o build/transmissor $(pkg-config --cflags --libs gstreamer-1.0)
 *   Windows: powershell -ExecutionPolicy Bypass -File scripts/compilar-simples.ps1 exercicio-3/simples/transmissor.c
 */
#include <gst/gst.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
    gst_init(&argc, &argv);

    const gchar *destino = (argc > 1) ? argv[1] : "127.0.0.1";
    int porta = (argc > 2) ? atoi(argv[2]) : 5004;
    int segundos = (argc > 3) ? atoi(argv[3]) : 15;

    /* Validar ANTES de montar: g_hostname_is_ip_address aceita IPv4/IPv6 literal. */
    if (!g_hostname_is_ip_address(destino) || porta < 1 || porta > 65535 || segundos < 0)
    {
        g_printerr("Uso: %s [IP_DESTINO] [PORTA 1-65535] [SEGUNDOS]\n", argv[0]);
        return 1;
    }

    /* is-live=true: a fonte gera no ritmo do relogio (tempo real), como um
     * microfone. Sem isso ela geraria o mais rapido possivel e inundaria a rede.
     * "audio/x-raw,rate=8000,channels=1": PCMU exige 8 kHz mono. */
    const gchar *descricao =
        "audiotestsrc is-live=true wave=sine freq=440 "
        "! audioconvert ! audioresample "
        "! audio/x-raw,rate=8000,channels=1 "
        "! mulawenc "
        "! rtppcmupay pt=0 "
        "! udpsink name=rede";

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

    /* host (string) e port (gint) do udpsink: para ONDE vai cada datagrama. */
    GstElement *rede = gst_bin_get_by_name(GST_BIN(pipeline), "rede");
    g_object_set(rede, "host", destino, "port", porta, NULL);
    gst_object_unref(rede);

    if (gst_element_set_state(pipeline, GST_STATE_PLAYING) == GST_STATE_CHANGE_FAILURE)
    {
        g_printerr("Falha ao iniciar.\n");
        gst_object_unref(pipeline);
        return 1;
    }
    g_print("Transmitindo tom de 440 Hz em RTP/PCMU para %s:%d\n", destino, porta);

    /* Laco do bus com espera de 1 s: assim conseguimos contar o tempo e parar
     * depois de SEGUNDOS, mesmo sem nenhuma mensagem chegar.
     * UDP nao tem conexao: o transmissor envia mesmo que ninguem esteja ouvindo. */
    GstBus *bus = gst_element_get_bus(pipeline);
    int passados = 0;
    int resultado = 0;
    while (segundos == 0 || passados < segundos)
    {
        GstMessage *msg = gst_bus_timed_pop_filtered(
            bus, GST_SECOND, (GstMessageType)(GST_MESSAGE_ERROR | GST_MESSAGE_EOS));
        if (!msg) /* NULL = passou 1 s sem mensagem: normal */
        {
            passados++;
            continue;
        }
        if (GST_MESSAGE_TYPE(msg) == GST_MESSAGE_ERROR)
        {
            GError *falha = NULL;
            gst_message_parse_error(msg, &falha, NULL);
            g_printerr("Erro em %s: %s\n", GST_OBJECT_NAME(msg->src), falha->message);
            g_clear_error(&falha);
            resultado = 1;
        }
        gst_message_unref(msg);
        break;
    }

    g_print("Encerrando.\n");
    gst_element_set_state(pipeline, GST_STATE_NULL);
    gst_object_unref(bus);
    gst_object_unref(pipeline);
    return resultado;
}
