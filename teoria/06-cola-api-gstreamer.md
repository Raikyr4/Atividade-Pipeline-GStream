# 6. Cola da API do GStreamer para a prova prática

Trechos prontos para copiar e adaptar. Todos aparecem nos códigos de `exercicio-*/simples/`.

## 6.1 Compilar

```bash
# Linux
gcc programa.c -o programa $(pkg-config --cflags --libs gstreamer-1.0)
gcc gui.c -o gui $(pkg-config --cflags --libs gtk+-3.0 gstreamer-1.0)
```

```powershell
# Windows (da raiz do repositório)
powershell -ExecutionPolicy Bypass -File scripts/compilar-simples.ps1 caminho/programa.c
```

```text
#include <gst/gst.h>      sempre
#include <gtk/gtk.h>      interface
#include <stdlib.h>       atoi
#include <string.h>       strcmp
```

## 6.2 Esqueleto mínimo

```c
int main(int argc, char *argv[])
{
    gst_init(&argc, &argv);

    GError *erro = NULL;
    GstElement *pipeline = gst_parse_launch("videotestsrc ! videoconvert ! autovideosink", &erro);
    if (erro) {
        g_printerr("Erro: %s\n", erro->message);
        g_clear_error(&erro);
        if (pipeline) gst_object_unref(pipeline);
        return 1;
    }

    gst_element_set_state(pipeline, GST_STATE_PLAYING);

    GstBus *bus = gst_element_get_bus(pipeline);
    GstMessage *msg = gst_bus_timed_pop_filtered(bus, GST_CLOCK_TIME_NONE,
                          (GstMessageType)(GST_MESSAGE_ERROR | GST_MESSAGE_EOS));
    if (msg) {
        if (GST_MESSAGE_TYPE(msg) == GST_MESSAGE_ERROR) {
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
```

## 6.3 Texto da pipeline com valores variáveis

```c
gchar *texto = g_strdup_printf("videotestsrc ! video/x-raw,width=%d,height=%d ! videoconvert ! autovideosink",
                               largura, altura);
GstElement *pipeline = gst_parse_launch(texto, &erro);
g_free(texto);
```

Strings vindas do usuário (IP): validar antes com `g_hostname_is_ip_address(ip)`. Caminhos de arquivo: passar por propriedade (`location`), não no texto.

## 6.4 Pegar elemento pelo nome e mudar propriedades

```c
/* no texto: "udpsink name=rede" */
GstElement *rede = gst_bin_get_by_name(GST_BIN(pipeline), "rede");
g_object_set(rede, "host", "192.168.0.20", "port", 5004, NULL);   /* lista termina em NULL */
gst_object_unref(rede);                                           /* get_by_name dá referência nova */
```

Tipos (confira com `gst-inspect-1.0 elemento`):

| Propriedade | Tipo | Como passar |
|---|---|---|
| `udpsink port`, `udpsrc port` | gint | `5004` |
| `udpsink host`, `filesrc location` | string | `"127.0.0.1"` |
| `rtpjitterbuffer latency` | guint (ms) | `(guint)200` |
| `udpsrc timeout` | guint64 (ns) | `(guint64)(3 * GST_SECOND)` |
| `rtppcmupay max-ptime` | gint64 (ns) | `(gint64)(20 * GST_MSECOND)` |
| `x264enc bitrate` | guint (kbit/s) | `(guint)500` |
| `x264enc key-int-max` | guint | `(guint)25` |
| `videotestsrc is-live`, `do-lost` | gboolean | `TRUE` |
| `videotestsrc pattern`, `x264enc speed-preset` | enum | `gst_util_set_object_arg(G_OBJECT(e), "pattern", "ball")` |
| `x264enc tune` | flags | `gst_util_set_object_arg(G_OBJECT(e), "tune", "zerolatency")` |
| `capsfilter caps` | GstCaps* | ver 6.5 |

Ler: `g_object_get(e, "bytes-served", &valor64, NULL);`

## 6.5 Caps

```c
GstCaps *caps = gst_caps_from_string("audio/x-raw,format=S16LE,rate=8000,channels=1");
/* ou */
GstCaps *caps = gst_caps_new_simple("video/x-raw",
                    "width", G_TYPE_INT, 640, "height", G_TYPE_INT, 360,
                    "framerate", GST_TYPE_FRACTION, 25, 1, NULL);
g_object_set(filtro, "caps", caps, NULL);
gst_caps_unref(caps);
```

## 6.6 Montar elemento por elemento

