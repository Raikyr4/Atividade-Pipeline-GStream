/* Exercicio 5 - construcao e controle das pipelines (ver pipeline.h). */
#include "pipeline.h"

#include <string.h>

#define CAPS_MPEGTS "video/mpegts,systemstream=(boolean)true,packetsize=(int)188"
#define BUFFER_SOCKET_RECEPTOR (2 * 1024 * 1024)

GQuark erro_pipeline_quark(void)
{
    return g_quark_from_static_string("exercicio5-pipeline");
}

void config_transmissor_padrao(ConfigTransmissor *cfg)
{
    memset(cfg, 0, sizeof *cfg);
    g_strlcpy(cfg->host, "127.0.0.1", sizeof cfg->host);
    cfg->porta = PORTA_PADRAO;
    g_strlcpy(cfg->padrao, "ball", sizeof cfg->padrao);
    cfg->largura = 640;
    cfg->altura = 360;
    cfg->fps = 25;
    cfg->bitrate_kbps = 500;
    g_strlcpy(cfg->preset, "ultrafast", sizeof cfg->preset);
    cfg->key_int_max = TRUE;
    cfg->zerolatency = TRUE;
    cfg->config_interval = TRUE;
    cfg->alinhamento = TRUE;
    cfg->sem_sync = TRUE;
}

void config_receptor_padrao(ConfigReceptor *cfg)
{
    cfg->porta = PORTA_PADRAO;
    cfg->timeout_s = TIMEOUT_UDP_PADRAO_S;
    cfg->latencia_ms = LATENCIA_TSDEMUX_PADRAO_MS;
}

static gboolean validar_porta(gint porta, GError **erro)
{
    if (porta < 1 || porta > 65535)
    {
        g_set_error(erro, ERRO_PIPELINE, 1, "Porta UDP invalida: %d (use 1 a 65535).", porta);
        return FALSE;
    }
    return TRUE;
}

gboolean validar_config_transmissor(const ConfigTransmissor *cfg, GError **erro)
{
    if (cfg->host[0] == '\0')
    {
        g_set_error(erro, ERRO_PIPELINE, 1, "Informe o IP de destino.");
        return FALSE;
    }
    /* Aceita IPv4 ou IPv6 literais; nomes de maquina ficam de fora para evitar DNS bloqueante. */
    if (!g_hostname_is_ip_address(cfg->host))
    {
        g_set_error(erro, ERRO_PIPELINE, 1, "IP de destino invalido: \"%s\" (exemplo: 192.168.0.10).",
                    cfg->host);
        return FALSE;
    }
    if (!validar_porta(cfg->porta, erro))
        return FALSE;
    if (cfg->largura < 16 || cfg->altura < 16 || cfg->largura > 3840 || cfg->altura > 2160 ||
        cfg->largura % 2 != 0 || cfg->altura % 2 != 0)
    {
        g_set_error(erro, ERRO_PIPELINE, 1, "Resolucao invalida: %dx%d (valores pares ate 3840x2160).",
                    cfg->largura, cfg->altura);
        return FALSE;
    }
    if (cfg->fps < 1 || cfg->fps > 120)
    {
        g_set_error(erro, ERRO_PIPELINE, 1, "Taxa de quadros invalida: %d (1 a 120).", cfg->fps);
        return FALSE;
    }
    if (cfg->bitrate_kbps < 50 || cfg->bitrate_kbps > 50000)
    {
        g_set_error(erro, ERRO_PIPELINE, 1, "Bitrate invalido: %d kbps (50 a 50000).", cfg->bitrate_kbps);
        return FALSE;
    }
    if (cfg->preset[0] == '\0' || cfg->padrao[0] == '\0')
    {
        g_set_error(erro, ERRO_PIPELINE, 1, "Selecione o padrao de video e o speed-preset.");
        return FALSE;
    }
    return TRUE;
}

