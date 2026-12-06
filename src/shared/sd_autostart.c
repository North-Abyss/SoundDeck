/**
 * @file sd_autostart.c
 * @brief Implementation of SoundDeck XDG autostart and systemd user service toggling.
 *
 * @remarks
 * Writes an explicit XDG `.desktop` entry with `X-GNOME-Autostart-enabled` and
 * `Hidden` flags so disabling autostart overrides any system-wide defaults cleanly.
 */
#define _POSIX_C_SOURCE 200809L
#include "sd_autostart.h"
#include "sd_log.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static void ensure_dir_recursive(const char *file_path) {
    char tmp[512];
    snprintf(tmp, sizeof(tmp), "%s", file_path);
    for (char *p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = '\0';
            if (mkdir(tmp, 0755) != 0 && errno != EEXIST) return;
            *p = '/';
        }
    }
}

bool sd_autostart_desktop_path(char *out, size_t cap) {
    if (!out || cap == 0) return false;
    const char *xdg = getenv("XDG_CONFIG_HOME");
    const char *home = getenv("HOME");
    if (xdg && xdg[0]) {
        snprintf(out, cap, "%s/autostart/sounddeck-tray.desktop", xdg);
        return true;
    }
    if (home && home[0]) {
        snprintf(out, cap, "%s/.config/autostart/sounddeck-tray.desktop", home);
        return true;
    }
    return false;
}

bool sd_autostart_is_enabled(void) {
    char path[512];
    if (!sd_autostart_desktop_path(path, sizeof(path))) return false;
    FILE *f = fopen(path, "r");
    if (!f) return false;
    char line[256];
    bool enabled = true;
    while (fgets(line, sizeof(line), f)) {
        if (strstr(line, "X-GNOME-Autostart-enabled=false") != NULL ||
            strstr(line, "Hidden=true") != NULL) {
            enabled = false;
        }
    }
    fclose(f);
    return enabled;
}

static void resolve_ui_exec(char *out, size_t cap) {
    const char *home = getenv("HOME");
    if (home && home[0]) {
        char local_bin[512];
        snprintf(local_bin, sizeof(local_bin), "%s/.local/bin/sounddeck-ui", home);
        struct stat st;
        if (stat(local_bin, &st) == 0) {
            snprintf(out, cap, "%s --background", local_bin);
            return;
        }
    }
    snprintf(out, cap, "sounddeck-ui --background");
}

bool sd_autostart_set(bool enabled, bool touch_systemd) {
    char path[512];
    if (!sd_autostart_desktop_path(path, sizeof(path))) return false;
    ensure_dir_recursive(path);

    char exec_cmd[560];
    resolve_ui_exec(exec_cmd, sizeof(exec_cmd));

    FILE *f = fopen(path, "w");
    if (!f) return false;
    fprintf(f,
            "[Desktop Entry]\n"
            "Type=Application\n"
            "Name=SoundDeck Tray\n"
            "Comment=Keep SoundDeck Quick-Switch audio companion active in the system top bar\n"
            "Exec=%s\n"
            "Icon=sounddeck\n"
            "Terminal=false\n"
            "Categories=AudioVideo;Audio;\n"
            "NoDisplay=true\n"
            "Hidden=%s\n"
            "X-GNOME-Autostart-enabled=%s\n",
            exec_cmd,
            enabled ? "false" : "true",
            enabled ? "true" : "false");
    fclose(f);

    if (touch_systemd) {
        const char *cmd = enabled
            ? "systemctl --user enable --now sounddeckd.service >/dev/null 2>&1 || true"
            : "systemctl --user disable sounddeckd.service >/dev/null 2>&1 || true";
        int rc = system(cmd);
        (void)rc;
    }

    sd_log_write(SD_LOG_INFO, "autostart", "login autostart set enabled=%s", enabled ? "true" : "false");
    return true;
}