```c
GstElement *pipeline = gst_pipeline_new("p");
GstElement *fonte = gst_element_factory_make("audiotestsrc", "fonte");
GstElement *conv  = gst_element_factory_make("audioconvert", NULL);
GstElement *saida = gst_element_factory_make("autoaudiosink", NULL);
if (!pipeline || !fonte || !conv || !saida) { g_printerr("plugin ausente\n"); return 1; }

gst_bin_add_many(GST_BIN(pipeline), fonte, conv, saida, NULL);
if (!gst_element_link_many(fonte, conv, saida, NULL)) { g_printerr("falha ao ligar\n"); }
```

## 6.7 Pad dinâmico (decodebin, uridecodebin, tsdemux)

```c
static void ao_criar_pad(GstElement *el, GstPad *pad, gpointer dados)
{
    GstElement *proximo = (GstElement *)dados;
    GstPad *destino = gst_element_get_static_pad(proximo, "sink");
    GstCaps *caps = gst_pad_get_current_caps(pad);
    if (!caps) caps = gst_pad_query_caps(pad, NULL);
    (void)el;

    if (!gst_caps_is_empty(caps) && !gst_pad_is_linked(destino)) {
        const gchar *tipo = gst_structure_get_name(gst_caps_get_structure(caps, 0));
        if (g_str_has_prefix(tipo, "video/x-raw"))        /* ou "audio/x-raw", "video/x-h264" */
            gst_pad_link(pad, destino);
    }
    gst_caps_unref(caps);
    gst_object_unref(destino);
}

/* no main: */
g_signal_connect(decodificador, "pad-added", G_CALLBACK(ao_criar_pad), proximo);
```

## 6.8 Pad request (tee, muxer)

```c
GstPad *p_mux = gst_element_request_pad_simple(mux, "video_%u");   /* GStreamer >= 1.20 */
/* versões antigas: gst_element_get_request_pad(mux, "video_%u") */
GstPad *p_src = gst_element_get_static_pad(fila, "src");
gst_pad_link(p_src, p_mux);
gst_object_unref(p_src);
gst_object_unref(p_mux);
```

## 6.9 Pad probe

```c
static GstPadProbeReturn ao_buffer(GstPad *pad, GstPadProbeInfo *info, gpointer dados)
{
    GstBuffer *buf = GST_PAD_PROBE_INFO_BUFFER(info);
    g_print("PTS %" GST_TIME_FORMAT "\n", GST_TIME_ARGS(GST_BUFFER_PTS(buf)));
    return GST_PAD_PROBE_OK;          /* DROP descarta, REMOVE tira a probe */
}

GstElement *e = gst_bin_get_by_name(GST_BIN(pipeline), "conversor");
GstPad *pad = gst_element_get_static_pad(e, "src");
gst_pad_add_probe(pad, GST_PAD_PROBE_TYPE_BUFFER, ao_buffer, NULL, NULL);
gst_object_unref(pad);
gst_object_unref(e);
```

## 6.10 Laço do bus com tempo limite (parar após N segundos)

```c
int passados = 0;
while (segundos == 0 || passados < segundos) {
    GstMessage *msg = gst_bus_timed_pop_filtered(bus, GST_SECOND,
                          (GstMessageType)(GST_MESSAGE_ERROR | GST_MESSAGE_EOS));
    if (!msg) { passados++; continue; }      /* 1 s sem mensagem */
    /* tratar erro / EOS */
    gst_message_unref(msg);
    break;
}
```

## 6.11 Estilo orientado a eventos (GMainLoop)

```c
static gboolean ao_mensagem(GstBus *bus, GstMessage *msg, gpointer dados)
{
    GMainLoop *loop = (GMainLoop *)dados;
    (void)bus;
    if (GST_MESSAGE_TYPE(msg) == GST_MESSAGE_ERROR || GST_MESSAGE_TYPE(msg) == GST_MESSAGE_EOS)
        g_main_loop_quit(loop);
    return TRUE;                       /* TRUE mantém a vigia */
}

static gboolean a_cada_segundo(gpointer dados) { /* ler estatísticas */ return G_SOURCE_CONTINUE; }

GMainLoop *loop = g_main_loop_new(NULL, FALSE);
guint vigia = gst_bus_add_watch(bus, ao_mensagem, loop);
g_timeout_add_seconds(1, a_cada_segundo, NULL);
gst_element_set_state(pipeline, GST_STATE_PLAYING);
g_main_loop_run(loop);                 /* bloqueia até g_main_loop_quit */
g_source_remove(vigia);
g_main_loop_unref(loop);
```

## 6.12 Estatísticas do rtpjitterbuffer

