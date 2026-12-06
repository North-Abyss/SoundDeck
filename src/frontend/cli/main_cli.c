/**
 * @file main_cli.c
 * @brief Lightweight CLI (`sounddeck`) for PipeWire control alongside qpwgraph.
 *
 * [WHY]
 * Lets users inspect status, adjust per-app/device volume, toggle multi-output
 * delay sync, and switch profiles from terminal or keyboard shortcuts.
 */
#define _POSIX_C_SOURCE 200809L
#include "ipc_client.h"
#include "sd_autostart.h"
#include "sd_json.h"

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void print_usage(void) {
    printf("SoundDeck CLI (works alongside qpwgraph)\n\n"
           "Usage:\n"
           "  sounddeck start [--background|--quick] [--profile <name>]\n"
           "  sounddeck stop\n"
           "  sounddeck autostart <on|off|status>\n"
           "  sounddeck prefs [list]\n"
           "  sounddeck prefs set <layout|style|ducking> <value>\n"
           "  sounddeck prefs set color <device_name> <blue|purple|teal|amber|red|green|none>\n"
           "  sounddeck logs\n"
           "  sounddeck status\n"
           "  sounddeck vol <node_id|name> <0..150>\n"
           "  sounddeck mute <node_id|name> <on|off>\n"
           "  sounddeck route <stream_id|app> <sink_name>\n"
           "  sounddeck default <sink_id|sink_name>\n"
           "  sounddeck multi <sink1:delay_ms> <sink2:delay_ms> [...]\n"
           "  sounddeck multi off\n"
           "  sounddeck profile list\n"
           "  sounddeck profile save <name> [bt_auto_sink]\n"
           "  sounddeck profile load <name>\n"
           "  sounddeck profile delete <name>\n"
           "  sounddeck priority set <sink1> [sink2 ...]\n"
           "  sounddeck priority apply\n");
}

static void print_status(const char *resp_json) {
    SdJsonValue *root = sd_json_parse(resp_json);
    if (!root) { puts(resp_json); return; }
    const SdJsonValue *snap = sd_json_get(root, "snapshot");
    printf("Default Sink:   %s\n", sd_json_get_str(snap, "default_sink", "(none)"));
    printf("Default Source: %s\n", sd_json_get_str(snap, "default_source", "(none)"));

    const SdJsonValue *comb = sd_json_get(snap, "combine");
    printf("Multi-Output:   %s\n", sd_json_get_bool(comb, "active", false) ? "ACTIVE" : "OFF");

    printf("\nDevices:\n");
    const SdJsonValue *devs = sd_json_get(snap, "devices");
    for (const SdJsonValue *d = devs ? devs->child : NULL; d; d = d->next) {
        int id = sd_json_get_int(d, "node_id", 0);
        int kind = sd_json_get_int(d, "kind", 0);
        const char *desc = sd_json_get_str(d, "description", "");
        const char *name = sd_json_get_str(d, "name", "");
        double vol = sd_json_get_num(d, "volume", 1.0);
        bool muted = sd_json_get_bool(d, "muted", false);
        bool bt = sd_json_get_bool(d, "is_bluetooth", false);
        bool def = sd_json_get_bool(d, "is_default", false);
        printf("  [%3d] %-6s %s%s %.0f%%%s  %s (%s)\n",
               id, kind == 0 ? "SINK" : "SOURCE",
               def ? "*" : " ", bt ? "[BT]" : "    ",
               vol * 100.0, muted ? " [MUTED]" : "", desc, name);
    }

    printf("\nStreams:\n");
    const SdJsonValue *strs = sd_json_get(snap, "streams");
    if (!strs || !strs->child) {
        printf("  (no active audio streams)\n");
    } else {
        for (const SdJsonValue *s = strs->child; s; s = s->next) {
            printf("  [%3d] %-16s %.0f%%%s -> %s\n",
                   sd_json_get_int(s, "node_id", 0),
                   sd_json_get_str(s, "app_name", ""),
                   sd_json_get_num(s, "volume", 1.0) * 100.0,
                   sd_json_get_bool(s, "muted", false) ? " [MUTED]" : "",
                   sd_json_get_str(s, "target_sink_name", "(default)"));
        }
    }
    sd_json_free(root);
}

