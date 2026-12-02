/*
 * modelo_base.c - MODELO PRONTO PARA A PROVA PRATICA (GStreamer em C).
 *
 * IDEIA: quase todo exercicio de GStreamer e "montar uma pipeline e deixar
 * rodando". Este programa ja faz toda a parte chata. Voce so troca o TEXTO
 * da pipeline nos lugares marcados com  >>> MUDE AQUI <<<.
 *
 * RECEITA DE BOLO
 *   1. Teste a pipeline no terminal com gst-launch-1.0 (veja RECEITAS-PRATICA.md).
 *      Se funcionar no terminal, vai funcionar aqui.
 *   2. Copie este arquivo:   mkdir prova ; copy modelos\modelo_base.c prova\prova.c
 *   3. Cole a pipeline testada no #define certo (PIPELINE_TRANSMISSOR, PIPELINE_RECEPTOR
 *      ou PIPELINE_LOCAL). Troque o IP por %s, a porta por %d etc. (ver comentarios).
 *   4. Compile (na raiz do repositorio):
 *        Windows: powershell -ExecutionPolicy Bypass -File scripts/compilar-simples.ps1 prova/prova.c
 *        Linux:   mkdir -p prova/build && gcc prova/prova.c -o prova/build/prova $(pkg-config --cflags --libs gstreamer-1.0)
 *   5. Rode (Windows: antes, coloque o bin do SDK no PATH, como o script avisa):
 *        .\prova\build\prova.exe receptor 5004 200 20          (terminal 1)
 *        .\prova\build\prova.exe transmissor 127.0.0.1 5004 15 (terminal 2)
 *        .\prova\build\prova.exe local 5 saida.wav
 *
 * O QUE ELE JA FAZ SOZINHO (nao precisa mexer)
 *   - valida os argumentos (IP, porta 1-65535, numeros)
 *   - monta a pipeline a partir do texto (gst_parse_launch) e mostra o erro se o texto estiver errado
 *   - roda por N segundos (ou ate o fim do arquivo, se N = 0)
 *   - se existir um elemento chamado "jitter" (rtpjitterbuffer name=jitter), imprime
 *     as estatisticas a cada segundo: recebidos, perdidos, atrasados, % de perda e jitter
 *   - no fim manda EOS, para WAV/MP4/MOV ficarem validos, espera e libera tudo
 *   - trata as mensagens de erro do bus
 *   - funcoes OPCIONAIS prontas: medir o 1o buffer (pad probe) e contar quadros por segundo
 */
#include <gst/gst.h>
#include <stdlib.h>
#include <string.h>

/* ======================================================================
 * PARTE 1 - AS PIPELINES   >>> MUDE AQUI <<<
 * Cada texto e exatamente o que voce testou no gst-launch-1.0, com:
 *   - aspas internas escritas como \"   (ex.: caps=\"application/x-rtp,...\")
 *   - IP trocado por %s, porta e numeros trocados por %d
 * ====================================================================== */

/* TRANSMISSOR. Recebe: %s = IP de destino, %d = porta.
 * Exemplo: tom de 440 Hz em G.711 mu-law (PCMU), RTP com 20 ms por pacote. */
#define PIPELINE_TRANSMISSOR                                                       \
    "audiotestsrc is-live=true wave=sine freq=440 ! audioconvert ! audioresample " \
    "! audio/x-raw,rate=8000,channels=1 ! mulawenc "                               \
    "! rtppcmupay max-ptime=20000000 ! udpsink host=%s port=%d"

/* RECEPTOR. Recebe: %d = porta, %d = latencia do jitter buffer em ms.
 * IMPORTANTE: o rtpjitterbuffer se chama "jitter" para as estatisticas aparecerem. */
#define PIPELINE_RECEPTOR                                                                     \
    "udpsrc port=%d caps=\"application/x-rtp,media=(string)audio,clock-rate=(int)8000,"       \
    "encoding-name=(string)PCMU,payload=(int)0\" "                                            \
    "! rtpjitterbuffer name=jitter latency=%d do-lost=true ! rtppcmudepay ! mulawdec "        \
    "! audioconvert ! audioresample ! autoaudiosink"

/* LOCAL (sem rede). Recebe: %s = nome do arquivo.
 * Exemplo: grava um tom em WAV 16 bits. Para tocar/converter/mostrar video, troque o texto.
 * Se a sua pipeline nao usa arquivo, apague o %s (o compilador pode avisar; e so aviso). */
