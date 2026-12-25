#include <gtk/gtk.h>
#include <ibus.h>

#define SETENV_DEBUG_MESSAGE "setenv()/putenv() are not thread-safe"


static void
setenv_handler_cb (const gchar *log_domain,
                   GLogLevelFlags log_level,
                   const gchar   *message,
                   gpointer       user_data)
{
    if (message != NULL &&
        g_strstr_len (message,
                      strlen (SETENV_DEBUG_MESSAGE),
                      SETENV_DEBUG_MESSAGE) != NULL) {
        return;
    }
    g_log_default_handler (log_domain, log_level, message, user_data);
}


static void
finalized_cb (gpointer data, GObject *where_the_object_was)
{
    *(gboolean *) data = TRUE;
}


static void
test_im_module (void)
{
    GtkIMContext *im_context = gtk_im_multicontext_new ();
    char *preedit_string = NULL;
    PangoAttrList *preedit_attrs = NULL;

    g_test_message ("GTK %u.%u.%u",
                    gtk_get_major_version (), gtk_get_minor_version (),
                    gtk_get_micro_version ());
    /* FIXME: It's better to use ibus/tools/liblibibusimmodule.a */
    gtk_im_context_get_preedit_string (im_context,
                                       &preedit_string,
                                       &preedit_attrs,
                                       0);
    g_assert_cmpstr (gtk_im_multicontext_get_context_id (
                             GTK_IM_MULTICONTEXT (im_context)),
                     ==, "ibus");
    g_object_unref (im_context);
}


static void
test_widget_refcount (void)
{
    guint setenv_handler_id;
    GtkWidget *view;
    gboolean widget_is_finalized = FALSE;

    /* FIXME: Probably GTK4 can get the GtkTextView selection colors with
     * the CSS property without the instance of GtkTextView so
     * setenv() can deleted in ibus/client/gtk4/ibusimcontext.c:
     * ibus_im_context_set_client_widget().
     */
    setenv_handler_id = g_log_set_handler ("GLib",
                                           G_LOG_LEVEL_DEBUG
                                           | G_LOG_LEVEL_WARNING,
                                           setenv_handler_cb,
                                           NULL);
    view = gtk_text_view_new ();
    g_log_remove_handler ("GLib", setenv_handler_id);

    g_object_ref_sink (view);
    g_object_weak_ref (G_OBJECT (view), finalized_cb, &widget_is_finalized);
    g_assert_cmpuint (G_OBJECT (view)->ref_count, ==, 1);
    g_object_unref (view);
    g_assert_true (widget_is_finalized);
}


int
main (int argc, char *argv[])
{
    /* Avoid a warning of "AT-SPI: Could not obtain desktop path or name"
     * with gtk_main().
     */
    if (!g_setenv ("NO_AT_BRIDGE", "1", TRUE))
        g_message ("Failed setenv NO_AT_BRIDGE\n");
#if GTK_CHECK_VERSION (4, 0, 0)
    gtk_init ();
#else
    gtk_init (&argc, &argv);
#endif
    ibus_init ();
    g_setenv ("GTK_IM_MODULE", "ibus", TRUE);
    g_test_init (&argc, &argv, NULL);

    g_test_add_func ("/ibus/im_module", test_im_module);
    g_test_add_func ("/ibus/widget_refcount", test_widget_refcount);

    return g_test_run ();
}
