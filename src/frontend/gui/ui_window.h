/**
 * @file ui_window.h
 * @brief Main GNOME-themed GTK3 application window for SoundDeck.
 *
 * [WHY]
 * Presents the 3-tab audio control surface (Apps & Routing, Multi-Output
 * Share, Priority & Profiles), a compact Quick-Switch mini-player mode
 * (`--quick`), and background hide-on-close persistence (`--background`).
 */
#ifndef SOUNDDECK_FRONTEND_UI_WINDOW_H
#define SOUNDDECK_FRONTEND_UI_WINDOW_H

#include <gtk/gtk.h>
#include <stdbool.h>

/**
 * @brief Creates the main SoundDeck GTK3 window bound to a GtkApplication.
 * @remarks Stores internal UI state on the window object to support live
 * mode switching (`--quick` / `--background`) via `GtkApplication` CLI actions.
 * @param app Active GtkApplication instance.
 * @param socket_override Optional Unix socket path for isolated testing.
 * @return Newly created GtkApplicationWindow widget.
 */
GtkWidget *sd_create_main_window(GtkApplication *app,
                                 const char *socket_override);

/**
 * @brief Toggles compact Quick-Switch mini-player mode on the SoundDeck window.
 * @remarks Hides management tabs/drawers and presents active streams plus
 * 1-click speaker pills like a media-player popover.
 */
void sd_window_set_quick_mode(GtkWidget *win, bool quick);

/**
 * @brief Enables or disables background keep-alive mode on close.
 * @remarks Holds the GtkApplication reference so closing the window hides it
 * for instant reopen while `sounddeckd` stays active.
 */
void sd_window_set_background_mode(GtkWidget *win, bool background);

#endif /* SOUNDDECK_FRONTEND_UI_WINDOW_H */