#define PIPELINE_LOCAL                                                         \
    "audiotestsrc is-live=true wave=sine freq=440 ! audioconvert "             \
    "! audio/x-raw,format=S16LE,rate=44100,channels=1 ! wavenc "               \
    "! filesink location=\"%s\""

/* ======================================================================
 * PARTE 2 - FUNCOES PRONTAS (nao precisa mexer)
 * ====================================================================== */

static gint64 inicio_us = 0;         /* instante do PLAYING (para as probes) */
static gint quadros_no_segundo = 0;  /* contador da probe de quadros */
static gboolean contando_quadros = FALSE;

/* Converte texto em numero inteiro entre minimo e maximo. Retorna FALSE se invalido. */
static gboolean ler_numero(const char *texto, int minimo, int maximo, int *saida)
{
    char *fim = NULL;
    long valor = strtol(texto, &fim, 10);
    if (fim == texto || *fim != '\0' || valor < minimo || valor > maximo)
        return FALSE;
    *saida = (int)valor;
    return TRUE;
}

/* Monta a pipeline a partir do texto. Se o texto tiver erro, mostra e retorna NULL. */
static GstElement *montar_pipeline(const gchar *descricao)
{
    GError *erro = NULL;
    g_print("Pipeline:\n  %s\n", descricao);
    GstElement *pipeline = gst_parse_launch(descricao, &erro);
    if (erro)
    {
        g_printerr("Erro ao montar a pipeline: %s\n", erro->message);
        g_clear_error(&erro);
        if (pipeline)
            gst_object_unref(pipeline);
        return NULL;
    }
    return pipeline;
}

/* Mostra uma mensagem ERROR ou EOS e a libera. Retorna TRUE se era erro. */
static gboolean tratar_mensagem(GstMessage *msg)
{
    gboolean foi_erro = (GST_MESSAGE_TYPE(msg) == GST_MESSAGE_ERROR);
    if (foi_erro)
    {
        GError *falha = NULL;
        gchar *detalhe = NULL;
        gst_message_parse_error(msg, &falha, &detalhe);
        g_printerr("ERRO em %s: %s\n", GST_OBJECT_NAME(msg->src), falha->message);
        if (detalhe)
            g_printerr("  detalhe: %s\n", detalhe);
        g_clear_error(&falha);
        g_free(detalhe);
    }
    else
        g_print("Fim do fluxo (EOS).\n");
    gst_message_unref(msg);
    return foi_erro;
}

/* Le e imprime as estatisticas do rtpjitterbuffer. segundo < 0 = resumo final. */
static void mostrar_estatisticas(GstElement *jitter, int segundo)
{
    GstStructure *stats = NULL;
    g_object_get(jitter, "stats", &stats, NULL);
    if (!stats)
        return;
    guint64 recebidos = 0, perdidos = 0, atrasados = 0, jitter_ns = 0;
    gst_structure_get_uint64(stats, "num-pushed", &recebidos);
    gst_structure_get_uint64(stats, "num-lost", &perdidos);
    gst_structure_get_uint64(stats, "num-late", &atrasados);
    gst_structure_get_uint64(stats, "avg-jitter", &jitter_ns);
    double perda = (recebidos + perdidos) ? 100.0 * (double)perdidos / (double)(recebidos + perdidos) : 0.0;
    if (segundo < 0)
        g_print("RESUMO: ");
    else
        g_print("[%3d s] ", segundo);
    g_print("recebidos=%" G_GUINT64_FORMAT " perdidos=%" G_GUINT64_FORMAT " (%.1f%%) atrasados=%" G_GUINT64_FORMAT
            " jitter=%.2f ms\n",
            recebidos, perdidos, perda, atrasados, (double)jitter_ns / 1e6);
    gst_structure_free(stats);
}

/* Probe de UMA vez: imprime quanto tempo levou ate o 1o buffer passar. */
static GstPadProbeReturn probe_primeiro_buffer(GstPad *pad, GstPadProbeInfo *info, gpointer dados)
{
    (void)pad;
    (void)info;
    g_print(">>> %s apos %.3f s\n", (const gchar *)dados, (double)(g_get_monotonic_time() - inicio_us) / 1e6);
    return GST_PAD_PROBE_REMOVE; /* remove a probe: so dispara uma vez */
}

