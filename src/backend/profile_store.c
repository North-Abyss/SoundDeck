/**
 * @file profile_store.c
 * @brief Atomic XDG config loader and writer for SoundDeck profiles.json.
 *
 * [WHY]
 * Isolates file I/O and schema defaults from daemon orchestration logic.
 */
#define _POSIX_C_SOURCE 200809L
#include "profile_store.h"
#include "sd_json.h"

#include <errno.h>
#include <libgen.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static void ensure_dir_recursive(const char *dir) {
    char tmp[1024];
    snprintf(tmp, sizeof(tmp), "%s", dir);
    for (char *p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = '\0';
            mkdir(tmp, 0755);
            *p = '/';
        }
    }
    mkdir(tmp, 0755);
}

bool sd_profile_default_path(char *out_path, size_t cap) {
    if (!out_path || cap == 0) return false;
    const char *xdg = getenv("XDG_CONFIG_HOME");
    const char *home = getenv("HOME");
    if (xdg && xdg[0]) {
        snprintf(out_path, cap, "%s/%s/%s", xdg, SD_CONFIG_APP_DIR, SD_PROFILES_FILENAME);
        return true;
    }
    if (home && home[0]) {
        snprintf(out_path, cap, "%s/.config/%s/%s", home, SD_CONFIG_APP_DIR, SD_PROFILES_FILENAME);
        return true;
    }
    return false;
}

void sd_profile_config_init(SdProfileConfig *cfg) {
    if (!cfg) return;
    memset(cfg, 0, sizeof(*cfg));
    cfg->schema_version = SD_PROFILE_SCHEMA_VER;
    snprintf(cfg->ui_layout, sizeof(cfg->ui_layout), "%s", "list");
    snprintf(cfg->card_style, sizeof(cfg->card_style), "%s", "tinted");
    cfg->prevent_ducking = false;
}

bool sd_profile_load(const char *path, SdProfileConfig *out_cfg) {
    if (!out_cfg) return false;
    sd_profile_config_init(out_cfg);
    if (!path || !path[0]) return false;

    FILE *f = fopen(path, "rb");
    if (!f) return true; /* Missing file returns clean empty defaults */

    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz <= 0 || sz > 1024 * 1024) {
        fclose(f);
        return true;
    }
    char *buf = malloc((size_t)sz + 1);
    if (!buf) {
        fclose(f);
        return false;
    }
    size_t n = fread(buf, 1, (size_t)sz, f);
    buf[n] = '\0';
    fclose(f);

    SdJsonValue *root = sd_json_parse(buf);
    free(buf);
    if (!root || root->type != SD_JSON_OBJECT) {
        sd_json_free(root);
        return true; /* Corrupt JSON falls back safely to defaults */
    }

    out_cfg->schema_version = sd_json_get_int(root, "schema_version", SD_PROFILE_SCHEMA_VER);
    snprintf(out_cfg->ui_layout, sizeof(out_cfg->ui_layout), "%s",
             sd_json_get_str(root, "ui_layout", "list"));
    snprintf(out_cfg->card_style, sizeof(out_cfg->card_style), "%s",
             sd_json_get_str(root, "card_style", "tinted"));
    out_cfg->prevent_ducking = sd_json_get_bool(root, "prevent_ducking", false);

    const SdJsonValue *dcols = sd_json_get(root, "device_colors");
    if (dcols && dcols->type == SD_JSON_ARRAY) {
        for (const SdJsonValue *dc = dcols->child; dc && out_cfg->color_count < SD_MAX_DEVICES; dc = dc->next) {
            const char *dn = sd_json_get_str(dc, "device_name", "");
            const char *cl = sd_json_get_str(dc, "color", "auto");
            if (dn[0] && cl[0]) {
                SdDeviceColor *dst = &out_cfg->device_colors[out_cfg->color_count++];
                snprintf(dst->device_name, sizeof(dst->device_name), "%s", dn);
                snprintf(dst->color, sizeof(dst->color), "%s", cl);
            }
        }
    }

    const SdJsonValue *prio = sd_json_get(root, "priority_order");
    if (prio && prio->type == SD_JSON_ARRAY) {
        for (const SdJsonValue *it = prio->child; it && out_cfg->priority_count < SD_MAX_DEVICES; it = it->next) {
            if (it->type == SD_JSON_STRING && it->str_val && it->str_val[0]) {
                snprintf(out_cfg->priority_order[out_cfg->priority_count++], SD_MAX_NAME_LEN, "%s", it->str_val);
            }
        }
    }

    const SdJsonValue *profs = sd_json_get(root, "profiles");
    if (profs && profs->type == SD_JSON_ARRAY) {
        for (const SdJsonValue *p = profs->child; p && out_cfg->profile_count < SD_MAX_PROFILES; p = p->next) {
            if (p->type != SD_JSON_OBJECT) continue;
            const char *pname = sd_json_get_str(p, "name", "");
            if (!pname[0]) continue;
            SdRoutingProfile *rp = &out_cfg->profiles[out_cfg->profile_count++];
            snprintf(rp->name, sizeof(rp->name), "%s", pname);
            snprintf(rp->default_sink, sizeof(rp->default_sink), "%s", sd_json_get_str(p, "default_sink", ""));
            snprintf(rp->auto_apply_bt_device, sizeof(rp->auto_apply_bt_device), "%s",
                     sd_json_get_str(p, "auto_apply_bt_device", ""));
            rp->multi_output_enabled = sd_json_get_bool(p, "multi_output_enabled", false);

            const SdJsonValue *mems = sd_json_get(p, "members");
            if (mems && mems->type == SD_JSON_ARRAY) {
                for (const SdJsonValue *m = mems->child; m && rp->member_count < SD_MAX_COMBINE_MEMBERS; m = m->next) {
                    const char *sn = sd_json_get_str(m, "sink_name", "");
                    if (!sn[0]) continue;
                    SdCombineMember *cm = &rp->members[rp->member_count++];
                    snprintf(cm->sink_name, sizeof(cm->sink_name), "%s", sn);
                    cm->delay_ms = sd_clamp_delay_ms(sd_json_get_int(m, "delay_ms", 0));
                }
            }
        }
    }

    sd_json_free(root);
    return true;
}

