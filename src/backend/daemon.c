/**
 * @file daemon.c
 * @brief Core orchestrator logic for SoundDeck daemon, CLI, and GTK3 UI.
 *
 * [WHY]
 * Implements deterministic JSON-RPC dispatch, Bluetooth connect scene
 * precedence over priority fallback, and leak-free teardown of virtual routes.
 */
#define _POSIX_C_SOURCE 200809L
#include "daemon.h"
#include "combine.h"
#include "profile_store.h"
#include "sd_json.h"
#include "sd_log.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void record_bt_sinks(const SdAudioSnapshot *snap, char out[][SD_MAX_NAME_LEN], int *out_count) {
    *out_count = 0;
    for (int i = 0; i < snap->device_count && *out_count < SD_MAX_DEVICES; i++) {
        const SdAudioDevice *d = &snap->devices[i];
        if (d->kind == SD_DEVICE_SINK && d->is_bluetooth && !d->is_virtual) {
            snprintf(out[(*out_count)++], SD_MAX_NAME_LEN, "%s", d->name);
        }
    }
}

static bool name_in_list(const char *name, const char list[][SD_MAX_NAME_LEN], int count) {
    for (int i = 0; i < count; i++) {
        if (strcmp(name, list[i]) == 0) return true;
    }
    return false;
}

static const SdAudioDevice *find_device_by_id_or_name(const SdAudioSnapshot *snap, int id, const char *name) {
    for (int i = 0; i < snap->device_count; i++) {
        const SdAudioDevice *d = &snap->devices[i];
        if (id > 0 && d->node_id == id) return d;
        if (name && name[0] && (strcmp(d->name, name) == 0 || strcmp(d->description, name) == 0)) return d;
    }
    return NULL;
}

static const SdAudioStream *find_stream_by_id_or_name(const SdAudioSnapshot *snap, int id, const char *name) {
    for (int i = 0; i < snap->stream_count; i++) {
        const SdAudioStream *s = &snap->streams[i];
        if (id > 0 && s->node_id == id) return s;
        if (name && name[0] && (strcmp(s->name, name) == 0 || strcmp(s->app_name, name) == 0)) return s;
    }
    return NULL;
}

bool sd_socket_default_path(char *out_path, size_t cap) {
    if (!out_path || cap == 0) return false;
    const char *rt = getenv("XDG_RUNTIME_DIR");
    if (rt && rt[0]) {
        snprintf(out_path, cap, "%s/%s", rt, SD_SOCKET_FILENAME);
        return true;
    }
    snprintf(out_path, cap, "/tmp/sounddeck-%d.sock", (int)getuid());
    return true;
}

bool sd_daemon_init(SdDaemonState *st, const SdCmdRunner *runner, const char *config_path_override) {
    if (!st || !runner) return false;
    memset(st, 0, sizeof(*st));
    st->runner = runner;
    st->next_route_id = 1;
    st->topology_seq = 1;
    if (config_path_override && config_path_override[0]) {
        snprintf(st->config_path, sizeof(st->config_path), "%s", config_path_override);
    } else {
        sd_profile_default_path(st->config_path, sizeof(st->config_path));
    }
    sd_profile_load(st->config_path, &st->config);
    if (st->config.prevent_ducking) {
        sd_pw_set_ducking(st->runner, true);
    }
    sd_daemon_refresh(st);
    record_bt_sinks(&st->snapshot, st->prev_bt_sinks, &st->prev_bt_count);
    return true;
}

void sd_daemon_cleanup(SdDaemonState *st) {
    if (!st || !st->runner) return;
    if (st->combine.active) {
        sd_combine_disable(st->runner, &st->combine);
    }
    for (int i = 0; i < st->loopback_count; i++) {
        sd_pw_remove_loopback(st->runner, &st->loopbacks[i]);
    }
    st->loopback_count = 0;
}

bool sd_daemon_refresh(SdDaemonState *st) {
    if (!st || !st->runner) return false;
    if (!sd_pw_fetch_snapshot(st->runner, &st->snapshot, &st->ports)) return false;
    st->snapshot.combine = st->combine;
    st->snapshot.loopback_count = st->loopback_count;
    for (int i = 0; i < st->loopback_count && i < SD_MAX_LOOPBACKS; i++) {
        st->snapshot.loopbacks[i] = st->loopbacks[i];
    }
    return true;
}