/* Probe que conta buffers (quadros de video, por exemplo). */
static GstPadProbeReturn probe_contar(GstPad *pad, GstPadProbeInfo *info, gpointer dados)
{
    (void)pad;
    (void)info;
    (void)dados;
    g_atomic_int_inc(&quadros_no_segundo);
    return GST_PAD_PROBE_OK; /* deixa o buffer passar e continua contando */
}

/* Instala uma probe no pad "nome_pad" ("src" ou "sink") do elemento "nome_elemento".
 * Use nomes que voce deu na pipeline (ex.: udpsink name=rede). */
G_GNUC_UNUSED static void instalar_probe(GstElement *pipeline, const gchar *nome_elemento, const gchar *nome_pad,
                                         gboolean contar, const gchar *texto)
{
    GstElement *elemento = gst_bin_get_by_name(GST_BIN(pipeline), nome_elemento);
    if (!elemento)
    {
        g_printerr("Probe: nao achei o elemento \"%s\" (faltou name=%s na pipeline?).\n", nome_elemento, nome_elemento);
        return;
    }
    GstPad *pad = gst_element_get_static_pad(elemento, nome_pad);
    if (pad)
    {
        /* BUFFER_LIST tambem: o udpsrc/udpsink podem trabalhar com listas de buffers. */
        GstPadProbeType tipo = (GstPadProbeType)(GST_PAD_PROBE_TYPE_BUFFER | GST_PAD_PROBE_TYPE_BUFFER_LIST);
        if (contar)
        {
            gst_pad_add_probe(pad, tipo, probe_contar, NULL, NULL);
            contando_quadros = TRUE;
        }
        else
            gst_pad_add_probe(pad, tipo, probe_primeiro_buffer, (gpointer)texto, NULL);
        gst_object_unref(pad);
    }
    else
        g_printerr("Probe: o elemento \"%s\" nao tem pad \"%s\".\n", nome_elemento, nome_pad);
    gst_object_unref(elemento);
}

/* Roda a pipeline por "segundos" (0 = ate EOS ou erro). Retorna 0 se OK, 1 se erro. */
static int rodar(GstElement *pipeline, int segundos)
{
    GstElement *jitter = gst_bin_get_by_name(GST_BIN(pipeline), "jitter"); /* NULL se nao existir */
    GstBus *bus = gst_element_get_bus(pipeline);
    GstMessageType filtro = (GstMessageType)(GST_MESSAGE_ERROR | GST_MESSAGE_EOS);
    int erro = 0;
    gboolean terminou = FALSE;

    inicio_us = g_get_monotonic_time();
    if (gst_element_set_state(pipeline, GST_STATE_PLAYING) == GST_STATE_CHANGE_FAILURE)
    {
        g_printerr("Falha ao iniciar (porta em uso? arquivo inexistente? dispositivo de audio?).\n");
        erro = 1;
        terminou = TRUE;
    }
    else if (segundos > 0)
        g_print("Rodando por %d s...\n", segundos);
    else
        g_print("Rodando ate o fim (Ctrl+C para cancelar)...\n");

    /* Espera de 1 em 1 segundo: assim da para imprimir algo a cada segundo. */
    for (int s = 1; !terminou && (segundos == 0 || s <= segundos); s++)
    {
        GstMessage *msg = gst_bus_timed_pop_filtered(bus, GST_SECOND, filtro);
        if (msg)
        {
            erro = tratar_mensagem(msg); /* chegou ERROR ou EOS */
            terminou = TRUE;
            break;
        }
        if (jitter)
            mostrar_estatisticas(jitter, s);
        if (contando_quadros)
        {
            gint q = g_atomic_int_get(&quadros_no_segundo);
            g_atomic_int_add(&quadros_no_segundo, -q);
            g_print("[%3d s] %d quadros/s\n", s, q);
        }
    }

    /* O tempo acabou sem EOS: pedir EOS para os arquivos (WAV, MP4) serem fechados direito. */
    if (!terminou)
    {
        g_print("Tempo esgotado. Enviando EOS...\n");
        gst_element_send_event(pipeline, gst_event_new_eos());
        GstMessage *msg = gst_bus_timed_pop_filtered(bus, 5 * GST_SECOND, filtro);
        if (msg)
            erro = tratar_mensagem(msg);
        else
            g_printerr("O EOS nao chegou em 5 s (arquivos podem ficar incompletos).\n");
    }

    if (jitter)
    {
        mostrar_estatisticas(jitter, -1);
        gst_object_unref(jitter);
    }
    gst_element_set_state(pipeline, GST_STATE_NULL); /* sempre NULL antes de liberar */
    gst_object_unref(bus);
    return erro;
}

