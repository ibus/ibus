#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#include <glib.h>
#include <glib/gi18n-lib.h>
#include <dlfcn.h>

#ifndef DEFAULT_IM_MODULE_TYPE
#define DEFAULT_IM_MODULE_TYPE "gtk3"
#endif

#define OPTION_TYPE_MESSAGE \
  N_("Set im-module TYPE to \"gtk2\",  \"gtk3\" or \"gtk4\". Default is " \
     "\"gtk3\".")

typedef const char * (* IBusIMGetContextIdFunc) (int *argc, char ***argv);

static char *im_module_type;


char *
ibus_im_module_get_id (int argc, char *argv[])
{
    static const GOptionEntry options[3] = {
        { "type", (char)0, (int)0, G_OPTION_ARG_STRING, &im_module_type,
          OPTION_TYPE_MESSAGE,
         "TYPE"},
        { NULL }
    };
    GOptionContext *option;
    GError *error = NULL;
    void *module;
    IBusIMGetContextIdFunc im_get_context_id;
    const char *im_context_id;
    char *retval;

    if (!(option = g_option_context_new (NULL))) {
        g_critical ("malloc GOptionContext is failed.");
        return NULL;
    }
    g_option_context_add_main_entries (option, options, GETTEXT_PACKAGE);
    g_option_context_parse (option, &argc, &argv, &error);
    if (error) {
        g_critical ("%s", error->message);
        g_clear_error (&error);
        return NULL;
    }
    g_option_context_free (option);
    if (!im_module_type)
        im_module_type = g_strdup (DEFAULT_IM_MODULE_TYPE);

    if (!g_strcmp0 (im_module_type, "gtk4") ||
        !g_strcmp0 (im_module_type, "gtk3") ||
        !g_strcmp0 (im_module_type, "gtk2")) {
        char *module_path = NULL;
#ifdef IBUS_TEST_BUILD
        const char *gtk_subdir;
        const char *module_name;
        const char *exe_prefix = g_getenv ("GTK_EXE_PREFIX");
        const char *module_path_env = g_getenv ("GTK_PATH");
        char *default_dir;
        char **module_paths;

        if (!g_strcmp0 (im_module_type, "gtk4")) {
            gtk_subdir = "gtk-4.0";
            module_name = "libim-ibus.so";
        } else if (!g_strcmp0 (im_module_type, "gtk3")) {
            gtk_subdir = "gtk-3.0";
            module_name = "im-ibus.so";
        } else if (!g_strcmp0 (im_module_type, "gtk2")) {
            gtk_subdir = "gtk-2.0";
            module_name = "im-ibus.so";
        } else {
            g_return_val_if_reached (NULL);
        }
        if (exe_prefix) {
            default_dir = g_build_filename (exe_prefix, "lib",
                                            gtk_subdir,
                                            NULL);
        } else {
            default_dir = g_build_filename (IBUS_LIBDIR,
                                            gtk_subdir,
                                            NULL);
        }
        if (module_path_env) {
            module_path = g_build_path (G_SEARCHPATH_SEPARATOR_S,
                                        module_path_env,
                                        default_dir,
                                        NULL);
        } else {
            module_path = g_build_path (G_SEARCHPATH_SEPARATOR_S,
                                        default_dir,
                                        NULL);
        }
        g_free (default_dir);
        module_paths = g_strsplit (module_path, G_SEARCHPATH_SEPARATOR_S, -1);
        g_free (module_path);
        module_path = g_build_filename (module_paths[0],
                                        "immodules",
                                        module_name,
                                        NULL);
        g_strfreev (module_paths);
#endif
        if (!module_path) {
            if (!g_strcmp0 (im_module_type, "gtk4"))
                module_path = g_strdup (GTK4_IM_MODULEDIR "/libim-ibus.so");
            else if (!g_strcmp0 (im_module_type, "gtk3"))
                module_path = g_strdup (GTK3_IM_MODULEDIR "/im-ibus.so");
            else if (!g_strcmp0 (im_module_type, "gtk2"))
                module_path = g_strdup (GTK2_IM_MODULEDIR "/im-ibus.so");
            else
                g_return_val_if_reached (NULL);
        }
        module = dlopen (module_path, RTLD_LAZY);
        g_free (module_path);
    } else {
        g_warning ("Free location is no longer supported for the security "
                   "issue.");
        return NULL;
    }
    if (!module) {
        g_warning ("Not found module: %s", dlerror ());
        return NULL;
    }

    im_get_context_id = dlsym (module, "im_get_context_id");
    if (!im_get_context_id) {
        g_warning ("Not found im_get_context_id: %s", dlerror ());
        dlclose (module);
        return NULL;
    }

    im_context_id = im_get_context_id (&argc, &argv);
    /* Backup retval before dlclose() is called. */
    retval = im_context_id ? g_strdup (im_context_id) : NULL;
    dlclose (module);
    return retval;
}

#undef DEFAULT_IM_MODULE_TYPE
