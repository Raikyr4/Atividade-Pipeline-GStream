/*
 * 01_esqueleto.c - ESQUELETO BASE de qualquer aplicacao GStreamer.
 *
 * Todo programa da materia segue estes 6 passos. Decore esta ordem:
 *
 *   1. gst_init()                 inicializa a biblioteca (plugins, tipos, debug)
 *   2. montar a pipeline          gst_parse_launch("a ! b ! c") ou elemento por elemento
 *   3. configurar propriedades    g_object_set(elemento, "nome", valor, NULL)
 *   4. PLAYING                    gst_element_set_state(pipeline, GST_STATE_PLAYING)
 *   5. esperar ERROR ou EOS       ler mensagens do GstBus
 *   6. NULL + unref               gst_element_set_state(pipeline, GST_STATE_NULL); gst_object_unref()
 *
 * Pipeline deste exemplo (gera um video de teste e mostra numa janela):
 *
 *   videotestsrc -> capsfilter (320x240, 30 fps) -> videoconvert -> autovideosink
 *
 * Compilar:
 *   Linux:   mkdir -p build && gcc 01_esqueleto.c -o build/01_esqueleto $(pkg-config --cflags --libs gstreamer-1.0)
 *   Windows: powershell -ExecutionPolicy Bypass -File scripts/compilar-simples.ps1 exercicio-1/simples/01_esqueleto.c
 * Executar:
 *   ./build/01_esqueleto
 */
#include <gst/gst.h>

int main(int argc, char *argv[])
{
    /* ---------- 1. Inicializar ----------
     * Precisa vir antes de qualquer outra funcao gst_*. Recebe &argc/&argv
     * para tratar opcoes como --gst-debug-level=3 (pode passar NULL, NULL). */
    gst_init(&argc, &argv);

    /* ---------- 2. Montar a pipeline com texto ----------
     * Mesma sintaxe do gst-launch-1.0: "!" liga um elemento ao proximo.
     * "video/x-raw,width=..." sozinho entre "!" vira um capsfilter: ele NAO
     * converte nada, apenas exige esse formato. Quem gera o formato e o
     * elemento anterior (videotestsrc obedece as caps pedidas).
     * num-buffers=150: a fonte para depois de 150 quadros (5 s a 30 fps) e
     * envia EOS (End Of Stream). Sem isso o video seria infinito. */
    const gchar *descricao =
        "videotestsrc pattern=ball num-buffers=150 "
        "! video/x-raw,width=320,height=240,framerate=30/1 "
        "! videoconvert "          /* converte o formato de pixel para o que a janela aceita */
        "! autovideosink";         /* escolhe o sink de video do sistema (janela) */

    GError *erro = NULL;
    GstElement *pipeline = gst_parse_launch(descricao, &erro);

    /* gst_parse_launch pode devolver pipeline E erro ao mesmo tempo (montagem
     * parcial, ex.: plugin ausente). Por isso testamos os dois. */
    if (erro != NULL)
    {
        g_printerr("Erro ao montar a pipeline: %s\n", erro->message);
        g_clear_error(&erro);
        if (pipeline)
            gst_object_unref(pipeline);
        return 1;
    }

    /* ---------- 3. (sem propriedades extras neste exemplo) ---------- */

    /* ---------- 4. Colocar em PLAYING ----------
     * Estados: NULL -> READY -> PAUSED -> PLAYING. O GStreamer passa pelos
     * intermediarios sozinho. O retorno pode ser ASYNC (normal): a mudanca
     * termina em outra thread. So FAILURE indica erro imediato. */
    if (gst_element_set_state(pipeline, GST_STATE_PLAYING) == GST_STATE_CHANGE_FAILURE)
    {
        g_printerr("Nao foi possivel colocar a pipeline em PLAYING.\n");
        gst_object_unref(pipeline);
        return 1;
    }
    g_print("Rodando... (feche quando terminar os 150 quadros)\n");

    /* ---------- 5. Esperar ERROR ou EOS pelo barramento (bus) ----------
     * O bus leva MENSAGENS de controle (erro, fim, mudanca de estado) das
     * threads de streaming para a aplicacao. Os dados (quadros) NAO passam
     * pelo bus: passam pelos pads entre os elementos.
     * GST_CLOCK_TIME_NONE = esperar para sempre. O cast (GstMessageType)
     * e necessario em C++ porque A|B vira int. */
    GstBus *bus = gst_element_get_bus(pipeline);
    GstMessage *msg = gst_bus_timed_pop_filtered(
        bus, GST_CLOCK_TIME_NONE, (GstMessageType)(GST_MESSAGE_ERROR | GST_MESSAGE_EOS));

    if (msg != NULL)
    {
        if (GST_MESSAGE_TYPE(msg) == GST_MESSAGE_ERROR)
        {
            GError *falha = NULL;
            gchar *depuracao = NULL;
            gst_message_parse_error(msg, &falha, &depuracao);
            /* GST_OBJECT_NAME(msg->src) diz QUAL elemento falhou. */
            g_printerr("Erro em %s: %s\n", GST_OBJECT_NAME(msg->src), falha->message);
            if (depuracao)
                g_printerr("Detalhes: %s\n", depuracao);
            g_clear_error(&falha);
            g_free(depuracao);
        }
        else
        {
            g_print("EOS: fim do fluxo.\n");
        }
        gst_message_unref(msg);
    }

    /* ---------- 6. Encerrar e liberar ----------
     * Sempre voltar para NULL ANTES do unref: libera janela, sockets,
     * arquivos e para as threads. Depois liberar cada referencia obtida. */
    gst_element_set_state(pipeline, GST_STATE_NULL);
    gst_object_unref(bus);
    gst_object_unref(pipeline);
    return 0;
}
