/* -*- mode: C; c-basic-offset: 4; indent-tabs-mode: nil; -*- */

#include <locale.h>
#include <string.h>
#include <unistd.h>
#include "ibus.h"

static IBusBus *bus;

#define BEFORE_ENGINE "xkb:us::eng"
#define AFTER_ENGINE "xkb:jp::jpn"

static const gchar *engine_names[] = {
    BEFORE_ENGINE,
    AFTER_ENGINE
};

static const gchar *engine_names2[] = {
    AFTER_ENGINE,
    BEFORE_ENGINE
};

static void
change_global_engine (gboolean reverse)
{
    gint i;

    for (i = 0; i < G_N_ELEMENTS (engine_names); i++) {
        const gchar *engine_name = engine_names[i];
        if (reverse)
            engine_name = engine_names2[i];
        ibus_bus_set_global_engine (bus, engine_name);
        IBusEngineDesc *engine_desc = ibus_bus_get_global_engine (bus);
        g_assert_cmpstr (ibus_engine_desc_get_name (engine_desc),
                         ==,
                         engine_name);
        g_object_unref (G_OBJECT (engine_desc));
    }
}

static void
change_context_engine (IBusInputContext *context)
{
    gint i;

    for (i = 0; i < G_N_ELEMENTS (engine_names); i++) {
        ibus_input_context_set_engine (context, engine_names[i]);
        IBusEngineDesc *engine_desc = ibus_input_context_get_engine (context);
        g_assert_cmpstr (ibus_engine_desc_get_name (engine_desc),
                         ==,
                         engine_names[i]);
        g_object_unref (engine_desc);
    }
}

typedef struct {
    gint count;
    guint timeout_id;
    guint idle_id;
    gboolean reverse;
} GlobalEngineChangedData;

static void
global_engine_changed_cb (IBusBus *bus, gchar *name, gpointer user_data)
{
    GlobalEngineChangedData *data = (GlobalEngineChangedData *) user_data;
    if (data->count++ == 1)
        ibus_quit ();
}

static gboolean
timeout_cb (gpointer user_data)
{
    GlobalEngineChangedData *data = (GlobalEngineChangedData *) user_data;
    if (data->count == 0)
        ibus_quit ();
    data->timeout_id = 0;
    return FALSE;
}

static gboolean
change_global_engine_cb (gpointer user_data)
{
    GlobalEngineChangedData *data = (GlobalEngineChangedData *) user_data;
    change_global_engine (data->reverse);
    data->idle_id = 0;
    return FALSE;
}

gboolean
_wait_for_key_release_cb (gpointer user_data)
{
    GMainLoop *loop = (GMainLoop *)user_data;
    /* If this program is invoked by manual with Enter key in GNOME
     * Wayland session, ibus_input_context_focus_in() can be called in
     * test_context_engine_set_by_global() before the key release of
     * the Enter key so ibus/bus/inputcontext.c:_ic_process_key_event()
     * could call another bus_input_context_focus_in() in that test case
     * and fail.
     */
    g_test_message ("Wait for 3 seconds for key release event");
    g_main_loop_quit (loop);
    return G_SOURCE_REMOVE;
}

static void
test_init (void)
{
    char *tty_name = ttyname (STDIN_FILENO);
    GMainLoop *loop = g_main_loop_new (NULL, TRUE);
    g_test_message ("Test on %s", tty_name ? tty_name : "(null)");
    if (tty_name && g_strstr_len (tty_name, -1, "pts")) {
        g_timeout_add_seconds (3, _wait_for_key_release_cb, loop);
        g_main_loop_run (loop);
    }
    g_main_loop_unref (loop);
}

static void
test_global_engine (void)
{
    GLogLevelFlags flags;
    IBusEngineDesc *desc;
    GlobalEngineChangedData data;
    guint handler_id;

    if (!ibus_bus_get_use_global_engine (bus))
        return;

    /* "No global engine." warning is not critical message. */
    flags = g_log_set_always_fatal (G_LOG_LEVEL_CRITICAL);
    desc = ibus_bus_get_global_engine (bus);
    g_log_set_always_fatal (flags);
    if (desc &&
        !g_strcmp0 (BEFORE_ENGINE, ibus_engine_desc_get_name (desc))) {
        data.reverse = TRUE;
    } else {
        data.reverse = FALSE;
    }
    g_test_message ("Initial engine name: %s",
                    desc ? ibus_engine_desc_get_name (desc) : "(null)");
    if (desc)
        g_object_unref (desc);

    data.count = 0;

    handler_id = g_signal_connect (bus,
                                   "global-engine-changed",
                                   G_CALLBACK (global_engine_changed_cb),
                                   &data);
    data.timeout_id = g_timeout_add_seconds (3, timeout_cb, &data);
    data.idle_id = g_idle_add ((GSourceFunc) change_global_engine_cb, &data);

    ibus_main ();

    g_assert_cmpint (data.count, ==, G_N_ELEMENTS (engine_names));

    if (data.idle_id > 0)
        g_source_remove (data.idle_id);
    if (data.timeout_id > 0)
        g_source_remove (data.timeout_id);
    g_signal_handler_disconnect (bus, handler_id);
}