bool sd_profile_save(const char *path, const SdProfileConfig *cfg) {
    if (!path || !path[0] || !cfg) return false;

    char *path_copy = strdup(path);
    if (!path_copy) return false;
    ensure_dir_recursive(dirname(path_copy));
    free(path_copy);

    SdStrBuf sb;
    sd_sb_init(&sb);
    sd_sb_appendf(&sb, "{\n  \"schema_version\": %d,\n  \"ui_layout\": ", cfg->schema_version);
    sd_sb_append_json_str(&sb, cfg->ui_layout[0] ? cfg->ui_layout : "list");
    sd_sb_append(&sb, ",\n  \"card_style\": ");
    sd_sb_append_json_str(&sb, cfg->card_style[0] ? cfg->card_style : "tinted");
    sd_sb_appendf(&sb, ",\n  \"prevent_ducking\": %s,\n  \"device_colors\": [",
                  cfg->prevent_ducking ? "true" : "false");
    for (int i = 0; i < cfg->color_count; i++) {
        if (i > 0) sd_sb_append(&sb, ", ");
        sd_sb_append(&sb, "{\"device_name\": ");
        sd_sb_append_json_str(&sb, cfg->device_colors[i].device_name);
        sd_sb_append(&sb, ", \"color\": ");
        sd_sb_append_json_str(&sb, cfg->device_colors[i].color);
        sd_sb_append(&sb, "}");
    }
    sd_sb_append(&sb, "],\n  \"priority_order\": [");
    for (int i = 0; i < cfg->priority_count; i++) {
        if (i > 0) sd_sb_append(&sb, ", ");
        sd_sb_append_json_str(&sb, cfg->priority_order[i]);
    }
    sd_sb_append(&sb, "],\n  \"profiles\": [\n");
    for (int i = 0; i < cfg->profile_count; i++) {
        const SdRoutingProfile *rp = &cfg->profiles[i];
        if (i > 0) sd_sb_append(&sb, ",\n");
        sd_sb_append(&sb, "    {\"name\": ");
        sd_sb_append_json_str(&sb, rp->name);
        sd_sb_append(&sb, ", \"default_sink\": ");
        sd_sb_append_json_str(&sb, rp->default_sink);
        sd_sb_append(&sb, ", \"auto_apply_bt_device\": ");
        sd_sb_append_json_str(&sb, rp->auto_apply_bt_device);
        sd_sb_appendf(&sb, ", \"multi_output_enabled\": %s, \"members\": [",
                      rp->multi_output_enabled ? "true" : "false");
        for (int j = 0; j < rp->member_count; j++) {
            if (j > 0) sd_sb_append(&sb, ", ");
            sd_sb_append(&sb, "{\"sink_name\": ");
            sd_sb_append_json_str(&sb, rp->members[j].sink_name);
            sd_sb_appendf(&sb, ", \"delay_ms\": %d}", sd_clamp_delay_ms(rp->members[j].delay_ms));
        }
        sd_sb_append(&sb, "]}");
    }
    sd_sb_append(&sb, "\n  ]\n}\n");

    char tmp_path[1088];
    snprintf(tmp_path, sizeof(tmp_path), "%s.tmp.%d", path, (int)getpid());
    FILE *f = fopen(tmp_path, "wb");
    if (!f) {
        sd_sb_free(&sb);
        return false;
    }
    size_t expected = sb.len;
    size_t written = fwrite(sb.data, 1, expected, f);
    fflush(f);
    fsync(fileno(f));
    fclose(f);
    sd_sb_free(&sb);

    if (written != expected) {
        unlink(tmp_path);
        return false;
    }
    if (rename(tmp_path, path) != 0) {
        unlink(tmp_path);
        return false;
    }
    return true;
}
