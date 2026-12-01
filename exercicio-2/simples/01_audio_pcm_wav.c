/*
 * 01_audio_pcm_wav.c - AMOSTRAGEM e PCM na pratica.
 *
 * Gera um tom senoidal e grava em WAV (PCM sem compressao) com a taxa de
 * amostragem, os bits por amostra e o numero de canais que voce escolher.
 *
 *   audiotestsrc -> audioconvert -> capsfilter(audio/x-raw, formato, rate, channels) -> wavenc -> filesink
 *
 * Teoria aplicada:
 *   taxa de bits PCM = taxa_amostragem * bits_por_amostra * canais
 *     ex.: 44100 * 16 * 2 = 1.411.200 bit/s (qualidade de CD)
 *          8000  *  8 * 1 =    64.000 bit/s (telefonia, G.711)
 *   Nyquist: a frequencia do som precisa ser MENOR que taxa/2.
 *     Teste: frequencia 5000 Hz com taxa 8000 -> acima de 4000 Hz -> aliasing
 *     (o tom gravado soa como 3000 Hz = 8000 - 5000).
 *   Quantizacao: cada bit a mais da cerca de 6 dB de faixa dinamica
 *     (8 bits ~ 48 dB, 16 bits ~ 96 dB).
 *
 * Uso: ./build/01_audio_pcm_wav saida.wav [taxa_Hz] [bits 8|16|24|32] [canais 1|2] [freq_Hz] [segundos]
 *   ex: ./build/01_audio_pcm_wav cd.wav 44100 16 2 440 3
 *       ./build/01_audio_pcm_wav tel.wav 8000 8 1 440 3
 *       ./build/01_audio_pcm_wav alias.wav 8000 16 1 5000 3
 *
 * Compilar:
 *   Linux:   mkdir -p build && gcc 01_audio_pcm_wav.c -o build/01_audio_pcm_wav $(pkg-config --cflags --libs gstreamer-1.0)
 *   Windows: powershell -ExecutionPolicy Bypass -File scripts/compilar-simples.ps1 exercicio-2/simples/01_audio_pcm_wav.c
 */
#include <gst/gst.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
    gst_init(&argc, &argv);

    if (argc < 2)
    {
        g_printerr("Uso: %s saida.wav [taxa] [bits] [canais] [freq] [segundos]\n", argv[0]);
        return 1;
    }
    const gchar *saida = argv[1];
    int taxa = (argc > 2) ? atoi(argv[2]) : 44100;
    int bits = (argc > 3) ? atoi(argv[3]) : 16;
    int canais = (argc > 4) ? atoi(argv[4]) : 2;
    int freq = (argc > 5) ? atoi(argv[5]) : 440; /* inteiro: evita virgula decimal pela localidade */
    int segundos = (argc > 6) ? atoi(argv[6]) : 3;

    /* Formato de amostra conforme os bits. O wavenc aceita estes formatos PCM:
     *   U8    = 8 bits sem sinal (padrao do WAV para 8 bits)
     *   S16LE = 16 bits com sinal, little-endian (o mais comum)
     *   S24LE / S32LE = 24 / 32 bits */
    const gchar *formato = NULL;
    if (bits == 8)
        formato = "U8";
    else if (bits == 16)
        formato = "S16LE";
    else if (bits == 24)
        formato = "S24LE";
    else if (bits == 32)
        formato = "S32LE";

    if (!formato || taxa < 1000 || taxa > 192000 || canais < 1 || canais > 2 || segundos < 1 || freq < 1)
    {
        g_printerr("Valores invalidos. Bits: 8, 16, 24 ou 32. Canais: 1 ou 2.\n");
        return 1;
    }

    /* Quantos buffers gerar: o audiotestsrc manda 1024 amostras por buffer
     * (propriedade samplesperbuffer). total de amostras = taxa * segundos. */
    int amostras_por_buffer = 1024;
    int buffers = (taxa * segundos + amostras_por_buffer - 1) / amostras_por_buffer;

    /* O audiotestsrc gera na taxa e nos canais pedidos pelas caps (a amostragem
     * acontece ali, entao o aliasing tambem). Ele so gera S16/S32/F32/F64:
     * o audioconvert converte para U8 ou S24 quando preciso (quantizacao). */
    gchar *descricao = g_strdup_printf(
        "audiotestsrc wave=sine freq=%d num-buffers=%d samplesperbuffer=%d "
        "! audioconvert "
        "! audio/x-raw,format=%s,rate=%d,channels=%d "
        "! wavenc ! filesink name=arquivo",
        freq, buffers, amostras_por_buffer, formato, taxa, canais);

    GError *erro = NULL;
    GstElement *pipeline = gst_parse_launch(descricao, &erro);
    g_free(descricao);
    if (erro)
    {
        g_printerr("Erro: %s\n", erro->message);
        g_clear_error(&erro);
        if (pipeline)
            gst_object_unref(pipeline);
        return 1;
    }

    /* O caminho do arquivo vai por propriedade (e nao dentro do texto) para
     * aceitar espacos no nome sem quebrar a sintaxe da pipeline. */
    GstElement *arquivo = gst_bin_get_by_name(GST_BIN(pipeline), "arquivo");
    g_object_set(arquivo, "location", saida, NULL);
    gst_object_unref(arquivo);

    long taxa_bits = (long)taxa * bits * canais;
    g_print("PCM %s, %d Hz, %d bits, %d canal(is), tom de %d Hz por %d s\n",
            formato, taxa, bits, canais, freq, segundos);
    g_print("Taxa de bits = %d x %d x %d = %ld bit/s (%.1f kbit/s)\n",
            taxa, bits, canais, taxa_bits, taxa_bits / 1000.0);
    g_print("Tamanho esperado ~ %ld bytes + 44 de cabecalho WAV\n", taxa_bits / 8 * segundos);
    if (freq * 2 >= taxa)
        g_print("AVISO: %d Hz >= Nyquist (%d Hz): vai ocorrer ALIASING.\n", freq, taxa / 2);

    gst_element_set_state(pipeline, GST_STATE_PLAYING);

    /* O arquivo so fica correto depois do EOS: e nele que o wavenc
     * reescreve o cabecalho com o tamanho final dos dados. */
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
            g_print("Gravado: %s\n", saida);
        gst_message_unref(msg);
    }

    gst_element_set_state(pipeline, GST_STATE_NULL);
    gst_object_unref(bus);
    gst_object_unref(pipeline);
    return resultado;
}
