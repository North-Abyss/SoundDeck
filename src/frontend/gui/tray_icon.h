/**
 * @file tray_icon.h
 * @brief Zero-dependency D-Bus StatusNotifierItem tray companion for SoundDeck.
 *
 * [WHY]
 * GNOME (via Ubuntu AppIndicators), KDE Plasma, XFCE, and Wayland panels host
 * `org.kde.StatusNotifierItem` + `com.canonical.dbusmenu` over Session D-Bus.
 * Implementing the protocol directly with GLib's built-in `GDBus` keeps the
 * Quick-Switch menu and background lifecycle always accessible in the top bar
 * without adding extra C library dependencies to `.deb`/`.rpm` packages.
 */
#ifndef SOUNDDECK_FRONTEND_TRAY_ICON_H
#define SOUNDDECK_FRONTEND_TRAY_ICON_H

#include <gio/gio.h>

typedef struct SdTrayIcon SdTrayIcon;

/**
 * @brief Action identifiers triggered from the desktop top-bar tray icon.
 */
typedef enum {
  SD_TRAY_ACTION_QUICK_SWITCH = 1,
  SD_TRAY_ACTION_SHOW_FULL = 2,
  SD_TRAY_ACTION_HIDE = 4,
  SD_TRAY_ACTION_QUIT = 5
} SdTrayAction;

/**
 * @brief Callback invoked on the GTK main loop when a tray action is triggered.
 */
typedef void (*SdTrayActionCallback)(SdTrayAction action, gpointer user_data);

/**
 * @brief Registers a StatusNotifierItem + DBusMenu tray icon on Session D-Bus.
 * @remarks Safe to call in headless/Broadway environments; fails softly without
 * blocking or emitting GLib critical warnings when D-Bus is unavailable.
 * @param cb Callback receiving tray menu / activation events.
 * @param user_data Opaque user pointer passed to `cb`.
 * @return Allocated `SdTrayIcon*` handle, freed with `sd_tray_icon_free()`.
 */
SdTrayIcon *sd_tray_icon_new(SdTrayActionCallback cb, gpointer user_data);

/**
 * @brief Unregisters D-Bus objects/names and frees the tray icon handle.
 * @remarks Idempotent on NULL.
 */
void sd_tray_icon_free(SdTrayIcon *tray);

#endif /* SOUNDDECK_FRONTEND_TRAY_ICON_H */
