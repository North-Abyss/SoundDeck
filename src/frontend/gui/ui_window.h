/**
 * @file ui_window.h
 * @brief Main GNOME-themed GTK3 application window for SoundDeck.
 *
 * [WHY]
 * Presents the 3-tab audio control surface (Apps & Routing, Multi-Output
 * Share, Priority & Profiles) inheriting active GNOME dark/light themes.
 */
#ifndef SOUNDDECK_FRONTEND_UI_WINDOW_H
#define SOUNDDECK_FRONTEND_UI_WINDOW_H

#include <gtk/gtk.h>

GtkWidget *sd_create_main_window(GtkApplication *app, const char *socket_override);

#endif /* SOUNDDECK_FRONTEND_UI_WINDOW_H */