bool sd_daemon_apply_priority(SdDaemonState *st) {
    if (!st || st->combine.active) return false;
    for (int p = 0; p < st->config.priority_count; p++) {
        const char *target = st->config.priority_order[p];
        for (int i = 0; i < st->snapshot.device_count; i++) {
            const SdAudioDevice *d = &st->snapshot.devices[i];
            if (d->kind == SD_DEVICE_SINK && !d->is_virtual && strcmp(d->name, target) == 0) {
                if (d->is_default) return true;
                bool ok = sd_pw_set_default_node(st->runner, d->node_id);
                if (ok) sd_daemon_refresh(st);
                return ok;
            }
        }
    }
    return false;
}

static void move_all_playback_streams_to(SdDaemonState *st, const char *target_sink) {
    if (!st || !target_sink || !target_sink[0]) return;
    for (int i = 0; i < st->snapshot.stream_count; i++) {
        const SdAudioStream *s = &st->snapshot.streams[i];
        if (s->kind == SD_STREAM_PLAYBACK) {
            sd_pw_move_stream(st->runner, s, target_sink);
        }
    }
}

bool sd_daemon_apply_profile(SdDaemonState *st, const char *name) {
    if (!st || !name) return false;
    const SdRoutingProfile *rp = NULL;
    for (int i = 0; i < st->config.profile_count; i++) {
        if (strcmp(st->config.profiles[i].name, name) == 0) {
            rp = &st->config.profiles[i];
            break;
        }
    }
    if (!rp) return false;

    if (rp->multi_output_enabled && rp->member_count >= SD_MIN_COMBINE_TARGETS) {
        SdCombineMember valid[SD_MAX_COMBINE_MEMBERS];
        int vc = 0;
        for (int i = 0; i < rp->member_count; i++) {
            const SdAudioDevice *d = find_device_by_id_or_name(&st->snapshot, -1, rp->members[i].sink_name);
            if (d && d->kind == SD_DEVICE_SINK) {
                valid[vc++] = rp->members[i];
            }
        }
        if (vc >= SD_MIN_COMBINE_TARGETS) {
            bool ok = sd_combine_enable(st->runner, valid, vc, st->snapshot.default_sink_name, &st->combine);
            if (ok) move_all_playback_streams_to(st, SD_COMBINE_SINK_NAME);
            sd_daemon_refresh(st);
            return ok;
        }
        return false;
    }

    if (st->combine.active) {
        char restore[SD_MAX_NAME_LEN];
        snprintf(restore, sizeof(restore), "%s", st->combine.previous_default_sink);
        sd_combine_disable(st->runner, &st->combine);
        if (restore[0]) move_all_playback_streams_to(st, restore);
    }
    if (rp->default_sink[0]) {
        const SdAudioDevice *d = find_device_by_id_or_name(&st->snapshot, -1, rp->default_sink);
        if (d && d->kind == SD_DEVICE_SINK) {
            sd_pw_set_default_node(st->runner, d->node_id);
            sd_daemon_refresh(st);
            return true;
        }
    }
    return true;
}

bool sd_daemon_on_topology_event(SdDaemonState *st) {
    if (!sd_daemon_refresh(st)) return false;
    st->topology_seq++;

    char cur_bt[SD_MAX_DEVICES][SD_MAX_NAME_LEN];
    int cur_bt_count = 0;
    record_bt_sinks(&st->snapshot, cur_bt, &cur_bt_count);

    /* 1. Check newly connected Bluetooth devices for auto-apply profile match */
    bool applied_profile = false;
    for (int i = 0; i < cur_bt_count; i++) {
        if (!name_in_list(cur_bt[i], (const char (*)[SD_MAX_NAME_LEN])st->prev_bt_sinks, st->prev_bt_count)) {
            for (int p = 0; p < st->config.profile_count; p++) {
                const SdRoutingProfile *rp = &st->config.profiles[p];
                if (rp->auto_apply_bt_device[0] &&
                    strcmp(rp->auto_apply_bt_device, cur_bt[i]) == 0) {
                    applied_profile = sd_daemon_apply_profile(st, rp->name);
                    break;
                }
            }
        }
        if (applied_profile) break;
    }

    /* 2. Otherwise fall back to ranked speaker priority order */
    if (!applied_profile && !st->combine.active) {
        sd_daemon_apply_priority(st);
    }

    st->prev_bt_count = cur_bt_count;
    for (int i = 0; i < cur_bt_count; i++) {
        memcpy(st->prev_bt_sinks[i], cur_bt[i], SD_MAX_NAME_LEN);
    }
    return true;
}