static int send_and_print(const char *json, bool status_mode) {
    char *resp = sd_ipc_request(NULL, json, true);
    if (!resp) {
        fprintf(stderr, "sounddeck: failed to reach sounddeckd\n");
        return 1;
    }
    if (status_mode) {
        print_status(resp);
        free(resp);
        return 0;
    }
    SdJsonValue *r = sd_json_parse(resp);
    bool ok = sd_json_get_bool(r, "ok", false);
    const char *msg = sd_json_get_str(r, "message", resp);
    printf("%s: %s\n", ok ? "OK" : "ERR", msg);
    sd_json_free(r);
    free(resp);
    return ok ? 0 : 1;
}

int main(int argc, char **argv) {
    if (argc < 2 || strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0) {
        print_usage();
        return 0;
    }

    SdStrBuf sb;
    sd_sb_init(&sb);
    int rc = 1;

    if (strcmp(argv[1], "start") == 0) {
        const char *ui_flag = NULL;
        const char *prof_name = NULL;
        for (int i = 2; i < argc; i++) {
            if (strcmp(argv[i], "--background") == 0 || strcmp(argv[i], "-b") == 0) {
                ui_flag = "--background";
            } else if (strcmp(argv[i], "--quick") == 0 || strcmp(argv[i], "-q") == 0) {
                ui_flag = "--quick";
            } else if (strcmp(argv[i], "--profile") == 0 && i + 1 < argc) {
                prof_name = argv[++i];
            }
        }
        char *snap = sd_ipc_request(NULL, "{\"cmd\":\"snapshot\"}\n", true);
        if (!snap) {
            fprintf(stderr, "sounddeck: failed to start sounddeckd\n");
            sd_sb_free(&sb);
            return 1;
        }
        free(snap);
        if (prof_name) {
            sd_sb_append(&sb, "{\"cmd\":\"profile_load\",\"name\":");
            sd_sb_append_json_str(&sb, prof_name);
            sd_sb_append(&sb, "}\n");
            rc = send_and_print(sb.data, false);
            if (rc != 0) {
                sd_sb_free(&sb);
                return rc;
            }
        }
        pid_t pid = fork();
        if (pid == 0) {
            setsid();
            int devnull = open("/dev/null", O_RDWR);
            if (devnull >= 0) {
                dup2(devnull, STDIN_FILENO);
                dup2(devnull, STDOUT_FILENO);
                dup2(devnull, STDERR_FILENO);
                if (devnull > 2) close(devnull);
            }
            if (ui_flag) {
                execlp("sounddeck-ui", "sounddeck-ui", ui_flag, (char *)NULL);
            } else {
                execlp("sounddeck-ui", "sounddeck-ui", (char *)NULL);
            }
            _exit(127);
        }
        printf("OK: sounddeck started%s%s%s\n",
               ui_flag ? " (" : "", ui_flag ? ui_flag : "", ui_flag ? ")" : "");
        rc = (pid > 0) ? 0 : 1;
    } else if (strcmp(argv[1], "stop") == 0) {
        int qrc = system("sounddeck-ui --quit >/dev/null 2>&1 || true");
        (void)qrc;
        char *resp = sd_ipc_request(NULL, "{\"cmd\":\"shutdown\"}\n", false);
        if (resp) {
            free(resp);
            printf("OK: sounddeck UI & daemon stopped\n");
        } else {
            printf("OK: sounddeck UI stopped (daemon not running)\n");
        }
        rc = 0;
    } else if (strcmp(argv[1], "autostart") == 0 && argc >= 3) {
        if (strcmp(argv[2], "on") == 0 || strcmp(argv[2], "enable") == 0) {
            bool ok = sd_autostart_set(true, true);
            printf("%s: login autostart %s\n", ok ? "OK" : "ERR", ok ? "enabled" : "failed");
            rc = ok ? 0 : 1;
        } else if (strcmp(argv[2], "off") == 0 || strcmp(argv[2], "disable") == 0) {
            bool ok = sd_autostart_set(false, true);
            printf("%s: login autostart %s\n", ok ? "OK" : "ERR", ok ? "disabled" : "failed");
            rc = ok ? 0 : 1;
        } else if (strcmp(argv[2], "status") == 0) {
            printf("Login Autostart: %s\n", sd_autostart_is_enabled() ? "ON" : "OFF");
            rc = 0;
        } else {
            print_usage();
        }
    } else if (strcmp(argv[1], "prefs") == 0) {
        if (argc >= 5 && strcmp(argv[2], "set") == 0) {
            const char *k = argv[3];
            const char *v = argv[4];
            if (strcmp(k, "layout") == 0) {
                sd_sb_append(&sb, "{\"cmd\":\"set_prefs\",\"ui_layout\":");
                sd_sb_append_json_str(&sb, v);
                sd_sb_append(&sb, "}\n");
                rc = send_and_print(sb.data, false);
            } else if (strcmp(k, "style") == 0) {
                sd_sb_append(&sb, "{\"cmd\":\"set_prefs\",\"card_style\":");
                sd_sb_append_json_str(&sb, v);
                sd_sb_append(&sb, "}\n");
                rc = send_and_print(sb.data, false);
            } else if (strcmp(k, "ducking") == 0) {
                bool on = (strcmp(v, "on") == 0 || strcmp(v, "true") == 0 || strcmp(v, "1") == 0);
                sd_sb_appendf(&sb, "{\"cmd\":\"set_prefs\",\"prevent_ducking\":%s}\n", on ? "true" : "false");
                rc = send_and_print(sb.data, false);
            } else if (strcmp(k, "color") == 0 && argc >= 6) {
                sd_sb_append(&sb, "{\"cmd\":\"set_prefs\",\"color_device\":");
                sd_sb_append_json_str(&sb, v);
                sd_sb_append(&sb, ",\"color_value\":");
                sd_sb_append_json_str(&sb, argv[5]);
                sd_sb_append(&sb, "}\n");
                rc = send_and_print(sb.data, false);
            } else {
                print_usage();
            }
        } else {
            char *resp = sd_ipc_request(NULL, "{\"cmd\":\"snapshot\"}\n", true);
            if (resp) {
                SdJsonValue *r = sd_json_parse(resp);
                const SdJsonValue *cfg = sd_json_get(r, "config");
                printf("UI Layout:       %s\n", sd_json_get_str(cfg, "ui_layout", "list"));
                printf("Card Style:      %s\n", sd_json_get_str(cfg, "card_style", "tinted"));
                printf("Prevent Ducking: %s\n", sd_json_get_bool(cfg, "prevent_ducking", false) ? "ON" : "OFF");
                printf("Login Autostart: %s\n", sd_autostart_is_enabled() ? "ON" : "OFF");
                sd_json_free(r);
                free(resp);
                rc = 0;
            }
        }
    } else if (strcmp(argv[1], "logs") == 0) {
        char *resp = sd_ipc_request(NULL, "{\"cmd\":\"logs\"}\n", true);
        if (resp) {
            SdJsonValue *r = sd_json_parse(resp);
            const char *logs = sd_json_get_str(r, "logs", "");
            printf("%s", logs && logs[0] ? logs : "(no daemon logs recorded yet)\n");
            sd_json_free(r);
            free(resp);
            rc = 0;
        }
    } else if (strcmp(argv[1], "status") == 0) {
        rc = send_and_print("{\"cmd\":\"snapshot\"}\n", true);
    } else if (strcmp(argv[1], "vol") == 0 && argc >= 4) {
        double pct = strtod(argv[3], NULL);
        double scalar = (pct > 1.5) ? (pct / 100.0) : pct;
        sd_sb_append(&sb, "{\"cmd\":\"set_volume\",\"target\":");
        sd_sb_append_json_str(&sb, argv[2]);
        sd_sb_appendf(&sb, ",\"volume\":%.2f}\n", scalar);
        rc = send_and_print(sb.data, false);
    } else if (strcmp(argv[1], "mute") == 0 && argc >= 4) {
        bool muted = (strcmp(argv[3], "on") == 0 || strcmp(argv[3], "1") == 0 || strcmp(argv[3], "true") == 0);
        sd_sb_append(&sb, "{\"cmd\":\"set_mute\",\"target\":");
        sd_sb_append_json_str(&sb, argv[2]);
        sd_sb_appendf(&sb, ",\"muted\":%s}\n", muted ? "true" : "false");
        rc = send_and_print(sb.data, false);
    } else if (strcmp(argv[1], "route") == 0 && argc >= 4) {
        sd_sb_append(&sb, "{\"cmd\":\"move_stream\",\"stream\":");
        sd_sb_append_json_str(&sb, argv[2]);
        sd_sb_append(&sb, ",\"target_sink\":");
        sd_sb_append_json_str(&sb, argv[3]);
        sd_sb_append(&sb, "}\n");
        rc = send_and_print(sb.data, false);
    } else if (strcmp(argv[1], "default") == 0 && argc >= 3) {
        sd_sb_append(&sb, "{\"cmd\":\"set_default\",\"sink_name\":");
        sd_sb_append_json_str(&sb, argv[2]);
        sd_sb_append(&sb, "}\n");
        rc = send_and_print(sb.data, false);
    } else if (strcmp(argv[1], "multi") == 0 && argc >= 3) {
        if (strcmp(argv[2], "off") == 0) {
            rc = send_and_print("{\"cmd\":\"multi_disable\"}\n", false);
        } else {
            sd_sb_append(&sb, "{\"cmd\":\"multi_enable\",\"members\":[");
            for (int i = 2; i < argc; i++) {
                char copy[256];
                snprintf(copy, sizeof(copy), "%s", argv[i]);
                char *colon = strrchr(copy, ':');
                int ms = 0;
                if (colon) { *colon = '\0'; ms = atoi(colon + 1); }
                if (i > 2) sd_sb_append(&sb, ",");
                sd_sb_append(&sb, "{\"sink_name\":");
                sd_sb_append_json_str(&sb, copy);
                sd_sb_appendf(&sb, ",\"delay_ms\":%d}", ms);
            }
            sd_sb_append(&sb, "]}\n");
            rc = send_and_print(sb.data, false);
        }
    } else if (strcmp(argv[1], "profile") == 0 && argc >= 3) {
        if (strcmp(argv[2], "list") == 0) {
            char *resp = sd_ipc_request(NULL, "{\"cmd\":\"snapshot\"}\n", true);
            if (resp) {
                SdJsonValue *r = sd_json_parse(resp);
                const SdJsonValue *cfg = sd_json_get(r, "config");
                const SdJsonValue *profs = sd_json_get(cfg, "profiles");
                for (const SdJsonValue *p = profs ? profs->child : NULL; p; p = p->next) {
                    printf(" - %s (default=%s, multi=%s, bt_auto=%s)\n",
                           sd_json_get_str(p, "name", ""),
                           sd_json_get_str(p, "default_sink", ""),
                           sd_json_get_bool(p, "multi_output_enabled", false) ? "yes" : "no",
                           sd_json_get_str(p, "auto_apply_bt_device", "(none)"));
                }
                sd_json_free(r);
                free(resp);
                rc = 0;
            }
        } else if (strcmp(argv[2], "save") == 0 && argc >= 4) {
            sd_sb_append(&sb, "{\"cmd\":\"profile_save\",\"name\":");
            sd_sb_append_json_str(&sb, argv[3]);
            sd_sb_append(&sb, ",\"auto_apply_bt_device\":");
            sd_sb_append_json_str(&sb, argc >= 5 ? argv[4] : "");
            sd_sb_append(&sb, "}\n");
            rc = send_and_print(sb.data, false);
        } else if (strcmp(argv[2], "load") == 0 && argc >= 4) {
            sd_sb_append(&sb, "{\"cmd\":\"profile_load\",\"name\":");
            sd_sb_append_json_str(&sb, argv[3]);
            sd_sb_append(&sb, "}\n");
            rc = send_and_print(sb.data, false);
        } else if (strcmp(argv[2], "delete") == 0 && argc >= 4) {
            sd_sb_append(&sb, "{\"cmd\":\"profile_delete\",\"name\":");
            sd_sb_append_json_str(&sb, argv[3]);
            sd_sb_append(&sb, "}\n");
            rc = send_and_print(sb.data, false);
        } else {
            print_usage();
        }
    } else if (strcmp(argv[1], "priority") == 0 && argc >= 3) {
        if (strcmp(argv[2], "apply") == 0) {
            rc = send_and_print("{\"cmd\":\"priority_apply\"}\n", false);
        } else if (strcmp(argv[2], "set") == 0) {
            sd_sb_append(&sb, "{\"cmd\":\"priority_set\",\"priority_order\":[");
            for (int i = 3; i < argc; i++) {
                if (i > 3) sd_sb_append(&sb, ",");
                sd_sb_append_json_str(&sb, argv[i]);
            }
            sd_sb_append(&sb, "]}\n");
            rc = send_and_print(sb.data, false);
        } else {
            print_usage();
        }
    } else {
        print_usage();
    }

    sd_sb_free(&sb);
    return rc;
}
