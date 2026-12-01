/*
 * 02_converter_mov_texto.c - versao curta do exercicio 2 com gst_parse_launch.
 *
 * Le um video existente (com audio), reencoda o video em H.264, converte o
 * audio para PCM e grava tudo num arquivo MOV.
 *
 *              +-> videoconvert -> I420 -> x264enc -> h264parse -> queue -+
 *   filesrc -> decodebin                                                  +-> qtmux -> filesink (.mov)
 *              +-> audioconvert -> audioresample -> PCM caps -> queue ----+
 *
 * Por que funciona sem pad-added aqui? O gst_parse_launch faz a ligacao
 * "atrasada" sozinho: quando o decodebin cria um pad, ele tenta ligar ao
 * elemento seguinte compativel (videoconvert so aceita video, audioconvert so audio).
 * No 03_converter_mov_manual.c a mesma coisa e feita na mao.
 *
 * Configuracoes PCM (escolha com o 3o argumento):
 *   A: S16LE, 44100 Hz, 2 canais -> 1411,2 kbit/s (qualidade de CD)
 *   B: S16LE,  8000 Hz, 1 canal  ->  128   kbit/s (faixa de voz, mono)
 *
 * Uso: ./build/02_converter_mov_texto ENTRADA SAIDA.mov [A|B]
 *   ex: ./build/02_converter_mov_texto ../../exercicio-1/midia/exemplo.webm saida_A.mov A
 *
 * Compilar:
 *   Linux:   mkdir -p build && gcc 02_converter_mov_texto.c -o build/02_converter_mov_texto $(pkg-config --cflags --libs gstreamer-1.0)
 *   Windows: powershell -ExecutionPolicy Bypass -File scripts/compilar-simples.ps1 exercicio-2/simples/02_converter_mov_texto.c
 */
#include <gst/gst.h>
#include <string.h>

int main(int argc, char *argv[])
{
    gst_init(&argc, &argv);

    if (argc < 3)
    {
        g_printerr("Uso: %s ENTRADA SAIDA.mov [A|B]\n", argv[0]);
        return 1;
    }

    /* Caps do audio conforme a configuracao. audioconvert ajusta formato e
     * canais; audioresample ajusta a taxa. O capsfilter exige o resultado. */
    const gchar *caps_pcm = "audio/x-raw,format=S16LE,rate=44100,channels=2";
    if (argc > 3 && (strcmp(argv[3], "B") == 0 || strcmp(argv[3], "b") == 0))
        caps_pcm = "audio/x-raw,format=S16LE,rate=8000,channels=1";

    /* Elementos com "name=" para achar depois. "mux." (com ponto) = um pad do qtmux.
     * O qtmux tem pads de REQUEST (video_%u, audio_%u): cada "! mux." pede um novo.
     * x264enc tune=zerolatency: sem atraso de lookahead (bom para tempo real).
     * h264parse: organiza o fluxo H.264 para o muxer.
     * queue em cada ramo: cada ramo ganha sua propria thread.
     * CUIDADO: depois de "dec." o primeiro elemento PRECISA ser videoconvert /
     * audioconvert. Um queue ali aceitaria qualquer coisa e o video poderia
     * cair no ramo de audio. */
    gchar *descricao = g_strdup_printf(
        "filesrc name=entrada ! decodebin name=dec "
        "qtmux name=mux ! filesink name=saida "
        "dec. ! videoconvert ! video/x-raw,format=I420 ! x264enc tune=zerolatency ! h264parse ! queue ! mux. "
        "dec. ! audioconvert ! audioresample ! %s ! queue ! mux.",
        caps_pcm);

    GError *erro = NULL;
    GstElement *pipeline = gst_parse_launch(descricao, &erro);
    g_free(descricao);
    if (erro)
    {
        g_printerr("Erro ao montar: %s\n", erro->message);
        g_clear_error(&erro);
        if (pipeline)
            gst_object_unref(pipeline);
        return 1;
    }

    /* Caminhos por propriedade: aceitam espacos sem quebrar a sintaxe. */
    GstElement *entrada = gst_bin_get_by_name(GST_BIN(pipeline), "entrada");
    GstElement *saida = gst_bin_get_by_name(GST_BIN(pipeline), "saida");
    g_object_set(entrada, "location", argv[1], NULL);
    g_object_set(saida, "location", argv[2], NULL);
    gst_object_unref(entrada);
    gst_object_unref(saida);

    g_print("Convertendo %s -> %s (PCM %s)\n", argv[1], argv[2], caps_pcm);
    gst_element_set_state(pipeline, GST_STATE_PLAYING);

    /* Esperar o EOS e essencial: o qtmux so escreve o indice (moov) no fim.
     * Se o programa for morto antes, o .mov fica corrompido.
     * Se o arquivo NAO tiver audio, o ramo de audio nunca recebe dados nem EOS
     * e o qtmux espera para sempre. Use um video com audio. */
    GstBus *bus = gst_element_get_bus(pipeline);
    GstMessage *msg = gst_bus_timed_pop_filtered(
        bus, GST_CLOCK_TIME_NONE, (GstMessageType)(GST_MESSAGE_ERROR | GST_MESSAGE_EOS));
    int resultado = 0;
    if (msg)
    {
        if (GST_MESSAGE_TYPE(msg) == GST_MESSAGE_ERROR)
        {
            GError *falha = NULL;
            gst_message_parse_error(msg, &falha, NULL);
            g_printerr("Erro em %s: %s\n", GST_OBJECT_NAME(msg->src), falha->message);
            g_clear_error(&falha);
            resultado = 1;
        }
        else
            g_print("Concluido.\n");
        gst_message_unref(msg);
    }

    gst_element_set_state(pipeline, GST_STATE_NULL);
    gst_object_unref(bus);
    gst_object_unref(pipeline);
    return resultado;
}