gboolean validar_config_receptor(const ConfigReceptor *cfg, GError **erro)
{
    if (cfg->latencia_ms < 0 || cfg->latencia_ms > 5000)
    {
        g_set_error(erro, ERRO_PIPELINE, 1, "Latencia do tsdemux invalida: %d ms (0 a 5000).", cfg->latencia_ms);
        return FALSE;
    }
    return validar_porta(cfg->porta, erro);
}

/* Cria o elemento e ja o coloca no bin: em caso de falha basta liberar a pipeline. */
static GstElement *adicionar(GstElement *pipeline, const gchar *fabrica, const gchar *nome, GError **erro)
{
    GstElement *elemento = gst_element_factory_make(fabrica, nome);
    if (!elemento)
    {
        g_set_error(erro, ERRO_PIPELINE, 2,
                    "Elemento \"%s\" indisponivel. Verifique a instalacao dos plugins do GStreamer.", fabrica);
        return NULL;
    }
    gst_bin_add(GST_BIN(pipeline), elemento);
    return elemento;
}

static gboolean definir_enum(GstElement *elemento, const gchar *propriedade, const gchar *valor, GError **erro)
{
    /* Enums e flags aceitam o apelido em texto (ex.: speed-preset=ultrafast). */
    GParamSpec *spec = g_object_class_find_property(G_OBJECT_GET_CLASS(elemento), propriedade);
    if (!spec)
    {
        g_set_error(erro, ERRO_PIPELINE, 2, "%s nao tem a propriedade %s.", GST_ELEMENT_NAME(elemento),
                    propriedade);
        return FALSE;
    }
    GValue v = G_VALUE_INIT;
    g_value_init(&v, spec->value_type);
    gboolean ok = gst_value_deserialize(&v, valor);
    if (ok)
        g_object_set_property(G_OBJECT(elemento), propriedade, &v);
    else
        g_set_error(erro, ERRO_PIPELINE, 2, "Valor \"%s\" invalido para %s.", valor, propriedade);
    g_value_unset(&v);
    return ok;
}

GstElement *criar_pipeline_transmissor(const ConfigTransmissor *cfg, GError **erro)
{
    if (!validar_config_transmissor(cfg, erro))
        return NULL;

    GstElement *pipeline = gst_pipeline_new("transmissor");
    GstElement *fonte = adicionar(pipeline, "videotestsrc", "fonte", erro);
    GstElement *filtro = fonte ? adicionar(pipeline, "capsfilter", "formato", erro) : NULL;
    GstElement *conversor = filtro ? adicionar(pipeline, "videoconvert", "conversor", erro) : NULL;
    GstElement *codificador = conversor ? adicionar(pipeline, "x264enc", "codificador", erro) : NULL;
    GstElement *parser = codificador ? adicionar(pipeline, "h264parse", "parser", erro) : NULL;
    GstElement *mux = parser ? adicionar(pipeline, "mpegtsmux", "mux", erro) : NULL;
    GstElement *saida = mux ? adicionar(pipeline, "udpsink", NOME_SAIDA_UDP, erro) : NULL;
    if (!saida)
        goto falha;

    g_object_set(fonte, "is-live", TRUE, NULL);
    if (!definir_enum(fonte, "pattern", cfg->padrao, erro))
        goto falha;

    GstCaps *caps = gst_caps_new_simple("video/x-raw", "width", G_TYPE_INT, cfg->largura, "height", G_TYPE_INT,
                                        cfg->altura, "framerate", GST_TYPE_FRACTION, cfg->fps, 1, NULL);
    g_object_set(filtro, "caps", caps, NULL);
    gst_caps_unref(caps);

    g_object_set(codificador, "bitrate", (guint)cfg->bitrate_kbps, NULL);
    if (!definir_enum(codificador, "speed-preset", cfg->preset, erro))
        goto falha;
    if (cfg->zerolatency && !definir_enum(codificador, "tune", "zerolatency", erro))
        goto falha;
    if (cfg->key_int_max)
        g_object_set(codificador, "key-int-max", (guint)cfg->fps, NULL);

    if (cfg->config_interval)
        g_object_set(parser, "config-interval", -1, NULL);
    if (cfg->alinhamento)
        g_object_set(mux, "alignment", 7, NULL);

    g_object_set(saida, "host", cfg->host, "port", cfg->porta, NULL);
    if (cfg->sem_sync)
        g_object_set(saida, "sync", FALSE, NULL);

    if (!gst_element_link_many(fonte, filtro, conversor, codificador, parser, mux, saida, NULL))
    {
        g_set_error(erro, ERRO_PIPELINE, 3, "Nao foi possivel ligar os elementos do transmissor.");
        goto falha;
    }
    return pipeline;

falha:
    gst_object_unref(pipeline);
    return NULL;
}

