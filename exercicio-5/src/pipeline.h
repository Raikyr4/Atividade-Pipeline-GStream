/* Exercicio 5 - funcoes de construcao e controle das pipelines de video.
 *
 * Modulo compartilhado pelo servidor (transmissor) e pelo cliente (receptor).
 * Nao depende de GTK: as pipelines sao montadas elemento por elemento com
 * gst_element_factory_make() e configuradas com g_object_set(), sem gst-launch.
 *
 * Transporte: H.264 dentro de MPEG-TS sobre UDP (o mesmo formato da Parte 1),
 * compativel com o VLC em udp://@:PORTA.
 */
#ifndef EXERCICIO5_PIPELINE_H
#define EXERCICIO5_PIPELINE_H

#include <gst/gst.h>

G_BEGIN_DECLS

#define PORTA_PADRAO 5000
#define TIMEOUT_UDP_PADRAO_S 3

/* Nomes usados para recuperar elementos com gst_bin_get_by_name(). */
#define NOME_SAIDA_UDP "saida_udp"
#define NOME_ENTRADA_UDP "entrada_udp"
#define NOME_MEDIDOR_FPS "medidor_fps"

#define ERRO_PIPELINE (erro_pipeline_quark())
GQuark erro_pipeline_quark(void);

typedef struct
{
    gchar host[64];
    gint porta;
    gchar padrao[32];  /* pattern do videotestsrc: ball, smpte, snow... */
    gint largura;
    gint altura;
    gint fps;
    gint bitrate_kbps;
    gchar preset[32];  /* speed-preset do x264enc */

    /* Ajustes investigados na Parte 1.3 (todos TRUE = pipeline modificada). */
    gboolean key_int_max;     /* x264enc key-int-max = fps (1 quadro-chave por segundo) */
    gboolean zerolatency;     /* x264enc tune=zerolatency */
    gboolean config_interval; /* h264parse config-interval=-1 (SPS/PPS em todo IDR) */
    gboolean alinhamento;     /* mpegtsmux alignment=7 (7 x 188 = 1316 bytes por datagrama) */
    gboolean sem_sync;        /* udpsink sync=false */
} ConfigTransmissor;

typedef struct
{
    gint porta;
    guint timeout_s;  /* udpsrc avisa (mensagem GstUDPSrcTimeout) apos esse tempo sem pacotes */
    gint latencia_ms; /* tsdemux latency: margem contra jitter. O padrao do GStreamer e 700 ms,
                         que domina o atraso no receptor (Parte 1); aqui o padrao e 200 ms. */
} ConfigReceptor;

#define LATENCIA_TSDEMUX_PADRAO_MS 200

/* Preenche com os valores da pipeline modificada (melhor resultado da Parte 1). */
void config_transmissor_padrao(ConfigTransmissor *cfg);
void config_receptor_padrao(ConfigReceptor *cfg);

gboolean validar_config_transmissor(const ConfigTransmissor *cfg, GError **erro);
gboolean validar_config_receptor(const ConfigReceptor *cfg, GError **erro);

/* Transmissor: videotestsrc ! capsfilter ! videoconvert ! x264enc ! h264parse ! mpegtsmux ! udpsink */
GstElement *criar_pipeline_transmissor(const ConfigTransmissor *cfg, GError **erro);

/* Receptor: udpsrc ! tsdemux ~> queue ! h264parse ! avdec_h264 ! videoconvert ! fpsdisplaysink
 * sink_video: elemento final de video (gtk4paintablesink, gtksink...). NULL usa autovideosink,
 * que abre uma janela separada. A pipeline passa a ser dona do elemento. */
GstElement *criar_pipeline_receptor(const ConfigReceptor *cfg, GstElement *sink_video, GError **erro);

/* Texto equivalente para gst-launch-1.0, apenas para registro e comparacao. */
gchar *descrever_transmissor(const ConfigTransmissor *cfg);
gchar *descrever_receptor(const ConfigReceptor *cfg);

/* PLAYING nao garante que ha video: so indica que a mudanca de estado foi aceita. */
gboolean iniciar_pipeline(GstElement *pipeline, GError **erro);

/* Leva a pipeline a NULL, libera a referencia e zera o ponteiro. Aceita NULL. */
void encerrar_pipeline(GstElement **pipeline);

/* Le uma propriedade guint64/guint de um elemento nomeado da pipeline (0 se nao existir). */
guint64 ler_contador(GstElement *pipeline, const gchar *elemento, const gchar *propriedade);

G_END_DECLS

#endif
