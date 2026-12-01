/*
 * 02_elementos_na_mao.c - a MESMA pipeline do 01, mas montada elemento por
 * elemento (sem gst_parse_launch). A prova pode pedir qualquer um dos estilos.
 *
 *   videotestsrc -> capsfilter -> videoconvert -> autovideosink
 *
 * Funcoes-chave:
 *   gst_pipeline_new("nome")                  cria a pipeline (um GstBin especial com relogio e bus)
 *   gst_element_factory_make("fabrica","nome") cria um elemento a partir do nome do plugin
 *   gst_bin_add_many(bin, e1, e2, ..., NULL)  coloca os elementos dentro da pipeline
 *   gst_element_link_many(e1, e2, ..., NULL)  liga src de um ao sink do proximo (negocia caps)
 *   g_object_set(e, "prop", valor, NULL)      altera propriedades (a lista termina com NULL)
 *
 * Uso: ./build/02_elementos_na_mao [padrao] [largura] [altura] [fps]
 *   ex: ./build/02_elementos_na_mao smpte 640 480 25
 *
 * Compilar:
 *   Linux:   mkdir -p build && gcc 02_elementos_na_mao.c -o build/02_elementos_na_mao $(pkg-config --cflags --libs gstreamer-1.0)
 *   Windows: powershell -ExecutionPolicy Bypass -File scripts/compilar-simples.ps1 exercicio-1/simples/02_elementos_na_mao.c
 */
#include <gst/gst.h>
#include <stdlib.h> /* atoi */

int main(int argc, char *argv[])
{
    gst_init(&argc, &argv);

    /* Argumentos opcionais com valor padrao. atoi devolve 0 se o texto nao for numero. */
    const gchar *padrao = (argc > 1) ? argv[1] : "ball";
    int largura = (argc > 2) ? atoi(argv[2]) : 320;
    int altura = (argc > 3) ? atoi(argv[3]) : 240;
    int fps = (argc > 4) ? atoi(argv[4]) : 30;
    if (largura <= 0 || altura <= 0 || fps <= 0)
    {
        g_printerr("Largura, altura e fps devem ser numeros positivos.\n");
        return 1;
    }

    /* ---------- Criar os elementos ----------
     * O 1o argumento e a FABRICA (nome do elemento no gst-inspect-1.0).
     * O 2o e um nome nosso (opcional, NULL = automatico) usado para achar o
     * elemento depois com gst_bin_get_by_name. Retorna NULL se o plugin nao existir. */
    GstElement *pipeline = gst_pipeline_new("minha-pipeline");
    GstElement *fonte = gst_element_factory_make("videotestsrc", "fonte");
    GstElement *filtro = gst_element_factory_make("capsfilter", "filtro");
    GstElement *conversor = gst_element_factory_make("videoconvert", "conversor");
    GstElement *saida = gst_element_factory_make("autovideosink", "saida");

    if (!pipeline || !fonte || !filtro || !conversor || !saida)
    {
        g_printerr("Algum elemento nao pode ser criado (plugin ausente?).\n");
        return 1; /* programa curto: o SO libera o resto ao sair */
    }

    /* ---------- Propriedades ----------
     * Tipos precisam bater com a propriedade (veja gst-inspect-1.0 videotestsrc):
     *   num-buffers e gint; is-live e gboolean.
     * "pattern" e um ENUM: gst_util_set_object_arg aceita o apelido em texto
     * ("ball", "smpte", "snow"...) igual ao gst-launch. */
    g_object_set(fonte, "num-buffers", fps * 5, "is-live", TRUE, NULL);
    gst_util_set_object_arg(G_OBJECT(fonte), "pattern", padrao);

    /* Caps: descricao de formato. GST_TYPE_FRACTION recebe DOIS inteiros (fps/1). */
    GstCaps *caps = gst_caps_new_simple("video/x-raw",
                                        "width", G_TYPE_INT, largura,
                                        "height", G_TYPE_INT, altura,
                                        "framerate", GST_TYPE_FRACTION, fps, 1,
                                        NULL);
    g_object_set(filtro, "caps", caps, NULL);
    gst_caps_unref(caps); /* o capsfilter guardou a propria referencia */

    /* ---------- Colocar no bin e ligar ----------
     * gst_bin_add_many transfere a posse: depois disso basta liberar a pipeline.
     * A ligacao so funciona entre elementos do MESMO bin. */
    gst_bin_add_many(GST_BIN(pipeline), fonte, filtro, conversor, saida, NULL);
    if (!gst_element_link_many(fonte, filtro, conversor, saida, NULL))
    {
        g_printerr("Falha ao ligar os elementos (caps incompativeis?).\n");
        gst_object_unref(pipeline);
        return 1;
    }

    /* ---------- Rodar e esperar ---------- */
    if (gst_element_set_state(pipeline, GST_STATE_PLAYING) == GST_STATE_CHANGE_FAILURE)
    {
        g_printerr("Falha ao iniciar.\n");
        gst_object_unref(pipeline);
        return 1;
    }
    g_print("Padrao=%s %dx%d @ %d fps por 5 s\n", padrao, largura, altura, fps);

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
        else
            g_print("EOS.\n");
        gst_message_unref(msg);
    }

    gst_element_set_state(pipeline, GST_STATE_NULL);
    gst_object_unref(bus);
    gst_object_unref(pipeline);
    return 0;
}