/* tsdemux so cria o pad de video depois de ler as tabelas PAT/PMT do fluxo. */
static void ao_criar_pad_demux(GstElement *demux, GstPad *pad, gpointer dados)
{
    GstElement *fila = GST_ELEMENT(dados);
    GstPad *destino = gst_element_get_static_pad(fila, "sink");
    GstCaps *caps = gst_pad_get_current_caps(pad);
    if (!caps)
        caps = gst_pad_query_caps(pad, NULL);
    if (gst_caps_is_empty(caps))
    {
        gst_caps_unref(caps);
        gst_object_unref(destino);
        return;
    }
    const gchar *tipo = gst_structure_get_name(gst_caps_get_structure(caps, 0));

    if (g_str_has_prefix(tipo, "video/x-h264") && !gst_pad_is_linked(destino))
    {
        GstPadLinkReturn r = gst_pad_link(pad, destino);
        if (r != GST_PAD_LINK_OK)
            GST_ELEMENT_ERROR(demux, CORE, NEGOTIATION, ("Falha ao ligar o video do tsdemux."),
                              ("gst_pad_link retornou %d", r));
    }
    else if (!g_str_has_prefix(tipo, "video/x-h264"))
        g_print("[receptor] Fluxo ignorado (nao e H.264): %s\n", tipo);

    gst_caps_unref(caps);
    gst_object_unref(destino);
}

GstElement *criar_pipeline_receptor(const ConfigReceptor *cfg, GstElement *sink_video, GError **erro)
{
    if (sink_video)
        gst_object_ref_sink(sink_video); /* garante que e liberado em qualquer saida */

    if (!validar_config_receptor(cfg, erro))
    {
        if (sink_video)
            gst_object_unref(sink_video);
        return NULL;
    }

    GstElement *pipeline = gst_pipeline_new("receptor");
    GstElement *entrada = adicionar(pipeline, "udpsrc", NOME_ENTRADA_UDP, erro);
    GstElement *demux = entrada ? adicionar(pipeline, "tsdemux", "demux", erro) : NULL;
    GstElement *fila = demux ? adicionar(pipeline, "queue", "fila", erro) : NULL;
    GstElement *parser = fila ? adicionar(pipeline, "h264parse", "parser", erro) : NULL;
    GstElement *decodificador = parser ? adicionar(pipeline, "avdec_h264", "decodificador", erro) : NULL;
    GstElement *conversor = decodificador ? adicionar(pipeline, "videoconvert", "conversor", erro) : NULL;
    GstElement *medidor = conversor ? adicionar(pipeline, "fpsdisplaysink", NOME_MEDIDOR_FPS, erro) : NULL;
    if (!medidor)
        goto falha;

    /* O UDP nao descreve o conteudo: o receptor declara que recebe MPEG-TS. */
    GstCaps *caps = gst_caps_from_string(CAPS_MPEGTS);
    g_object_set(entrada, "port", cfg->porta, "caps", caps, "timeout", (guint64)cfg->timeout_s * GST_SECOND,
                 "buffer-size", BUFFER_SOCKET_RECEPTOR, NULL);
    gst_caps_unref(caps);
    g_object_set(demux, "latency", cfg->latencia_ms, NULL);

    /* fpsdisplaysink envolve o sink real e conta quadros renderizados/descartados. */
    g_object_set(medidor, "text-overlay", FALSE, "signal-fps-measurements", FALSE, NULL);
    if (sink_video)
        g_object_set(medidor, "video-sink", sink_video, NULL);

    if (!gst_element_link(entrada, demux) ||
        !gst_element_link_many(fila, parser, decodificador, conversor, medidor, NULL))
    {
        g_set_error(erro, ERRO_PIPELINE, 3, "Nao foi possivel ligar os elementos do receptor.");
        goto falha;
    }
    g_signal_connect(demux, "pad-added", G_CALLBACK(ao_criar_pad_demux), fila);

    if (sink_video)
        gst_object_unref(sink_video);
    return pipeline;

falha:
    if (sink_video)
        gst_object_unref(sink_video);
    gst_object_unref(pipeline);
    return NULL;
}