static void
test_context_engine (void)
{
    IBusEngineDesc *engine_desc;
    IBusInputContext *context;

    if (ibus_bus_get_use_global_engine (bus))
        return;

    context = ibus_bus_create_input_context (bus, "test");
    ibus_input_context_set_capabilities (context, IBUS_CAP_FOCUS);

    /* ibus_bus_set_global_engine() changes focused context engine. */
    ibus_input_context_focus_in (context);

    change_context_engine (context);
    engine_desc = ibus_input_context_get_engine (context);
    g_assert_cmpstr (ibus_engine_desc_get_name (engine_desc), ==, AFTER_ENGINE);
    g_object_unref (engine_desc);

    g_object_unref (context);
}

static void
test_context_engine_set_by_global (void)
{
    IBusEngineDesc *engine_desc;
    IBusInputContext *context;

    if (!ibus_bus_get_use_global_engine (bus))
        return;

    context = ibus_bus_create_input_context (bus, "test");
    ibus_input_context_set_capabilities (context, IBUS_CAP_FOCUS);

    /* ibus_bus_set_global_engine() changes focused context engine. */
    ibus_input_context_focus_in (context);

    change_global_engine (FALSE);

    /* ibus_input_context_set_engine() does not take effect when
       global engine is used. */
    ibus_input_context_set_engine (context, BEFORE_ENGINE);

    engine_desc = ibus_input_context_get_engine (context);
    g_assert_cmpstr (ibus_engine_desc_get_name (engine_desc), ==, AFTER_ENGINE);
    g_object_unref (engine_desc);

    g_object_unref (context);
}

static void
test_context_engine_set_by_focus (void)
{
    IBusEngineDesc *engine_desc;
    IBusInputContext *context, *another_context;

    if (!ibus_bus_get_use_global_engine (bus))
        return;

    context = ibus_bus_create_input_context (bus, "test");
    ibus_input_context_set_capabilities (context, IBUS_CAP_FOCUS);

    another_context = ibus_bus_create_input_context (bus, "another");
    ibus_input_context_set_capabilities (another_context, IBUS_CAP_FOCUS);

    ibus_input_context_focus_in (context);

    change_global_engine (FALSE);

    /* When focus is lost, context engine is set to "dummy". */
    ibus_input_context_focus_in (another_context);

    engine_desc = ibus_input_context_get_engine (context);
    g_assert_cmpstr (ibus_engine_desc_get_name (engine_desc), ==, "dummy");
    g_object_unref (engine_desc);

    engine_desc = ibus_input_context_get_engine (another_context);
    g_assert_cmpstr (ibus_engine_desc_get_name (engine_desc), ==, AFTER_ENGINE);
    g_object_unref (engine_desc);

    g_object_unref (context);
    g_object_unref (another_context);
}

typedef struct {
    GMainLoop *loop;
    guint      n_pending;
    guint      timeout_id;
    gboolean   superseded_ok;
    GError    *superseded_error;
    gboolean   latest_ok;
    GError    *latest_error;
} SupersededData;

static void
superseded_reply_cb (SupersededData *data)
{
    if (--data->n_pending == 0)
        g_main_loop_quit (data->loop);
}

static void
set_global_engine_superseded_cb (GObject      *object,
                                 GAsyncResult *res,
                                 gpointer      user_data)
{
    SupersededData *data = user_data;
    data->superseded_ok = ibus_bus_set_global_engine_async_finish (
            bus, res, &data->superseded_error);
    superseded_reply_cb (data);
}

static void
set_global_engine_latest_cb (GObject      *object,
                             GAsyncResult *res,
                             gpointer      user_data)
{
    SupersededData *data = user_data;
    data->latest_ok = ibus_bus_set_global_engine_async_finish (
            bus, res, &data->latest_error);
    superseded_reply_cb (data);
}

static gboolean
superseded_timeout_cb (gpointer user_data)
{
    g_error ("SetGlobalEngine did not reply in time");
    return G_SOURCE_REMOVE;
}

/**
 * Test for bus/ibusimpl.c:_ibus_set_global_engine_ready_cb()
 */
