/* -*- mode: C; c-basic-offset: 4; indent-tabs-mode: nil; -*- */
/* vim:set et sts=4: */
/* ibus - The Input Bus
 * Copyright (C) 2026 Takao Fujiwara <takao.fujiwara1@gmail.com>
 * Copyright (C) 2026 Red Hat, Inc.
 *
 * SPDX-License-Identifier: LGPL-2.1-or-later
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, see <https://www.gnu.org/licenses/>.
 */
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
        g_strstr_len (message, -1, SETENV_DEBUG_MESSAGE) != NULL) {
        return;
    }
    g_log_default_handler (log_domain, log_level, message, user_data);
}
#undef SETENV_DEBUG_MESSAGE


static void
finalized_cb (gpointer data, GObject *where_the_object_was)
{
    *(gboolean *) data = TRUE;
}


static void
test_widget_refcount (void)
{
    guint setenv_handler_id;
    GtkWidget *view;
    gboolean widget_is_finalized = FALSE;

    /* Moved gtk_im_multicontext_get_context_id() test to tools/bintest.c */
    g_test_message ("GTK %u.%u.%u",
                    gtk_get_major_version (), gtk_get_minor_version (),
                    gtk_get_micro_version ());

    /* setenv_handler_cb() is needed for GTK 4.23 or later as
     * now it calls ibus_im_context_set_client_widget() during the widget
     * construction.
     * FIXME: Probably GTK4 can get the GtkTextView selection colors with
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

    g_test_add_func ("/ibus/widget_refcount", test_widget_refcount);

    return g_test_run ();
}