gchar *descrever_transmissor(const ConfigTransmissor *cfg)
{
    GString *texto = g_string_new(NULL);
    g_string_append_printf(texto,
                           "videotestsrc is-live=true pattern=%s ! video/x-raw,width=%d,height=%d,framerate=%d/1 "
                           "! videoconvert ! x264enc bitrate=%d speed-preset=%s",
                           cfg->padrao, cfg->largura, cfg->altura, cfg->fps, cfg->bitrate_kbps, cfg->preset);
    if (cfg->zerolatency)
        g_string_append(texto, " tune=zerolatency");
    if (cfg->key_int_max)
        g_string_append_printf(texto, " key-int-max=%d", cfg->fps);
    g_string_append(texto, " ! h264parse");
    if (cfg->config_interval)
        g_string_append(texto, " config-interval=-1");
    g_string_append(texto, " ! mpegtsmux");
    if (cfg->alinhamento)
        g_string_append(texto, " alignment=7");
    g_string_append_printf(texto, " ! udpsink host=%s port=%d", cfg->host, cfg->porta);
    if (cfg->sem_sync)
        g_string_append(texto, " sync=false");
    return g_string_free(texto, FALSE);
}

gchar *descrever_receptor(const ConfigReceptor *cfg)
{
    return g_strdup_printf("udpsrc port=%d timeout=%" G_GUINT64_FORMAT " caps=\"%s\" ! tsdemux latency=%d ! queue "
                           "! h264parse ! avdec_h264 ! videoconvert ! fpsdisplaysink",
                           cfg->porta, (guint64)cfg->timeout_s * GST_SECOND, CAPS_MPEGTS, cfg->latencia_ms);
}

gboolean iniciar_pipeline(GstElement *pipeline, GError **erro)
{
    GstStateChangeReturn r = gst_element_set_state(pipeline, GST_STATE_PLAYING);
    if (r == GST_STATE_CHANGE_FAILURE)
    {
        g_set_error(erro, ERRO_PIPELINE, 4,
                    "A pipeline recusou o estado PLAYING (porta em uso, dispositivo de video indisponivel?).");
        gst_element_set_state(pipeline, GST_STATE_NULL);
        return FALSE;
    }
    /* ASYNC e NO_PREROLL sao normais: o resultado real chega pelo GstBus. */
    return TRUE;
}

void encerrar_pipeline(GstElement **pipeline)
{
    if (!pipeline || !*pipeline)
        return;
    gst_element_set_state(*pipeline, GST_STATE_NULL);
    gst_object_unref(*pipeline);
    *pipeline = NULL;
}

guint64 ler_contador(GstElement *pipeline, const gchar *elemento, const gchar *propriedade)
{
    if (!pipeline)
        return 0;
    GstElement *alvo = gst_bin_get_by_name(GST_BIN(pipeline), elemento);
    if (!alvo)
        return 0;
    guint64 valor = 0;
    GParamSpec *spec = g_object_class_find_property(G_OBJECT_GET_CLASS(alvo), propriedade);
    if (spec && spec->value_type == G_TYPE_UINT64)
        g_object_get(alvo, propriedade, &valor, NULL);
    else if (spec && spec->value_type == G_TYPE_UINT)
    {
        guint v = 0;
        g_object_get(alvo, propriedade, &v, NULL);
        valor = v;
    }
    gst_object_unref(alvo);
    return valor;
}