static void
test_global_engine_superseded (void)
{
    IBusEngineDesc *engine_desc;
    IBusInputContext *context;
    guint n_cancelled = 0;
    gint i;

    if (!ibus_bus_get_use_global_engine (bus))
        return;

    context = ibus_bus_create_input_context (bus, "test");
    ibus_input_context_set_capabilities (context, IBUS_CAP_FOCUS);
    ibus_input_context_focus_in (context);
    ibus_bus_set_global_engine (bus, BEFORE_ENGINE);

    /* A SetGlobalEngine that arrives while an earlier one is still creating
     * its engine supersedes it. The earlier caller gets G_IO_ERROR_CANCELLED,
     * not a generic failure, so that it does not treat the switch as failed.
     * Whether the second call arrives before the engine of the first one is
     * created depends on scheduling, so send several pairs. */
    for (i = 0; i < 10; i++) {
        const gchar *superseded = (i % 2) ? BEFORE_ENGINE : AFTER_ENGINE;
        const gchar *latest = (i % 2) ? AFTER_ENGINE : BEFORE_ENGINE;
        SupersededData data = { NULL, };

        data.loop = g_main_loop_new (NULL, FALSE);
        data.n_pending = 2;
        data.timeout_id = g_timeout_add_seconds (10, superseded_timeout_cb,
                                                 NULL);
        ibus_bus_set_global_engine_async (bus, superseded, -1, NULL,
                                          set_global_engine_superseded_cb,
                                          &data);
        ibus_bus_set_global_engine_async (bus, latest, -1, NULL,
                                          set_global_engine_latest_cb,
                                          &data);
        g_main_loop_run (data.loop);
        g_source_remove (data.timeout_id);
        g_main_loop_unref (data.loop);

        if (!data.superseded_ok) {
            g_assert_error (data.superseded_error,
                            G_IO_ERROR, G_IO_ERROR_CANCELLED);
            g_clear_error (&data.superseded_error);
            n_cancelled++;
        }
        g_assert_no_error (data.latest_error);
        g_assert_true (data.latest_ok);

        engine_desc = ibus_bus_get_global_engine (bus);
        g_assert_cmpstr (ibus_engine_desc_get_name (engine_desc), ==, latest);
        g_object_unref (engine_desc);
    }
    g_assert_cmpuint (n_cancelled, >, 0);

    g_object_unref (context);
}

static void
register_component (GDBusConnection *connection)
{
    IBusComponent *component;
    GVariant *result;
    GError *error = NULL;

    component = ibus_component_new ("test.dynamic", "", "", "", "", "", "",
                                    "");
    ibus_component_add_engine (
            component,
            ibus_engine_desc_new ("test-dynamic", "", "", "", "", "", "",
                                  "us"));
    result = g_dbus_connection_call_sync (
            connection,
            IBUS_SERVICE_IBUS,
            IBUS_PATH_IBUS,
            IBUS_INTERFACE_IBUS,
            "RegisterComponent",
            g_variant_new ("(v)",
                           ibus_serializable_serialize (
                                   IBUS_SERIALIZABLE (component))),
            NULL,
            G_DBUS_CALL_FLAGS_NONE,
            -1,
            NULL,
            &error);
    g_assert_no_error (error);
    g_variant_unref (result);
    g_object_unref (component);
}

static void
set_dynamic_global_engine_cb (GObject      *object,
                              GAsyncResult *res,
                              gpointer      user_data)
{
    GError *error = NULL;

    ibus_bus_set_global_engine_async_finish (bus, res, &error);
    g_assert_no_error (error);
    g_main_loop_quit ((GMainLoop *) user_data);
}

static GDBusConnection *
new_ibus_connection (void)
{
    GDBusConnection *connection;
    GError *error = NULL;

    connection = g_dbus_connection_new_for_address_sync (
            ibus_get_address (),
            G_DBUS_CONNECTION_FLAGS_AUTHENTICATION_CLIENT |
            G_DBUS_CONNECTION_FLAGS_MESSAGE_BUS_CONNECTION,
            NULL,
            NULL,
            &error);
    g_assert_no_error (error);
    return connection;
}

typedef struct {
    GMainLoop   *loop;
    const gchar *name;
} ExitData;

static void
connection_gone_cb (IBusBus     *bus,
                    const gchar *name,
                    const gchar *old_owner,
                    const gchar *new_owner,
                    gpointer     user_data)
{
    ExitData *data = user_data;

    if (g_strcmp0 (name, data->name) == 0 && g_strcmp0 (new_owner, "") == 0)
        g_main_loop_quit (data->loop);
}

static gboolean
exit_timeout_cb (gpointer user_data)
{
    g_error ("Connection did not go away in time");
    return G_SOURCE_REMOVE;
}

