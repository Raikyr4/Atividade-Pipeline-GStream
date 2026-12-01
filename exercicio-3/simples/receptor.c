/*
 * receptor.c - versao curta do receptor do exercicio 3 (audio RTP sobre UDP).
 *
 *   udpsrc port=PORTA caps=application/x-rtp,...PCMU...
 *     -> rtpjitterbuffer latency=MS (reordena e absorve jitter)
 *     -> rtppcmudepay (tira o cabecalho RTP) -> mulawdec (PCMU -> PCM 16 bits)
 *     -> audioconvert -> audioresample -> autoaudiosink (alto-falante)
 *
 * Por que o udpsrc precisa de CAPS? UDP so entrega bytes: nao diz que o
 * conteudo e RTP, nem o codec, nem o relogio. As caps declaram isso e
 * precisam BATER com o transmissor: PCMU, clock-rate 8000, payload 0.
 *
 * O jitter buffer segura cada pacote por ate "latency" ms:
 *   - pacote fora de ordem: reordena pelo numero de sequencia RTP
 *   - pacote que chega depois do prazo: descartado (conta em num-late)
 *   - pacote que nunca chega: conta em num-lost (do-lost=true avisa a jusante)
 * Buffer MAIOR = mais atraso, menos cortes. Buffer MENOR = menos atraso, mais cortes.
 *
 * Uso: ./build/receptor [PORTA] [LATENCIA_MS] [SEGUNDOS]
 *   ex: ./build/receptor 5004 200 20
 *   Inicie o receptor ANTES do transmissor.
 *
 * Compilar:
 *   Linux:   mkdir -p build && gcc receptor.c -o build/receptor $(pkg-config --cflags --libs gstreamer-1.0)
 *   Windows: powershell -ExecutionPolicy Bypass -File scripts/compilar-simples.ps1 exercicio-3/simples/receptor.c
 */
#include <gst/gst.h>
#include <stdlib.h>

/* Le e imprime as estatisticas do rtpjitterbuffer (propriedade "stats"). */
static void mostrar_estatisticas(GstElement *jitter)
{
    GstStructure *stats = NULL;
    g_object_get(jitter, "stats", &stats, NULL); /* devolve uma COPIA: precisa liberar */
    if (!stats)
        return;

    guint64 recebidos = 0, perdidos = 0, atrasados = 0, duplicados = 0, jitter_ns = 0;
    gst_structure_get_uint64(stats, "num-pushed", &recebidos);      /* entregues adiante */
    gst_structure_get_uint64(stats, "num-lost", &perdidos);         /* nunca chegaram */
    gst_structure_get_uint64(stats, "num-late", &atrasados);        /* chegaram depois do prazo */
    gst_structure_get_uint64(stats, "num-duplicates", &duplicados); /* repetidos */
    gst_structure_get_uint64(stats, "avg-jitter", &jitter_ns);      /* media, em nanossegundos */

    double perda = (recebidos + perdidos) ? 100.0 * perdidos / (recebidos + perdidos) : 0.0;
    g_print("recebidos=%" G_GUINT64_FORMAT " perdidos=%" G_GUINT64_FORMAT " (%.1f%%) atrasados=%" G_GUINT64_FORMAT
            " duplicados=%" G_GUINT64_FORMAT " jitter_medio=%.2f ms\n",
            recebidos, perdidos, perda, atrasados, duplicados, jitter_ns / 1e6);

    gst_structure_free(stats);
}

int main(int argc, char *argv[])
{
    gst_init(&argc, &argv);

    int porta = (argc > 1) ? atoi(argv[1]) : 5004;
    int latencia = (argc > 2) ? atoi(argv[2]) : 200;
    int segundos = (argc > 3) ? atoi(argv[3]) : 20;
    if (porta < 1 || porta > 65535 || latencia < 0 || segundos < 0)
    {
        g_printerr("Uso: %s [PORTA] [LATENCIA_MS] [SEGUNDOS]\n", argv[0]);
        return 1;
    }

    /* As aspas em caps="..." sao necessarias porque o texto tem virgulas. */
    const gchar *descricao =
        "udpsrc name=rede "
        "caps=\"application/x-rtp,media=(string)audio,clock-rate=(int)8000,"
        "encoding-name=(string)PCMU,payload=(int)0\" "
        "! rtpjitterbuffer name=jitter "
        "! rtppcmudepay ! mulawdec "
        "! audioconvert ! audioresample ! autoaudiosink";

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

    GstElement *rede = gst_bin_get_by_name(GST_BIN(pipeline), "rede");
    GstElement *jitter = gst_bin_get_by_name(GST_BIN(pipeline), "jitter");

    g_object_set(rede, "port", porta, NULL);
    /* latency e guint (ms); do-lost e gboolean. */
    g_object_set(jitter, "latency", (guint)latencia, "do-lost", TRUE, NULL);
    gst_object_unref(rede);

    if (gst_element_set_state(pipeline, GST_STATE_PLAYING) == GST_STATE_CHANGE_FAILURE)
    {
        g_printerr("Falha ao iniciar (porta %d em uso?).\n", porta);
        gst_object_unref(jitter);
        gst_object_unref(pipeline);
        return 1;
    }
    g_print("Ouvindo RTP/PCMU na porta %d, jitter buffer de %d ms, por %d s\n", porta, latencia, segundos);

    GstBus *bus = gst_element_get_bus(pipeline);
    int passados = 0;
    while (segundos == 0 || passados < segundos)
    {
        GstMessage *msg = gst_bus_timed_pop_filtered(
            bus, GST_SECOND, (GstMessageType)(GST_MESSAGE_ERROR | GST_MESSAGE_EOS));
        if (!msg)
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
        }
        gst_message_unref(msg);
        break;
    }

    /* Ler as estatisticas ANTES de ir para NULL, como no exercicio original:
     * ao parar, o elemento libera o estado interno da sessao. */
    mostrar_estatisticas(jitter);

    gst_element_set_state(pipeline, GST_STATE_NULL);
    gst_object_unref(jitter);
    gst_object_unref(bus);
    gst_object_unref(pipeline);
    return 0;
}
