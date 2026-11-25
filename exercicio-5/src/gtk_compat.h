/* Exercicio 5 - pequena camada para compilar a mesma interface com GTK 3 ou GTK 4.
 *
 * O enunciado prefere GTK 3 (Linux: pkg-config gtk+-3.0). O SDK MinGW do GStreamer 1.28
 * para Windows ja traz GTK 4 compilado com o mesmo toolchain, entao no Windows usamos GTK 4.
 * Os widgets pedidos (GtkBox, GtkLabel, GtkEntry, GtkButton, GtkComboBoxText e GtkSpinButton)
 * existem nas duas versoes; so mudam algumas funcoes de montagem e leitura.
 */
#ifndef EXERCICIO5_GTK_COMPAT_H
#define EXERCICIO5_GTK_COMPAT_H

/* GtkComboBoxText foi marcado como obsoleto no GTK 4.10, mas continua funcionando. */
#define GDK_DISABLE_DEPRECATION_WARNINGS
#include <gtk/gtk.h>

#if GTK_CHECK_VERSION(4, 0, 0)
#define USANDO_GTK4 1
#define compat_gtk_init(argc, argv) gtk_init()
#define compat_janela_nova() gtk_window_new()
#define compat_janela_filho(janela, filho) gtk_window_set_child(GTK_WINDOW(janela), (filho))
#define compat_frame_filho(frame, filho) gtk_frame_set_child(GTK_FRAME(frame), (filho))
#define compat_box_adicionar(box, filho) gtk_box_append(GTK_BOX(box), (filho))
#define compat_entrada_texto(entrada) gtk_editable_get_text(GTK_EDITABLE(entrada))
#define compat_entrada_definir(entrada, texto) gtk_editable_set_text(GTK_EDITABLE(entrada), (texto))
#define compat_check_ativo(check) gtk_check_button_get_active(GTK_CHECK_BUTTON(check))
#define compat_check_definir(check, valor) gtk_check_button_set_active(GTK_CHECK_BUTTON(check), (valor))
#define compat_mostrar(janela) gtk_window_present(GTK_WINDOW(janela))
#define compat_label_quebrar(label) gtk_label_set_wrap(GTK_LABEL(label), TRUE)
#else
#define USANDO_GTK4 0
#define compat_gtk_init(argc, argv) gtk_init((argc), (argv))
#define compat_janela_nova() gtk_window_new(GTK_WINDOW_TOPLEVEL)
#define compat_janela_filho(janela, filho) gtk_container_add(GTK_CONTAINER(janela), (filho))
#define compat_frame_filho(frame, filho) gtk_container_add(GTK_CONTAINER(frame), (filho))
#define compat_box_adicionar(box, filho) gtk_box_pack_start(GTK_BOX(box), (filho), FALSE, FALSE, 0)
#define compat_entrada_texto(entrada) gtk_entry_get_text(GTK_ENTRY(entrada))
#define compat_entrada_definir(entrada, texto) gtk_entry_set_text(GTK_ENTRY(entrada), (texto))
#define compat_check_ativo(check) gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(check))
#define compat_check_definir(check, valor) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(check), (valor))
#define compat_mostrar(janela) gtk_widget_show_all(janela)
#define compat_label_quebrar(label) gtk_label_set_line_wrap(GTK_LABEL(label), TRUE)
#endif

/* Estado com bolinha colorida: cinza parado, laranja aguardando, verde ok, vermelho erro. */
#define COR_PARADO "#777777"
#define COR_AGUARDANDO "#d08000"
#define COR_OK "#1a8f2e"
#define COR_ERRO "#c62828"

static inline void compat_definir_estado(GtkWidget *rotulo, const char *cor, const char *texto)
{
    /* Tambem registra no console cada mudanca de estado (util como evidencia). */
    const char *anterior = g_object_get_data(G_OBJECT(rotulo), "estado");
    if (g_strcmp0(anterior, texto) != 0)
    {
        g_print("[estado] %s\n", texto);
        g_object_set_data_full(G_OBJECT(rotulo), "estado", g_strdup(texto), g_free);
    }
    char *markup = g_markup_printf_escaped("<b><span foreground=\"%s\">●</span> %s</b>", cor, texto);
    gtk_label_set_markup(GTK_LABEL(rotulo), markup);
    g_free(markup);
}