static void
close_and_wait_for_exit (GDBusConnection *connection)
{
    ExitData data;
    gulong handler_id;
    guint timeout_id;
    GError *error = NULL;

    data.loop = g_main_loop_new (NULL, FALSE);
    data.name = g_dbus_connection_get_unique_name (connection);
    handler_id = g_signal_connect (bus, "name-owner-changed",
                                   G_CALLBACK (connection_gone_cb), &data);
    timeout_id = g_timeout_add_seconds (10, exit_timeout_cb, NULL);
    g_dbus_connection_close_sync (connection, NULL, &error);
    g_assert_no_error (error);
    g_main_loop_run (data.loop);
    g_source_remove (timeout_id);
    g_signal_handler_disconnect (bus, handler_id);
    g_main_loop_unref (data.loop);
}

static void
global_engine_restored_cb (IBusBus     *bus,
                           const gchar *name,
                           gpointer     user_data)
{
    if (g_strcmp0 (name, BEFORE_ENGINE) == 0)
        g_main_loop_quit ((GMainLoop *) user_data);
}

static gboolean
restore_timeout_cb (gpointer user_data)
{
    g_error ("Global engine was not restored in time");
    return G_SOURCE_REMOVE;
}

static void
assert_global_engine (const gchar *name)
{
    IBusEngineDesc *engine_desc;

    engine_desc = ibus_bus_get_global_engine (bus);
    g_assert_nonnull (engine_desc);
    g_assert_cmpstr (ibus_engine_desc_get_name (engine_desc), ==, name);
    g_object_unref (engine_desc);
}

static void
test_global_engine_survives_component_exit (void)
{
    GDBusConnection *connection;
    IBusFactory *factory;
    GMainLoop *loop;
    gulong handler_id;
    guint timeout_id;
    GError *error = NULL;

    if (!ibus_bus_get_use_global_engine (bus))
        return;

    ibus_bus_set_watch_dbus_signal (bus, TRUE);
    ibus_bus_set_global_engine (bus, BEFORE_ENGINE);

    connection = new_ibus_connection ();
    factory = ibus_factory_new (connection);
    ibus_factory_add_engine (factory, "test-dynamic", IBUS_TYPE_ENGINE);
    register_component (connection);

    loop = g_main_loop_new (NULL, FALSE);
    ibus_bus_set_global_engine_async (bus, "test-dynamic", -1, NULL,
                                      set_dynamic_global_engine_cb, loop);
    g_main_loop_run (loop);
    assert_global_engine ("test-dynamic");

    handler_id = g_signal_connect (bus, "global-engine-changed",
                                   G_CALLBACK (global_engine_restored_cb),
                                   loop);
    timeout_id = g_timeout_add_seconds (10, restore_timeout_cb, NULL);
    g_dbus_connection_close_sync (connection, NULL, &error);
    g_assert_no_error (error);
    g_main_loop_run (loop);
    g_source_remove (timeout_id);
    g_signal_handler_disconnect (bus, handler_id);
    g_main_loop_unref (loop);
    while (g_main_context_iteration (NULL, FALSE));
    ibus_object_destroy (IBUS_OBJECT (factory));
    g_object_unref (connection);
    assert_global_engine (BEFORE_ENGINE);

    connection = new_ibus_connection ();
    register_component (connection);
    close_and_wait_for_exit (connection);
    g_object_unref (connection);
    assert_global_engine (BEFORE_ENGINE);

    ibus_bus_set_watch_dbus_signal (bus, FALSE);
}

gint
main (gint    argc,
      gchar **argv)
{
    gint result;
    /* To get UTF-8 error messages with glib2 */
    setlocale (LC_ALL, "");
    ibus_init ();
    g_test_init (&argc, &argv, NULL);
    bus = ibus_bus_new ();
    g_object_unref (bus);
    bus = ibus_bus_new (); // crosbug.com/17293

    ibus_bus_set_watch_ibus_signal (bus, TRUE);

    g_test_add_func ("/ibus/engine-switch/test-init",
                     test_init);
    g_test_add_func ("/ibus/engine-switch/global-engine",
                     test_global_engine);
    g_test_add_func ("/ibus/engine-switch/context-engine",
                     test_context_engine);
    g_test_add_func ("/ibus/engine-switch/context-engine-set-by-global",
                     test_context_engine_set_by_global);
    g_test_add_func ("/ibus/engine-switch/context-engine-set-by-focus",
                     test_context_engine_set_by_focus);
    g_test_add_func ("/ibus/engine-switch/global-engine-superseded",
                     test_global_engine_superseded);
    g_test_add_func ("/ibus/engine-switch/global-engine-survives-component-exit",
                     test_global_engine_survives_component_exit);

    result = g_test_run ();
    g_object_unref (bus);

    return result;
}
