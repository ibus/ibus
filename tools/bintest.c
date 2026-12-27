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
#include <glib-object.h>
#include "ibusimmodule.h"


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
test_im_module (gconstpointer user_data)
{
    int version = GPOINTER_TO_INT (user_data);
    int argc = 3;
    gchar *argv[3] = { "dummy", "--type", } ;
    guint setenv_handler_id;

    switch (version) {
    case 2:
        argv[2] = "gtk2";
        break;
    case 3:
        argv[2] = "gtk3";
        break;
    case 4:
        argv[2] = "gtk4";
        break;
    default:
        g_assert_not_reached ();
    }
    /* GTest uses a thread and im_get_context_id() calls gtk_init() -> setenv()
     * in client/gtk?/ibusim.c during the thread.
     */
    setenv_handler_id = g_log_set_handler ("GLib",
                                           G_LOG_LEVEL_DEBUG
                                           | G_LOG_LEVEL_WARNING,
                                           setenv_handler_cb,
                                           NULL);
    g_assert_cmpstr (ibus_im_module_get_id (argc, argv), ==, "ibus");
    g_log_remove_handler ("GLib", setenv_handler_id);
}

int
main (int argc, char *argv[])
{
    const gchar *test_gtk_version;
    gchar *test_path;
    /* Avoid a warning of "AT-SPI: Could not obtain desktop path or name"
     * with gtk_main().
     */
    if (!g_setenv ("NO_AT_BRIDGE", "1", TRUE))
        g_message ("Failed setenv NO_AT_BRIDGE\n");
    g_setenv ("GTK_IM_MODULE", "ibus", TRUE);
    g_test_init (&argc, &argv, NULL);

    g_assert_cmpstr(test_gtk_version = g_getenv ("TEST_GTK_VERSION"), !=, NULL);
    test_path = g_strdup_printf ("/ibus/im_module/gtk%s", test_gtk_version);
    g_assert_cmpstr(test_gtk_version, >, "0");
    g_assert_cmpstr(test_gtk_version, <, "9");
    g_assert_cmpuint(*(test_gtk_version + 1), ==, 0);
    g_test_add_data_func (test_path,
                          GINT_TO_POINTER (
                                  (int)(*test_gtk_version) - (int)'0'),
                          test_im_module);
    g_free (test_path);
    return g_test_run ();
}