static inline GtkWidget *compat_rotulo_info(void)
{
    GtkWidget *rotulo = gtk_label_new("");
    gtk_label_set_xalign(GTK_LABEL(rotulo), 0.0f);
    compat_label_quebrar(rotulo);
    gtk_label_set_selectable(GTK_LABEL(rotulo), TRUE);
    return rotulo;
}

/* GtkComboBoxText com ids (valor usado no codigo) e textos (exibidos). */
static inline GtkWidget *compat_combo_novo(const char *const *ids, const char *const *textos, const char *ativo)
{
    GtkWidget *combo = gtk_combo_box_text_new();
    for (int i = 0; ids[i]; ++i)
        gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(combo), ids[i], textos[i]);
    gtk_combo_box_set_active_id(GTK_COMBO_BOX(combo), ativo);
    return combo;
}

static inline const char *compat_combo_id(GtkWidget *combo)
{
    const char *id = gtk_combo_box_get_active_id(GTK_COMBO_BOX(combo));
    return id ? id : "";
}

/* Margem igual nos quatro lados (funciona nas duas versoes). */
static inline void compat_margem(GtkWidget *widget, int margem)
{
    gtk_widget_set_margin_start(widget, margem);
    gtk_widget_set_margin_end(widget, margem);
    gtk_widget_set_margin_top(widget, margem);
    gtk_widget_set_margin_bottom(widget, margem);
}

/* Linha "rotulo: campo" de uma GtkGrid. */
static inline void compat_grade_linha(GtkWidget *grade, int linha, const char *rotulo, GtkWidget *campo)
{
    GtkWidget *texto = gtk_label_new(rotulo);
    gtk_label_set_xalign(GTK_LABEL(texto), 0.0f);
    gtk_widget_set_hexpand(campo, TRUE);
    gtk_grid_attach(GTK_GRID(grade), texto, 0, linha, 1, 1);
    gtk_grid_attach(GTK_GRID(grade), campo, 1, linha, 1, 1);
}

static inline GtkWidget *compat_grade_nova(void)
{
    GtkWidget *grade = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grade), 6);
    gtk_grid_set_column_spacing(GTK_GRID(grade), 12);
    compat_margem(grade, 8);
    return grade;
}

static inline GtkWidget *compat_frame_novo(const char *titulo, GtkWidget *conteudo)
{
    GtkWidget *frame = gtk_frame_new(titulo);
    compat_frame_filho(frame, conteudo);
    return frame;
}

/* Opcoes de linha de comando para demonstracao e teste sem clicar:
 *   --iniciar           clica em Iniciar assim que a janela abre
 *   --encerrar-apos=S   fecha a janela depois de S segundos */
typedef struct
{
    gboolean iniciar;
    guint encerrar_apos;
} OpcoesDemo;

static inline OpcoesDemo compat_ler_opcoes(int argc, char *argv[])
{
    OpcoesDemo opcoes = {FALSE, 0};
    for (int i = 1; i < argc; ++i)
    {
        if (g_strcmp0(argv[i], "--iniciar") == 0)
            opcoes.iniciar = TRUE;
        else if (g_str_has_prefix(argv[i], "--encerrar-apos="))
            opcoes.encerrar_apos = (guint)g_ascii_strtoull(argv[i] + 16, NULL, 10);
        else
            g_printerr("Opcao ignorada: %s (use --iniciar e --encerrar-apos=S)\n", argv[i]);
    }
    return opcoes;
}

static inline gboolean compat_clicar(gpointer botao)
{
    g_signal_emit_by_name(botao, "clicked");
    return G_SOURCE_REMOVE;
}

static inline gboolean compat_fechar(gpointer janela)
{
#if GTK_CHECK_VERSION(4, 0, 0)
    gtk_window_destroy(GTK_WINDOW(janela));
#else
    gtk_widget_destroy(GTK_WIDGET(janela));
#endif
    return G_SOURCE_REMOVE;
}

static inline void compat_aplicar_opcoes(const OpcoesDemo *opcoes, GtkWidget *janela, GtkWidget *botao_iniciar)
{
    if (opcoes->iniciar)
        g_idle_add(compat_clicar, botao_iniciar);
    if (opcoes->encerrar_apos)
        g_timeout_add_seconds(opcoes->encerrar_apos, compat_fechar, janela);
}

#endif