/* ======================================================================
 * PARTE 3 - AJUSTES EXTRAS (opcional)   >>> MUDE AQUI SE PRECISAR <<<
 * Chamado depois de montar e antes de dar PLAYING.
 * ====================================================================== */
static void ajustar(GstElement *pipeline, const char *modo)
{
    (void)pipeline;
    (void)modo;

    /* Exemplo 1: tempo ate o 1o pacote enviado (precisa de "udpsink name=rede" no transmissor):
     *   if (strcmp(modo, "transmissor") == 0)
     *       instalar_probe(pipeline, "rede", "sink", FALSE, "1o pacote enviado");
     *
     * Exemplo 2: contar quadros por segundo (precisa de "videoconvert name=conv" na pipeline):
     *   instalar_probe(pipeline, "conv", "src", TRUE, NULL);
     *
     * Exemplo 3: mudar uma propriedade pelo nome (ex.: "audiotestsrc name=fonte"):
     *   GstElement *fonte = gst_bin_get_by_name(GST_BIN(pipeline), "fonte");
     *   if (fonte) { g_object_set(fonte, "freq", 880.0, NULL); gst_object_unref(fonte); }
     *   (freq e double: escreva 880.0, com ponto.)
     */
}

/* ======================================================================
 * PARTE 4 - MAIN: le os argumentos, escolhe o modo e roda
 * ====================================================================== */
static void mostrar_uso(const char *programa)
{
    g_printerr("Uso:\n"
               "  %s transmissor IP PORTA SEGUNDOS\n"
               "  %s receptor PORTA LATENCIA_MS SEGUNDOS\n"
               "  %s local SEGUNDOS ARQUIVO      (SEGUNDOS = 0: ate o fim)\n",
               programa, programa, programa);
}

int main(int argc, char *argv[])
{
    gst_init(&argc, &argv); /* sempre a primeira coisa */

    if (argc < 2)
    {
        mostrar_uso(argv[0]);
        return 1;
    }
    const char *modo = argv[1];
    gchar *descricao = NULL;
    int segundos = 0;

    if (strcmp(modo, "transmissor") == 0 && argc == 5)
    {
        int porta;
        if (!g_hostname_is_ip_address(argv[2]))
        {
            g_printerr("IP invalido: %s\n", argv[2]);
            return 1;
        }
        if (!ler_numero(argv[3], 1, 65535, &porta) || !ler_numero(argv[4], 1, 86400, &segundos))
        {
            g_printerr("Porta deve ser 1-65535 e segundos deve ser > 0.\n");
            return 1;
        }
        descricao = g_strdup_printf(PIPELINE_TRANSMISSOR, argv[2], porta);
    }
    else if (strcmp(modo, "receptor") == 0 && argc == 5)
    {
        int porta, latencia;
        if (!ler_numero(argv[2], 1, 65535, &porta) || !ler_numero(argv[3], 0, 60000, &latencia) ||
            !ler_numero(argv[4], 1, 86400, &segundos))
        {
            g_printerr("Porta 1-65535, latencia 0-60000 ms e segundos > 0.\n");
            return 1;
        }
        descricao = g_strdup_printf(PIPELINE_RECEPTOR, porta, latencia);
    }
    else if (strcmp(modo, "local") == 0 && argc == 4)
    {
        if (!ler_numero(argv[2], 0, 86400, &segundos))
        {
            g_printerr("Segundos invalido.\n");
            return 1;
        }
        descricao = g_strdup_printf(PIPELINE_LOCAL, argv[3]);
    }
    else
    {
        mostrar_uso(argv[0]);
        return 1;
    }

    GstElement *pipeline = montar_pipeline(descricao);
    g_free(descricao);
    if (!pipeline)
        return 1;

    ajustar(pipeline, modo);
    int resultado = rodar(pipeline, segundos);
    gst_object_unref(pipeline);
    return resultado;
}