```c
GstStructure *s = NULL;
g_object_get(jitter, "stats", &s, NULL);
guint64 recebidos = 0, perdidos = 0, atrasados = 0, jitter_ns = 0;
gst_structure_get_uint64(s, "num-pushed", &recebidos);
gst_structure_get_uint64(s, "num-lost", &perdidos);
gst_structure_get_uint64(s, "num-late", &atrasados);
gst_structure_get_uint64(s, "avg-jitter", &jitter_ns);
g_print("recebidos=%" G_GUINT64_FORMAT " perdidos=%" G_GUINT64_FORMAT "\n", recebidos, perdidos);
gst_structure_free(s);
```

## 6.13 Mensagem de timeout do udpsrc

```c
/* udpsrc timeout=3000000000 (ns) */
case GST_MESSAGE_ELEMENT: {
    const GstStructure *s = gst_message_get_structure(msg);
    if (s && gst_structure_has_name(s, "GstUDPSrcTimeout"))
        g_print("3 s sem pacotes\n");
    break;
}
```

## 6.14 GTK (3 e 4)

```c
#if GTK_CHECK_VERSION(4, 0, 0)
#define COLOCAR_NA_JANELA(j, w) gtk_window_set_child(GTK_WINDOW(j), (w))
#define LER_TEXTO(e)            gtk_editable_get_text(GTK_EDITABLE(e))
#define MOSTRAR_JANELA(j)       gtk_window_present(GTK_WINDOW(j))
#else
#define COLOCAR_NA_JANELA(j, w) gtk_container_add(GTK_CONTAINER(j), (w))
#define LER_TEXTO(e)            gtk_entry_get_text(GTK_ENTRY(e))
#define MOSTRAR_JANELA(j)       gtk_widget_show_all(j)
#endif

static void ao_clicar(GtkWidget *botao, gpointer dados) { /* montar pipeline, PLAYING, bus watch */ }

static void ao_ativar(GtkApplication *app, gpointer dados)
{
    GtkWidget *janela = gtk_application_window_new(app);
    GtkWidget *grade = gtk_grid_new();
    GtkWidget *ip = gtk_entry_new();
    GtkWidget *porta = gtk_spin_button_new_with_range(1, 65535, 1);
    GtkWidget *botao = gtk_button_new_with_label("Iniciar");
    g_signal_connect(botao, "clicked", G_CALLBACK(ao_clicar), NULL);
    gtk_grid_attach(GTK_GRID(grade), ip, 0, 0, 1, 1);       /* coluna, linha, largura, altura */
    gtk_grid_attach(GTK_GRID(grade), porta, 1, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grade), botao, 0, 1, 2, 1);
    COLOCAR_NA_JANELA(janela, grade);
    MOSTRAR_JANELA(janela);
}

int main(int argc, char *argv[])
{
    gst_init(&argc, &argv);
    GtkApplication *app = gtk_application_new("br.edu.exemplo", (GApplicationFlags)0);
    g_signal_connect(app, "activate", G_CALLBACK(ao_ativar), NULL);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}
```

Ler valores: `LER_TEXTO(ip)`, `gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(porta))`, `gtk_combo_box_text_get_active_text(...)` (liberar com `g_free`), `gtk_check_button_get_active` (GTK 4) / `gtk_toggle_button_get_active` (GTK 3).
Escrever: `gtk_label_set_text(GTK_LABEL(rotulo), "Transmitindo")`. Habilitar: `gtk_widget_set_sensitive(botao, FALSE)`.
De outra thread (probe): `g_idle_add(funcao, dados)`.

## 6.15 Erros comuns e o que significam

| Mensagem | Causa | Solução |
|---|---|---|
| `no element "x264enc"` | Plugin não instalado | Instalar plugins (ugly/bad/libav) ou trocar elemento |
| `not-negotiated` | Formatos incompatíveis entre dois elementos | Pôr `videoconvert`/`audioconvert`/`audioresample` antes do capsfilter |
| `Internal data stream error` | Erro genérico de fluxo (geralmente negociação ou pad sem ligação) | Ver o log com `GST_DEBUG=3` |
| `Could not get/set settings from/on resource` / `Address already in use` | Porta UDP ocupada | Fechar o outro receptor/VLC ou mudar a porta |
| `Error sending UDP packets` | Rede inacessível / IP de outra sub-rede | Conferir `ipconfig` e o IP de destino |
| `GLib-CRITICAL ... assertion 'G_IS_OBJECT' failed` | Usou um elemento NULL (fábrica não existe, nome errado no `get_by_name`) | Checar retorno de `factory_make` / `get_by_name` |
| Arquivo MP4/MOV corrompido | Programa terminou sem EOS | Esperar EOS; no terminal usar `gst-launch-1.0 -e` |
| Pipeline trava em PAUSED com `tee` | Faltou `queue` num ramo | Um `queue` logo depois de cada saída do `tee` |
