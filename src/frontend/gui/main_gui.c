/**
 * @file main_gui.c
 * @brief GTK3 desktop application entrypoint (`sounddeck-ui`).
 *
 * [WHY]
 * Loads semantic GNOME CSS tokens across dev, user (`~/.local`), and system
 * prefixes, registers the GNOME/KDE top-bar StatusNotifierItem indicator, and
 * supports `--quick` (compact mini switcher), `--background`, and `--quit`.
 */
#include "sd_log.h"
#include "tray_icon.h"
#include "ui_window.h"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

typedef struct {
  GtkApplication *app;
  GtkWidget *win;
  SdTrayIcon *tray;
  const char *sock;
  bool quick;
  bool background;
} GuiBootstrap;

static void load_css(void) {
  GtkCssProvider *provider = gtk_css_provider_new();
  const char *xdg_data = g_get_user_data_dir();
  char user_css[1024];
  snprintf(user_css, sizeof(user_css), "%s/sounddeck/gtk_semantic.css",
           xdg_data ? xdg_data : "");

  const char *candidates[] = {"src/themes/tokens/gtk_semantic.css", user_css,
                              "/usr/local/share/sounddeck/gtk_semantic.css",
                              "/usr/share/sounddeck/gtk_semantic.css", NULL};
  for (int i = 0; candidates[i]; i++) {
    if (candidates[i][0] && g_file_test(candidates[i], G_FILE_TEST_EXISTS)) {
      gtk_css_provider_load_from_path(provider, candidates[i], NULL);
      break;
    }
  }
  GdkScreen *screen = gdk_screen_get_default();
  if (screen) {
    gtk_style_context_add_provider_for_screen(
        screen, GTK_STYLE_PROVIDER(provider),
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
  }
  g_object_unref(provider);
}

static GtkWidget *ensure_window(GtkApplication *app, GuiBootstrap *bs) {
  if (!bs->win) {
    load_css();
    bs->win = sd_create_main_window(app, bs->sock);
    g_object_add_weak_pointer(G_OBJECT(bs->win), (gpointer *)&bs->win);
  }
  return bs->win;
}

static void on_tray_action(SdTrayAction action, gpointer user_data) {
  GuiBootstrap *bs = (GuiBootstrap *)user_data;
  if (!bs || !bs->app)
    return;

  if (action == SD_TRAY_ACTION_QUIT) {
    g_application_quit(G_APPLICATION(bs->app));
    return;
  }

  GtkWidget *win = ensure_window(bs->app, bs);
  sd_window_set_background_mode(win, true);
  bs->background = true;

  if (action == SD_TRAY_ACTION_HIDE) {
    gtk_widget_hide(win);
    return;
  }

  bool want_quick = (action == SD_TRAY_ACTION_QUICK_SWITCH);
  bs->quick = want_quick;
  sd_window_set_quick_mode(win, want_quick);
  gtk_widget_show_all(win);
  gtk_window_present(GTK_WINDOW(win));
}

static void ensure_tray(GuiBootstrap *bs) {
  if (!bs->tray && !bs->sock) {
    bs->tray = sd_tray_icon_new(on_tray_action, bs);
  }
}

static void on_activate(GtkApplication *app, gpointer user_data) {
  GuiBootstrap *bs = (GuiBootstrap *)user_data;
  ensure_tray(bs);
  GtkWidget *win = ensure_window(app, bs);
  sd_window_set_quick_mode(win, bs->quick);
  if (bs->background) {
    sd_window_set_background_mode(win, true);
  }
  gtk_widget_show_all(win);
  gtk_window_present(GTK_WINDOW(win));
}

static int on_command_line(GtkApplication *app,
                           GApplicationCommandLine *cmdline,
                           gpointer user_data) {
  GuiBootstrap *bs = (GuiBootstrap *)user_data;
  int argc = 0;
  gchar **argv = g_application_command_line_get_arguments(cmdline, &argc);
  bool req_quick = false;
  bool req_bg = false;
  bool req_quit = false;

  for (int i = 1; i < argc; i++) {
    if (strcmp(argv[i], "--quick") == 0 || strcmp(argv[i], "-q") == 0) {
      req_quick = true;
    } else if (strcmp(argv[i], "--background") == 0 ||
               strcmp(argv[i], "-b") == 0) {
      req_bg = true;
    } else if (strcmp(argv[i], "--quit") == 0) {
      req_quit = true;
    }
  }
  g_strfreev(argv);

  if (req_quit) {
    g_application_quit(G_APPLICATION(app));
    return 0;
  }

  ensure_tray(bs);

  bool first_launch = (bs->win == NULL);
  bs->quick = req_quick;
  if (req_bg)
    bs->background = true;

  GtkWidget *win = ensure_window(app, bs);
  sd_window_set_quick_mode(win, req_quick);
  if (req_bg) {
    sd_window_set_background_mode(win, true);
  }
  if (req_bg && first_launch && !req_quick) {
    /* Start hidden in background while tray indicator stays active */
    gtk_widget_hide(win);
  } else {
    gtk_widget_show_all(win);
    gtk_window_present(GTK_WINDOW(win));
  }
  return 0;
}

int main(int argc, char **argv) {
  for (int i = 1; i < argc; i++) {
    if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
      printf(
          "Usage: sounddeck-ui [--quick | --background | --quit]\n"
          "  -q, --quick       Open compact Quick-Switch mini player view\n"
          "  -b, --background  Start/keep running in background with top-bar "
          "tray\n"
          "      --quit        Quit a running background sounddeck-ui "
          "instance\n");
      return 0;
    }
  }

  GuiBootstrap bs = {
      .app = NULL,
      .win = NULL,
      .tray = NULL,
      .sock = g_getenv("SOUNDDECK_SOCKET"),
      .quick = false,
      .background = false,
  };

  GApplicationFlags flags = G_APPLICATION_HANDLES_COMMAND_LINE;
  if (bs.sock) {
    flags |= G_APPLICATION_NON_UNIQUE;
  }

  sd_log_init("sounddeck-ui");
  g_set_prgname("com.sounddeck.App");
  g_set_application_name("SoundDeck");
  GtkApplication *app = gtk_application_new("com.sounddeck.App", flags);
  bs.app = app;
  g_signal_connect(app, "activate", G_CALLBACK(on_activate), &bs);
  g_signal_connect(app, "command-line", G_CALLBACK(on_command_line), &bs);
  int status = g_application_run(G_APPLICATION(app), argc, argv);
  sd_tray_icon_free(bs.tray);
  g_object_unref(app);
  return status;
}
