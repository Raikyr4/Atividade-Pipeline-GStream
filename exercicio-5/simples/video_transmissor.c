/*
 * video_transmissor.c - streaming de VIDEO H.264 em MPEG-TS sobre UDP (sem interface).
 *
 *   videotestsrc is-live -> capsfilter(LxA, fps) -> videoconvert
 *     -> x264enc (bitrate, speed-preset, tune=zerolatency, key-int-max)
 *     -> h264parse config-interval=-1 -> mpegtsmux alignment=7 -> udpsink host port sync=false
 *
 * Os 4 ajustes descobertos na Parte 1 do exercicio 5 (e por que importam):
 *   tune=zerolatency    x264 nao segura quadros para "olhar a frente" (lookahead).
 *                       Sem ele a latencia de codificacao foi de ~2 ms para ~439 ms.
 *   key-int-max=FPS     um quadro-chave (IDR) por segundo. O receptor so consegue
 *                       comecar a decodificar num IDR. Padrao do x264 = 250 quadros
 *                       (10 s a 25 fps): o receptor ficava ~7 s sem imagem.
 *   config-interval=-1  repete SPS/PPS (parametros do H.264) antes de CADA IDR,
 *                       para quem entrar no meio do fluxo.
 *   alignment=7         junta 7 pacotes TS de 188 bytes = 1316 bytes por datagrama
 *                       (cabe na MTU de 1500 bytes da Ethernet).
 *   sync=false          o udpsink envia assim que o buffer chega, sem esperar o relogio.
 *
 * Uso: ./build/video_transmissor IP_DESTINO [PORTA] [LARGURA] [ALTURA] [FPS] [BITRATE_KBPS]
 *   ex: ./build/video_transmissor 127.0.0.1 5000 640 360 25 500
 *   Receber: ./build/video_receptor 5000  ou VLC em udp://@:5000
 *
 * Compilar:
 *   Linux:   mkdir -p build && gcc video_transmissor.c -o build/video_transmissor $(pkg-config --cflags --libs gstreamer-1.0)
 *   Windows: powershell -ExecutionPolicy Bypass -File scripts/compilar-simples.ps1 exercicio-5/simples/video_transmissor.c
 */
#include <gst/gst.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
    gst_init(&argc, &argv);

    if (argc < 2)
    {
        g_printerr("Uso: %s IP_DESTINO [PORTA] [LARGURA] [ALTURA] [FPS] [BITRATE_KBPS]\n", argv[0]);
        return 1;
    }
    const gchar *destino = argv[1];
    int porta = (argc > 2) ? atoi(argv[2]) : 5000;
    int largura = (argc > 3) ? atoi(argv[3]) : 640;
    int altura = (argc > 4) ? atoi(argv[4]) : 360;
    int fps = (argc > 5) ? atoi(argv[5]) : 25;
    int bitrate = (argc > 6) ? atoi(argv[6]) : 500;

    /* Validacao simples. H.264 em 4:2:0 (I420) exige largura e altura PARES. */
    if (!g_hostname_is_ip_address(destino) || porta < 1 || porta > 65535 || largura < 16 || altura < 16 ||
        largura % 2 || altura % 2 || fps < 1 || fps > 120 || bitrate < 50)
    {
        g_printerr("Parametros invalidos (IP, porta 1-65535, resolucao par, fps 1-120, bitrate >= 50).\n");
        return 1;
    }

    gchar *descricao = g_strdup_printf(
        "videotestsrc is-live=true pattern=ball "
        "! video/x-raw,width=%d,height=%d,framerate=%d/1 "
        "! videoconvert "
        "! x264enc bitrate=%d speed-preset=ultrafast tune=zerolatency key-int-max=%d "
        "! h264parse config-interval=-1 "
        "! mpegtsmux alignment=7 "
        "! udpsink host=%s port=%d sync=false",
        largura, altura, fps, bitrate, fps, destino, porta);
    g_print("Pipeline: %s\n", descricao);

    GError *erro = NULL;
    GstElement *pipeline = gst_parse_launch(descricao, &erro);
    g_free(descricao);
    if (erro)
    {
        g_printerr("Erro ao montar (x264 / mpegtsmux instalados?): %s\n", erro->message);
        g_clear_error(&erro);
        if (pipeline)
            gst_object_unref(pipeline);
        return 1;
    }

    if (gst_element_set_state(pipeline, GST_STATE_PLAYING) == GST_STATE_CHANGE_FAILURE)
    {
        g_printerr("Falha ao iniciar.\n");
        gst_object_unref(pipeline);
        return 1;
    }
    g_print("Transmitindo %dx%d @ %d fps, %d kbit/s para %s:%d. Ctrl+C para parar.\n", largura, altura, fps,
            bitrate, destino, porta);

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
