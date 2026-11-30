/**
 * @file main_gui.c
 * @brief GTK3 desktop application entrypoint (`sounddeck-ui`).
 *
 * [WHY]
 * Loads semantic GNOME CSS tokens, ensures sounddeckd is reachable (unless
 * overridden via SOUNDDECK_SOCKET for isolated E2E tests), and opens UI.
 */
#include "ui_window.h"
#include <stdlib.h>

static void load_css(void) {
    GtkCssProvider *provider = gtk_css_provider_new();
    const char *candidates[] = {
        "src/themes/tokens/gtk_semantic.css",
        "/usr/share/sounddeck/gtk_semantic.css",
        NULL
    };
    for (int i = 0; candidates[i]; i++) {
        if (g_file_test(candidates[i], G_FILE_TEST_EXISTS)) {
            gtk_css_provider_load_from_path(provider, candidates[i], NULL);
            break;
        }
    }
    GdkScreen *screen = gdk_screen_get_default();
    if (screen) {
        gtk_style_context_add_provider_for_screen(
            screen,
            GTK_STYLE_PROVIDER(provider),
            GTK_STYLE_PROVIDER_PRIORITY_APPLICATION
        );
    }
    g_object_unref(provider);
}

static void on_activate(GtkApplication *app, gpointer user_data) {
    (void)user_data;
    load_css();
    const char *sock = g_getenv("SOUNDDECK_SOCKET");
    GtkWidget *win = sd_create_main_window(app, sock);
    gtk_widget_show_all(win);
}

int main(int argc, char **argv) {
    GApplicationFlags flags = g_getenv("SOUNDDECK_SOCKET")
        ? G_APPLICATION_NON_UNIQUE
        : G_APPLICATION_DEFAULT_FLAGS;
    GtkApplication *app = gtk_application_new("com.sounddeck.App", flags);
    g_signal_connect(app, "activate", G_CALLBACK(on_activate), NULL);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}