static void serialize_state(const SdDaemonState *st, SdStrBuf *sb) {
    sd_sb_appendf(sb, "{\"ok\":true,\"seq\":%llu,\"snapshot\":{\"default_sink\":",
                  (unsigned long long)st->topology_seq);
    sd_sb_append_json_str(sb, st->snapshot.default_sink_name);
    sd_sb_append(sb, ",\"default_source\":");
    sd_sb_append_json_str(sb, st->snapshot.default_source_name);
    sd_sb_append(sb, ",\"devices\":[");
    for (int i = 0; i < st->snapshot.device_count; i++) {
        const SdAudioDevice *d = &st->snapshot.devices[i];
        if (i > 0) sd_sb_append(sb, ",");
        sd_sb_appendf(sb, "{\"node_id\":%d,\"serial\":%d,\"kind\":%d,\"name\":",
                      d->node_id, d->serial, (int)d->kind);
        sd_sb_append_json_str(sb, d->name);
        sd_sb_append(sb, ",\"description\":");
        sd_sb_append_json_str(sb, d->description);
        sd_sb_appendf(sb, ",\"is_bluetooth\":%s,\"is_default\":%s,\"is_virtual\":%s,\"volume\":%.2f,\"muted\":%s}",
                      d->is_bluetooth ? "true" : "false",
                      d->is_default ? "true" : "false",
                      d->is_virtual ? "true" : "false",
                      d->volume,
                      d->muted ? "true" : "false");
    }
    sd_sb_append(sb, "],\"streams\":[");
    for (int i = 0; i < st->snapshot.stream_count; i++) {
        const SdAudioStream *s = &st->snapshot.streams[i];
        if (i > 0) sd_sb_append(sb, ",");
        sd_sb_appendf(sb, "{\"node_id\":%d,\"serial\":%d,\"kind\":%d,\"name\":",
                      s->node_id, s->serial, (int)s->kind);
        sd_sb_append_json_str(sb, s->name);
        sd_sb_append(sb, ",\"app_name\":");
        sd_sb_append_json_str(sb, s->app_name);
        sd_sb_append(sb, ",\"media_name\":");
        sd_sb_append_json_str(sb, s->media_name);
        sd_sb_appendf(sb, ",\"target_node_id\":%d,\"target_sink_name\":", s->target_node_id);
        sd_sb_append_json_str(sb, s->target_sink_name);
        sd_sb_appendf(sb, ",\"volume\":%.2f,\"muted\":%s}", s->volume, s->muted ? "true" : "false");
    }
    sd_sb_appendf(sb, "],\"combine\":{\"active\":%s,\"members\":[", st->combine.active ? "true" : "false");
    for (int i = 0; i < st->combine.member_count; i++) {
        if (i > 0) sd_sb_append(sb, ",");
        sd_sb_append(sb, "{\"sink_name\":");
        sd_sb_append_json_str(sb, st->combine.members[i].sink_name);
        sd_sb_appendf(sb, ",\"delay_ms\":%d}", st->combine.members[i].delay_ms);
    }
    sd_sb_append(sb, "]},\"loopbacks\":[");
    for (int i = 0; i < st->loopback_count; i++) {
        const SdLoopbackRoute *lr = &st->loopbacks[i];
        if (i > 0) sd_sb_append(sb, ",");
        sd_sb_appendf(sb, "{\"route_id\":%d,\"source_node_id\":%d,\"source_name\":",
                      lr->route_id, lr->source_node_id);
        sd_sb_append_json_str(sb, lr->source_name);
        sd_sb_append(sb, ",\"target_sink_name\":");
        sd_sb_append_json_str(sb, lr->target_sink_name);
        sd_sb_append(sb, "}");
    }
    sd_sb_append(sb, "]},\"config\":{\"ui_layout\":");
    sd_sb_append_json_str(sb, st->config.ui_layout[0] ? st->config.ui_layout : "list");
    sd_sb_append(sb, ",\"card_style\":");
    sd_sb_append_json_str(sb, st->config.card_style[0] ? st->config.card_style : "tinted");
    sd_sb_appendf(sb, ",\"prevent_ducking\":%s,\"device_colors\":[",
                  st->config.prevent_ducking ? "true" : "false");
    for (int i = 0; i < st->config.color_count; i++) {
        if (i > 0) sd_sb_append(sb, ",");
        sd_sb_append(sb, "{\"device_name\":");
        sd_sb_append_json_str(sb, st->config.device_colors[i].device_name);
        sd_sb_append(sb, ",\"color\":");
        sd_sb_append_json_str(sb, st->config.device_colors[i].color);
        sd_sb_append(sb, "}");
    }
    sd_sb_append(sb, "],\"priority_order\":[");
    for (int i = 0; i < st->config.priority_count; i++) {
        if (i > 0) sd_sb_append(sb, ",");
        sd_sb_append_json_str(sb, st->config.priority_order[i]);
    }
    sd_sb_append(sb, "],\"profiles\":[");
    for (int i = 0; i < st->config.profile_count; i++) {
        const SdRoutingProfile *rp = &st->config.profiles[i];
        if (i > 0) sd_sb_append(sb, ",");
        sd_sb_append(sb, "{\"name\":");
        sd_sb_append_json_str(sb, rp->name);
        sd_sb_append(sb, ",\"default_sink\":");
        sd_sb_append_json_str(sb, rp->default_sink);
        sd_sb_append(sb, ",\"auto_apply_bt_device\":");
        sd_sb_append_json_str(sb, rp->auto_apply_bt_device);
        sd_sb_appendf(sb, ",\"multi_output_enabled\":%s,\"member_count\":%d}",
                      rp->multi_output_enabled ? "true" : "false", rp->member_count);
    }
    sd_sb_append(sb, "]}}\n");
}

