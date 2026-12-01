/*
 * 03_video_dois_ramos.c - versao curta do exercicio 1.
 *
 * Abre um ARQUIVO de video, decodifica e divide os quadros em dois ramos com tee:
 *   - ramo original:   mostra como veio do arquivo
 *   - ramo processado: 320x180, 10 fps, tons de cinza (GRAY8)
 *
 *                                           +-> queue -> videoconvert -> autovideosink        (original)
 *   uridecodebin ~~> queue -> videoconvert -> tee
 *     (pad dinamico)                        +-> queue -> videoscale -> videorate -> videoconvert
 *                                               -> capsfilter(GRAY8,320x180,10/1) -> videoconvert -> autovideosink
 *
 * Conceitos que este codigo mostra:
 *   - PAD DINAMICO ("sometimes"): uridecodebin so cria o pad de saida depois de
 *     descobrir o que tem no arquivo. Por isso ligamos no sinal "pad-added".
 *   - TEE: copia (por referencia, sem duplicar memoria) o mesmo buffer para varios ramos.
 *   - QUEUE em cada ramo: cria uma thread nova; sem ela um ramo bloqueado trava o outro.
 *   - videoscale muda a resolucao, videorate muda o fps (descarta/repete quadros),
 *     videoconvert muda o formato de cor. O capsfilter so EXIGE o resultado.
 *
 * Uso: ./build/03_video_dois_ramos CAMINHO_DO_VIDEO
 *   ex: ./build/03_video_dois_ramos ../midia/exemplo.webm
 *
 * Compilar:
 *   Linux:   mkdir -p build && gcc 03_video_dois_ramos.c -o build/03_video_dois_ramos $(pkg-config --cflags --libs gstreamer-1.0)
 *   Windows: powershell -ExecutionPolicy Bypass -File scripts/compilar-simples.ps1 exercicio-1/simples/03_video_dois_ramos.c
 */
#include <gst/gst.h>

/*
 * Chamado pelo uridecodebin (em uma thread dele) cada vez que um novo pad aparece.
 * O arquivo pode ter audio, video e legenda: so ligamos o primeiro pad de VIDEO.
 * "dados" e o ultimo argumento de g_signal_connect: aqui, o queue de entrada.
 */
static void ao_criar_pad(GstElement *decodificador, GstPad *novo_pad, gpointer dados)
{
    GstElement *entrada = (GstElement *)dados;
    GstPad *destino = gst_element_get_static_pad(entrada, "sink");
    (void)decodificador; /* nao usado; evita aviso do compilador */

    /* Se ja ligamos um video antes, ignorar os outros pads. */
    if (gst_pad_is_linked(destino))
    {
        gst_object_unref(destino);
        return;
    }

    /* Descobrir o TIPO do pad pelas caps: "video/x-raw" ou "audio/x-raw"... */
    GstCaps *caps = gst_pad_get_current_caps(novo_pad);
    if (!caps)
        caps = gst_pad_query_caps(novo_pad, NULL);
    if (gst_caps_is_empty(caps))
    {
        gst_caps_unref(caps);
        gst_object_unref(destino);
        return;
    }
    const gchar *tipo = gst_structure_get_name(gst_caps_get_structure(caps, 0));
    g_print("Novo pad: %s\n", tipo);

    if (g_str_has_prefix(tipo, "video/x-raw"))
    {
        if (gst_pad_link(novo_pad, destino) != GST_PAD_LINK_OK)
            g_printerr("Falha ao ligar o pad de video.\n");
        else
            g_print("Video ligado ao processamento.\n");
    }
    /* Pads de audio ficam sem ligacao: o audio e descartado. */

    gst_caps_unref(caps);
    gst_object_unref(destino);
}

int main(int argc, char *argv[])
{
    gst_init(&argc, &argv);

    if (argc < 2)
    {
        g_printerr("Uso: %s CAMINHO_DO_VIDEO\n", argv[0]);
        return 1;
    }

    /* uridecodebin quer uma URI (file:///C:/...), nao um caminho.
     * gst_filename_to_uri converte e trata espacos (no Windows, evite acentos no caminho). */
    GError *erro = NULL;
    gchar *uri = gst_filename_to_uri(argv[1], &erro);
    if (!uri)
    {
        g_printerr("Caminho invalido: %s\n", erro ? erro->message : "?");
        g_clear_error(&erro);
        return 1;
    }

    /* Texto da pipeline. Repare:
     *  - "uridecodebin name=leitor" fica SOZINHO (sem "!"): sera ligado no pad-added.
     *  - "tee name=divisor" e depois "divisor. ! ..." abre cada ramo (o ponto
     *    depois do nome significa "um pad desse elemento").
     *  - pixel-aspect-ratio=1/1 evita que o videoscale estique de forma estranha. */
    const gchar *descricao =
        "uridecodebin name=leitor "
        "queue name=entrada ! videoconvert ! tee name=divisor "
        "divisor. ! queue ! videoconvert ! autovideosink "
        "divisor. ! queue ! videoscale ! videorate ! videoconvert "
        "! video/x-raw,format=GRAY8,width=320,height=180,framerate=10/1,pixel-aspect-ratio=1/1 "
        "! videoconvert ! autovideosink";

    GstElement *pipeline = gst_parse_launch(descricao, &erro);
    if (erro)
    {
        g_printerr("Erro ao montar: %s\n", erro->message);
        g_clear_error(&erro);
        g_free(uri);
        if (pipeline)
            gst_object_unref(pipeline);
        return 1;
    }

    /* Pegar elementos pelo nome para configurar. gst_bin_get_by_name devolve
     * uma referencia NOVA: precisa de gst_object_unref quando acabar de usar. */
    GstElement *leitor = gst_bin_get_by_name(GST_BIN(pipeline), "leitor");
    GstElement *entrada = gst_bin_get_by_name(GST_BIN(pipeline), "entrada");

    g_object_set(leitor, "uri", uri, NULL);
    /* G_CALLBACK converte o ponteiro de funcao; "entrada" vira o "dados" do callback.
     * A pipeline mantem "entrada" viva, entao podemos soltar nossa referencia. */
    g_signal_connect(leitor, "pad-added", G_CALLBACK(ao_criar_pad), entrada);

    g_free(uri);
    gst_object_unref(leitor);
    gst_object_unref(entrada);

    if (gst_element_set_state(pipeline, GST_STATE_PLAYING) == GST_STATE_CHANGE_FAILURE)
    {
        g_printerr("Falha ao iniciar.\n");
        gst_object_unref(pipeline);
        return 1;
    }
    g_print("Duas janelas: original e processada. Aguarde o fim do video.\n");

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
            g_print("EOS: video terminou.\n");
        gst_message_unref(msg);
    }

    gst_element_set_state(pipeline, GST_STATE_NULL);
    gst_object_unref(bus);
    gst_object_unref(pipeline);
    return 0;
}
