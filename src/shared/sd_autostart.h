/**
 * @file sd_autostart.h
 * @brief Shared XDG desktop autostart and systemd user unit control for SoundDeck.
 *
 * @remarks
 * Centralizes login/power-on autostart toggling so both the `sounddeck` CLI
 * (`sounddeck autostart on|off|status`) and the GTK3 Preferences switch manage
 * `~/.config/autostart/sounddeck-tray.desktop` and `sounddeckd.service` identically.
 */
#ifndef SOUNDDECK_AUTOSTART_H
#define SOUNDDECK_AUTOSTART_H

#include <stdbool.h>
#include <stddef.h>

/**
 * @brief Resolves the user's XDG autostart desktop file path.
 *
 * @param out Destination buffer for the resolved path.
 * @param cap Capacity of `out` in bytes.
 * @return true if XDG_CONFIG_HOME or HOME was available; false otherwise.
 * @remarks Uses `$XDG_CONFIG_HOME/autostart/sounddeck-tray.desktop` with `$HOME/.config` fallback.
 */
bool sd_autostart_desktop_path(char *out, size_t cap);

/**
 * @brief Checks whether SoundDeck background tray autostart is currently enabled.
 *
 * @return true if the user autostart file exists and is enabled, false otherwise.
 * @remarks Inspects `X-GNOME-Autostart-enabled` and `Hidden` keys in the desktop file.
 */
bool sd_autostart_is_enabled(void);

/**
 * @brief Enables or disables SoundDeck login/power-on autostart.
 *
 * @param enabled true to enable background tray + daemon on login, false to disable.
 * @param touch_systemd true to also run `systemctl --user enable|disable sounddeckd.service`.
 * @return true if the XDG autostart file was written successfully.
 * @remarks Pass `touch_systemd=false` in unit tests so host systemd state is untouched.
 */
bool sd_autostart_set(bool enabled, bool touch_systemd);

#endif