static void update_cached_volume(SdAudioSnapshot *snap, int node_id, double vol) {
    double clamped = sd_clamp_volume(vol);
    for (int i = 0; i < snap->device_count; i++) {
        if (snap->devices[i].node_id == node_id) { snap->devices[i].volume = clamped; return; }
    }
    for (int i = 0; i < snap->stream_count; i++) {
        if (snap->streams[i].node_id == node_id) { snap->streams[i].volume = clamped; return; }
    }
}

static void update_cached_mute(SdAudioSnapshot *snap, int node_id, bool muted) {
    for (int i = 0; i < snap->device_count; i++) {
        if (snap->devices[i].node_id == node_id) { snap->devices[i].muted = muted; return; }
    }
    for (int i = 0; i < snap->stream_count; i++) {
        if (snap->streams[i].node_id == node_id) { snap->streams[i].muted = muted; return; }
    }
}

static char *resp_simple(bool ok, const char *msg) {
    SdStrBuf sb;
    sd_sb_init(&sb);
    sd_sb_appendf(&sb, "{\"ok\":%s,\"message\":", ok ? "true" : "false");
    sd_sb_append_json_str(&sb, msg ? msg : "");
    sd_sb_append(&sb, "}\n");
    return sb.data;
}

char *sd_daemon_handle_json(SdDaemonState *st, const char *req_json) {
    if (!st || !req_json) return resp_simple(false, "invalid request");
    SdJsonValue *req = sd_json_parse(req_json);
    if (!req || req->type != SD_JSON_OBJECT) {
        sd_json_free(req);
        return resp_simple(false, "malformed json");
    }

    const char *cmd = sd_json_get_str(req, "cmd", "");
    char *reply = NULL;

    if (strcmp(cmd, "ping") == 0) {
        reply = resp_simple(true, "pong");
    } else if (strcmp(cmd, "seq") == 0) {
        SdStrBuf sb;
        sd_sb_init(&sb);
        sd_sb_appendf(&sb, "{\"ok\":true,\"seq\":%llu}\n", (unsigned long long)st->topology_seq);
        reply = sb.data;
    } else if (strcmp(cmd, "snapshot") == 0) {
        sd_daemon_refresh(st);
        SdStrBuf sb;
        sd_sb_init(&sb);
        serialize_state(st, &sb);
        reply = sb.data;
    } else if (strcmp(cmd, "set_volume") == 0) {
        int node_id = sd_json_get_int(req, "node_id", -1);
        const char *target = sd_json_get_str(req, "target", "");
        if (node_id <= 0 && target[0]) {
            const SdAudioDevice *d = find_device_by_id_or_name(&st->snapshot, -1, target);
            if (d) node_id = d->node_id;
            else {
                const SdAudioStream *s = find_stream_by_id_or_name(&st->snapshot, -1, target);
                if (s) node_id = s->node_id;
            }
        }
        double vol = sd_json_get_num(req, "volume", 1.0);
        bool ok = sd_pw_set_volume(st->runner, node_id, vol);
        if (ok) update_cached_volume(&st->snapshot, node_id, vol);
        reply = resp_simple(ok, ok ? "volume updated" : "target not found");
    } else if (strcmp(cmd, "set_mute") == 0) {
        int node_id = sd_json_get_int(req, "node_id", -1);
        const char *target = sd_json_get_str(req, "target", "");
        if (node_id <= 0 && target[0]) {
            const SdAudioDevice *d = find_device_by_id_or_name(&st->snapshot, -1, target);
            if (d) node_id = d->node_id;
            else {
                const SdAudioStream *s = find_stream_by_id_or_name(&st->snapshot, -1, target);
                if (s) node_id = s->node_id;
            }
        }
        bool muted = sd_json_get_bool(req, "muted", false);
        bool ok = sd_pw_set_mute(st->runner, node_id, muted);
        if (ok) { update_cached_mute(&st->snapshot, node_id, muted); st->topology_seq++; }
        reply = resp_simple(ok, ok ? "mute updated" : "target not found");
    } else if (strcmp(cmd, "set_prefs") == 0) {
        const char *layout = sd_json_get_str(req, "ui_layout", "");
        if (layout[0] && (strcmp(layout, "list") == 0 || strcmp(layout, "grid") == 0)) {
            snprintf(st->config.ui_layout, sizeof(st->config.ui_layout), "%s", layout);
        }
        const char *cstyle = sd_json_get_str(req, "card_style", "");
        if (cstyle[0] && (strcmp(cstyle, "tinted") == 0 || strcmp(cstyle, "accent") == 0)) {
            snprintf(st->config.card_style, sizeof(st->config.card_style), "%s", cstyle);
        }
        const char *cdev = sd_json_get_str(req, "color_device", "");
        const char *cval = sd_json_get_str(req, "color_value", "");
        if (cdev[0] && cval[0]) {
            int slot = -1;
            for (int i = 0; i < st->config.color_count; i++) {
                if (strcmp(st->config.device_colors[i].device_name, cdev) == 0) { slot = i; break; }
            }
            if (slot < 0 && st->config.color_count < SD_MAX_DEVICES) slot = st->config.color_count++;
            if (slot >= 0) {
                snprintf(st->config.device_colors[slot].device_name, SD_MAX_NAME_LEN, "%s", cdev);
                snprintf(st->config.device_colors[slot].color, 24, "%s", cval);
            }
        }
        const SdJsonValue *duck = sd_json_get(req, "prevent_ducking");
        if (duck && duck->type == SD_JSON_BOOL) {
            st->config.prevent_ducking = duck->bool_val;
            sd_pw_set_ducking(st->runner, st->config.prevent_ducking);
        }
        bool ok = sd_profile_save(st->config_path, &st->config);
        if (ok) st->topology_seq++;
        reply = resp_simple(ok, ok ? "preferences saved" : "failed to save preferences");
    } else if (strcmp(cmd, "set_default") == 0) {
        const char *sink_name = sd_json_get_str(req, "sink_name", "");
        const SdAudioDevice *d = find_device_by_id_or_name(&st->snapshot, sd_json_get_int(req, "node_id", -1), sink_name);
        bool ok = d && sd_pw_set_default_node(st->runner, d->node_id);
        if (ok) { st->topology_seq++; sd_daemon_refresh(st); }
        reply = resp_simple(ok, ok ? "default updated" : "sink not found");
    } else if (strcmp(cmd, "move_stream") == 0) {
        int nid = sd_json_get_int(req, "node_id", -1);
        const char *sname = sd_json_get_str(req, "stream", "");
        const char *target = sd_json_get_str(req, "target_sink", "");
        const SdAudioStream *s = find_stream_by_id_or_name(&st->snapshot, nid, sname);
        bool ok = s && sd_pw_move_stream(st->runner, s, target);
        if (ok) { st->topology_seq++; sd_daemon_refresh(st); }
        reply = resp_simple(ok, ok ? "stream routed" : "stream move failed");
    } else if (strcmp(cmd, "loopback_add") == 0) {
        bool is_stream = sd_json_get_bool(req, "is_stream", false);
        int nid = sd_json_get_int(req, "node_id", -1);
        const char *src_name = sd_json_get_str(req, "source_name", "");
        const char *dst_sink = sd_json_get_str(req, "target_sink", "");
        if (st->loopback_count >= SD_MAX_LOOPBACKS) {
            reply = resp_simple(false, "max loopbacks reached");
        } else {
            SdLoopbackRoute route;
            bool ok = sd_pw_add_loopback(st->runner, &st->snapshot, &st->ports, is_stream, nid, src_name, dst_sink, &route);
            if (ok) {
                route.route_id = st->next_route_id++;
                st->loopbacks[st->loopback_count++] = route;
            }
            reply = resp_simple(ok, ok ? "loopback added" : "loopback failed");
        }
    } else if (strcmp(cmd, "loopback_remove") == 0) {
        int rid = sd_json_get_int(req, "route_id", -1);
        int nid = sd_json_get_int(req, "source_node_id", -1);
        bool found = false;
        for (int i = 0; i < st->loopback_count; i++) {
            if ((rid > 0 && st->loopbacks[i].route_id == rid) ||
                (nid > 0 && st->loopbacks[i].source_node_id == nid)) {
                sd_pw_remove_loopback(st->runner, &st->loopbacks[i]);
                for (int j = i; j + 1 < st->loopback_count; j++) st->loopbacks[j] = st->loopbacks[j + 1];
                st->loopback_count--;
                found = true;
                break;
            }
        }
        reply = resp_simple(found, found ? "loopback removed" : "loopback not found");
    } else if (strcmp(cmd, "multi_enable") == 0) {
        const SdJsonValue *mems = sd_json_get(req, "members");
        SdCombineMember parsed[SD_MAX_COMBINE_MEMBERS];
        int mc = 0;
        if (mems && mems->type == SD_JSON_ARRAY) {
            for (const SdJsonValue *m = mems->child; m && mc < SD_MAX_COMBINE_MEMBERS; m = m->next) {
                const char *sn = sd_json_get_str(m, "sink_name", "");
                if (!sn[0]) continue;
                snprintf(parsed[mc].sink_name, sizeof(parsed[mc].sink_name), "%s", sn);
                parsed[mc].delay_ms = sd_clamp_delay_ms(sd_json_get_int(m, "delay_ms", 0));
                parsed[mc].loopback_pid = 0;
                mc++;
            }
        }
        char prev_default[SD_MAX_NAME_LEN];
        if (st->combine.active && st->combine.previous_default_sink[0]) {
            snprintf(prev_default, sizeof(prev_default), "%s", st->combine.previous_default_sink);
        } else {
            snprintf(prev_default, sizeof(prev_default), "%s", st->snapshot.default_sink_name);
        }
        bool ok = sd_combine_enable(st->runner, parsed, mc, prev_default, &st->combine);
        sd_log_write(ok ? SD_LOG_INFO : SD_LOG_ERROR, "daemon",
                     "multi_enable members=%d ok=%d", mc, ok ? 1 : 0);
        if (ok) {
            move_all_playback_streams_to(st, SD_COMBINE_SINK_NAME);
            st->topology_seq++;
            sd_daemon_refresh(st);
        }
        reply = resp_simple(ok, ok ? "multi-output enabled" : "select at least 2 outputs");
    } else if (strcmp(cmd, "multi_update_delay") == 0) {
        const char *sn = sd_json_get_str(req, "sink_name", "");
        int ms = sd_json_get_int(req, "delay_ms", 0);
        bool ok = sd_combine_update_delay(st->runner, &st->combine, sn, ms);
        sd_log_write(ok ? SD_LOG_INFO : SD_LOG_WARN, "daemon",
                     "multi_update_delay sink=%s ms=%d ok=%d", sn, ms, ok ? 1 : 0);
        if (ok) st->topology_seq++;
        reply = resp_simple(ok, ok ? "delay updated" : "delay update failed");
    } else if (strcmp(cmd, "multi_disable") == 0) {
        char restore[SD_MAX_NAME_LEN];
        snprintf(restore, sizeof(restore), "%s", st->combine.previous_default_sink);
        bool ok = sd_combine_disable(st->runner, &st->combine);
        sd_log_write(SD_LOG_INFO, "daemon", "multi_disable ok=%d restore=%s", ok ? 1 : 0, restore);
        if (ok) {
            if (restore[0]) move_all_playback_streams_to(st, restore);
            st->topology_seq++;
            sd_daemon_refresh(st);
        }
        reply = resp_simple(ok, "multi-output disabled");
    } else if (strcmp(cmd, "priority_set") == 0) {
        const SdJsonValue *arr = sd_json_get(req, "priority_order");
        st->config.priority_count = 0;
        if (arr && arr->type == SD_JSON_ARRAY) {
            for (const SdJsonValue *it = arr->child; it && st->config.priority_count < SD_MAX_DEVICES; it = it->next) {
                if (it->type == SD_JSON_STRING && it->str_val && it->str_val[0]) {
                    snprintf(st->config.priority_order[st->config.priority_count++], SD_MAX_NAME_LEN, "%s", it->str_val);
                }
            }
        }
        bool ok = sd_profile_save(st->config_path, &st->config);
        reply = resp_simple(ok, ok ? "priority saved" : "failed to save priority");
    } else if (strcmp(cmd, "priority_apply") == 0) {
        sd_daemon_refresh(st);
        bool ok = sd_daemon_apply_priority(st);
        reply = resp_simple(ok, ok ? "priority applied" : "no matching priority sink");
    } else if (strcmp(cmd, "profile_save") == 0) {
        const char *pname = sd_json_get_str(req, "name", "");
        const char *bt_dev = sd_json_get_str(req, "auto_apply_bt_device", "");
        if (!pname[0]) {
            reply = resp_simple(false, "profile name required");
        } else {
            sd_daemon_refresh(st);
            int slot = -1;
            for (int i = 0; i < st->config.profile_count; i++) {
                if (strcmp(st->config.profiles[i].name, pname) == 0) { slot = i; break; }
            }
            if (slot < 0 && st->config.profile_count < SD_MAX_PROFILES) slot = st->config.profile_count++;
            if (slot < 0) {
                reply = resp_simple(false, "profile limit reached");
            } else {
                SdRoutingProfile *rp = &st->config.profiles[slot];
                memset(rp, 0, sizeof(*rp));
                snprintf(rp->name, sizeof(rp->name), "%s", pname);
                snprintf(rp->default_sink, sizeof(rp->default_sink), "%s",
                         st->combine.active && st->combine.previous_default_sink[0]
                             ? st->combine.previous_default_sink
                             : st->snapshot.default_sink_name);
                snprintf(rp->auto_apply_bt_device, sizeof(rp->auto_apply_bt_device), "%s", bt_dev);
                rp->multi_output_enabled = st->combine.active;
                rp->member_count = st->combine.member_count;
                for (int i = 0; i < st->combine.member_count; i++) {
                    rp->members[i] = st->combine.members[i];
                    rp->members[i].loopback_pid = 0;
                }
                bool ok = sd_profile_save(st->config_path, &st->config);
                reply = resp_simple(ok, ok ? "profile saved" : "save failed");
            }
        }
    } else if (strcmp(cmd, "profile_load") == 0) {
        const char *pname = sd_json_get_str(req, "name", "");
        sd_daemon_refresh(st);
        bool ok = sd_daemon_apply_profile(st, pname);
        reply = resp_simple(ok, ok ? "profile applied" : "profile apply failed");
    } else if (strcmp(cmd, "profile_delete") == 0) {
        const char *pname = sd_json_get_str(req, "name", "");
        bool found = false;
        for (int i = 0; i < st->config.profile_count; i++) {
            if (strcmp(st->config.profiles[i].name, pname) == 0) {
                for (int j = i; j + 1 < st->config.profile_count; j++) st->config.profiles[j] = st->config.profiles[j + 1];
                st->config.profile_count--;
                found = true;
                break;
            }
        }
        bool ok = found && sd_profile_save(st->config_path, &st->config);
        reply = resp_simple(ok, ok ? "profile deleted" : "profile not found");
    } else if (strcmp(cmd, "logs") == 0) {
        char *logs = sd_log_dump_alloc();
        SdStrBuf sb;
        sd_sb_init(&sb);
        sd_sb_append(&sb, "{\"ok\":true,\"logs\":");
        sd_sb_append_json_str(&sb, logs ? logs : "");
        sd_sb_append(&sb, "}\n");
        free(logs);
        reply = sb.data;
    } else if (strcmp(cmd, "shutdown") == 0) {
        st->should_exit = true;
        reply = resp_simple(true, "shutting down");
    } else {
        reply = resp_simple(false, "unknown command");
    }

    sd_json_free(req);
    return reply;
}
