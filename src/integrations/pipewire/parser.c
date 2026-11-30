/**
 * @file parser.c
 * @brief PipeWire pw-dump + pactl -f json snapshot parser.
 *
 * [WHY]
 * Translates raw PipeWire 1.6.2 graph objects and PulseAudio compatibility
 * volumes into pure SoundDeck DTOs while filtering WirePlumber internal nodes.
 */
#define _POSIX_C_SOURCE 200809L
#include "parser.h"
#include "sd_json.h"

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void safe_copy(char *dst, size_t cap, const char *src) {
    if (!dst || cap == 0) return;
    if (!src) { dst[0] = '\0'; return; }
    snprintf(dst, cap, "%s", src);
}

static bool ends_with(const char *s, const char *suffix) {
    if (!s || !suffix) return false;
    size_t sl = strlen(s), xl = strlen(suffix);
    return sl >= xl && strcmp(s + (sl - xl), suffix) == 0;
}

static bool starts_with(const char *s, const char *prefix) {
    if (!s || !prefix) return false;
    return strncmp(s, prefix, strlen(prefix)) == 0;
}

static bool detect_bluetooth(const char *api, const char *node_name) {
    if (api && strcmp(api, SD_BLUEZ_API_NAME) == 0) return true;
    if (starts_with(node_name, SD_BLUEZ_OUTPUT_PREFIX)) return true;
    if (starts_with(node_name, SD_BLUEZ_INPUT_PREFIX)) return true;
    return false;
}

static void extract_pw_props_volume(const SdJsonValue *info, double *out_vol, bool *out_muted) {
    *out_vol = 1.0;
    *out_muted = false;
    const SdJsonValue *params = sd_json_get(info, "params");
    const SdJsonValue *props_arr = sd_json_get(params, "Props");
    size_t len = sd_json_array_len(props_arr);
    for (size_t i = 0; i < len; i++) {
        const SdJsonValue *item = sd_json_array_at(props_arr, i);
        const SdJsonValue *cv = sd_json_get(item, "channelVolumes");
        if (cv && sd_json_array_len(cv) > 0) {
            const SdJsonValue *first = sd_json_array_at(cv, 0);
            if (first && first->type == SD_JSON_NUMBER) {
                /* PipeWire Props channelVolumes uses cubic amplitude scaling */
                double raw = first->num_val;
                *out_vol = sd_clamp_volume(raw >= 0.0 ? cbrt(raw) : 0.0);
            }
            *out_muted = sd_json_get_bool(item, "mute", false);
            return;
        }
    }
}

static double parse_percent_str(const char *s, double fallback) {
    if (!s) return fallback;
    char *end = NULL;
    double pct = strtod(s, &end);
    if (end == s) return fallback;
    return sd_clamp_volume(pct / 100.0);
}

static bool extract_pactl_volume(const SdJsonValue *entry, double *out_vol, bool *out_muted) {
    const SdJsonValue *vol_obj = sd_json_get(entry, "volume");
    if (!vol_obj || vol_obj->type != SD_JSON_OBJECT || !vol_obj->child) return false;
    double sum = 0.0;
    int count = 0;
    for (const SdJsonValue *ch = vol_obj->child; ch; ch = ch->next) {
        const char *pct = sd_json_get_str(ch, "value_percent", NULL);
        if (pct) {
            sum += parse_percent_str(pct, 1.0);
            count++;
        }
    }
    if (count == 0) return false;
    *out_vol = sd_clamp_volume(sum / (double)count);
    *out_muted = sd_json_get_bool(entry, "mute", false);
    return true;
}

static void apply_pactl_devices(SdAudioSnapshot *snap, const char *json_text, SdDeviceKind kind) {
    if (!json_text || !json_text[0]) return;
    SdJsonValue *arr = sd_json_parse(json_text);
    if (!arr || arr->type != SD_JSON_ARRAY) { sd_json_free(arr); return; }
    for (const SdJsonValue *e = arr->child; e; e = e->next) {
        const char *name = sd_json_get_str(e, "name", NULL);
        int index = sd_json_get_int(e, "index", -1);
        double vol = 1.0;
        bool muted = false;
        if (!extract_pactl_volume(e, &vol, &muted)) continue;
        for (int i = 0; i < snap->device_count; i++) {
            SdAudioDevice *d = &snap->devices[i];
            if (d->kind != kind) continue;
            if ((name && strcmp(d->name, name) == 0) || (index >= 0 && d->serial == index)) {
                d->volume = vol;
                d->muted = muted;
                break;
            }
        }
    }
    sd_json_free(arr);
}

static void apply_pactl_streams(SdAudioSnapshot *snap, const char *json_text, SdStreamKind kind) {
    if (!json_text || !json_text[0]) return;
    SdJsonValue *arr = sd_json_parse(json_text);
    if (!arr || arr->type != SD_JSON_ARRAY) { sd_json_free(arr); return; }
    for (const SdJsonValue *e = arr->child; e; e = e->next) {
        int index = sd_json_get_int(e, "index", -1);
        double vol = 1.0;
        bool muted = false;
        if (index < 0 || !extract_pactl_volume(e, &vol, &muted)) continue;
        for (int i = 0; i < snap->stream_count; i++) {
            SdAudioStream *st = &snap->streams[i];
            if (st->kind == kind && st->serial == index) {
                st->volume = vol;
                st->muted = muted;
                break;
            }
        }
    }
    sd_json_free(arr);
}

bool sd_parse_pw_snapshot(
    const char *pw_dump_json,
    const char *pactl_sinks_json,
    const char *pactl_sources_json,
    const char *pactl_sink_inputs_json,
    const char *pactl_source_outputs_json,
    SdAudioSnapshot *out_snap,
    SdPortList *out_ports
) {
    if (!pw_dump_json || !out_snap) return false;
    memset(out_snap, 0, sizeof(*out_snap));
    if (out_ports) memset(out_ports, 0, sizeof(*out_ports));

    SdJsonValue *root = sd_json_parse(pw_dump_json);
    if (!root || root->type != SD_JSON_ARRAY) {
        sd_json_free(root);
        return false;
    }

    typedef struct { int out_node; int in_node; } LinkEdge;
    LinkEdge links[SD_MAX_LINKS];
    int link_count = 0;

    /* Pass 1: Metadata defaults, Nodes, Ports, Links */
    for (const SdJsonValue *obj = root->child; obj; obj = obj->next) {
        const char *type = sd_json_get_str(obj, "type", "");
        int id = sd_json_get_int(obj, "id", -1);
        const SdJsonValue *info = sd_json_get(obj, "info");
        const SdJsonValue *props = sd_json_get(info, "props");

        if (strcmp(type, SD_PW_TYPE_METADATA) == 0) {
            const SdJsonValue *meta_props = sd_json_get(obj, "props");
            if (!meta_props) meta_props = props;
            const char *mname = sd_json_get_str(meta_props, "metadata.name", "");
            if (strcmp(mname, "default") == 0) {
                const SdJsonValue *meta = sd_json_get(obj, "metadata");
                for (const SdJsonValue *m = meta ? meta->child : NULL; m; m = m->next) {
                    const char *k = sd_json_get_str(m, "key", "");
                    const SdJsonValue *val = sd_json_get(m, "value");
                    const char *target = sd_json_get_str(val, "name", "");
                    if (strcmp(k, "default.audio.sink") == 0) {
                        safe_copy(out_snap->default_sink_name, sizeof(out_snap->default_sink_name), target);
                    } else if (strcmp(k, "default.audio.source") == 0) {
                        safe_copy(out_snap->default_source_name, sizeof(out_snap->default_source_name), target);
                    }
                }
            }
        } else if (strcmp(type, SD_PW_TYPE_LINK) == 0 && link_count < SD_MAX_LINKS) {
            int o_id = sd_json_get_int(info, "output-node-id", -1);
            int i_id = sd_json_get_int(info, "input-node-id", -1);
            if (o_id >= 0 && i_id >= 0) {
                links[link_count].out_node = o_id;
                links[link_count].in_node = i_id;
                link_count++;
            }
        } else if (strcmp(type, SD_PW_TYPE_PORT) == 0 && out_ports && out_ports->count < SD_MAX_PORTS) {
            SdAudioPort *pt = &out_ports->items[out_ports->count];
            pt->id = id;
            pt->node_id = sd_json_get_int(props, "node.id", -1);
            safe_copy(pt->name, sizeof(pt->name), sd_json_get_str(props, "port.name", ""));
            safe_copy(pt->direction, sizeof(pt->direction), sd_json_get_str(info, "direction", ""));
            safe_copy(pt->channel, sizeof(pt->channel), sd_json_get_str(props, "audio.channel", ""));
            out_ports->count++;
        } else if (strcmp(type, SD_PW_TYPE_NODE) == 0) {
            const char *mclass = sd_json_get_str(props, "media.class", "");
            if (!mclass[0] || ends_with(mclass, SD_PW_INTERNAL_SUFFIX)) continue;

            const char *nname = sd_json_get_str(props, "node.name", "");
            const char *ndesc = sd_json_get_str(props, "node.description", nname);
            int serial = sd_json_get_int(props, "object.serial", id);

            if (strcmp(mclass, SD_PW_CLASS_SINK) == 0 || strcmp(mclass, SD_PW_CLASS_SOURCE) == 0) {
                if (out_snap->device_count >= SD_MAX_DEVICES) continue;
                SdAudioDevice *dev = &out_snap->devices[out_snap->device_count++];
                dev->node_id = id;
                dev->serial = serial;
                dev->kind = (strcmp(mclass, SD_PW_CLASS_SINK) == 0) ? SD_DEVICE_SINK : SD_DEVICE_SOURCE;
                safe_copy(dev->name, sizeof(dev->name), nname);
                safe_copy(dev->description, sizeof(dev->description), ndesc);
                dev->is_bluetooth = detect_bluetooth(sd_json_get_str(props, "device.api", NULL), nname);
                dev->is_virtual = (strcmp(nname, SD_COMBINE_SINK_NAME) == 0);
                extract_pw_props_volume(info, &dev->volume, &dev->muted);
            } else if (strcmp(mclass, SD_PW_CLASS_STREAM_OUT) == 0 || strcmp(mclass, SD_PW_CLASS_STREAM_IN) == 0) {
                if (starts_with(nname, "output.sd_multi_") || starts_with(nname, "input.sd_multi_")) continue;
                if (out_snap->stream_count >= SD_MAX_STREAMS) continue;
                SdAudioStream *st = &out_snap->streams[out_snap->stream_count++];
                st->node_id = id;
                st->serial = serial;
                st->kind = (strcmp(mclass, SD_PW_CLASS_STREAM_OUT) == 0) ? SD_STREAM_PLAYBACK : SD_STREAM_CAPTURE;
                safe_copy(st->name, sizeof(st->name), nname);
                safe_copy(st->app_name, sizeof(st->app_name), sd_json_get_str(props, "application.name", nname));
                safe_copy(st->media_name, sizeof(st->media_name), sd_json_get_str(props, "media.name", ""));
                st->target_node_id = -1;
                extract_pw_props_volume(info, &st->volume, &st->muted);
            }
        }
    }

    /* Pass 2: Mark defaults & resolve stream link targets */
    for (int i = 0; i < out_snap->device_count; i++) {
        SdAudioDevice *d = &out_snap->devices[i];
        if (d->kind == SD_DEVICE_SINK && out_snap->default_sink_name[0] &&
            strcmp(d->name, out_snap->default_sink_name) == 0) {
            d->is_default = true;
        } else if (d->kind == SD_DEVICE_SOURCE && out_snap->default_source_name[0] &&
                   strcmp(d->name, out_snap->default_source_name) == 0) {
            d->is_default = true;
        }
    }

    for (int i = 0; i < out_snap->stream_count; i++) {
        SdAudioStream *st = &out_snap->streams[i];
        for (int l = 0; l < link_count; l++) {
            int peer = -1;
            if (st->kind == SD_STREAM_PLAYBACK && links[l].out_node == st->node_id) {
                peer = links[l].in_node;
            } else if (st->kind == SD_STREAM_CAPTURE && links[l].in_node == st->node_id) {
                peer = links[l].out_node;
            }
            if (peer >= 0) {
                for (int d = 0; d < out_snap->device_count; d++) {
                    if (out_snap->devices[d].node_id == peer) {
                        st->target_node_id = peer;
                        safe_copy(st->target_sink_name, sizeof(st->target_sink_name), out_snap->devices[d].name);
                        break;
                    }
                }
                if (st->target_node_id >= 0) break;
            }
        }
    }

    /* Pass 3: Enrich perceptual volume & mute from pactl JSON */
    apply_pactl_devices(out_snap, pactl_sinks_json, SD_DEVICE_SINK);
    apply_pactl_devices(out_snap, pactl_sources_json, SD_DEVICE_SOURCE);
    apply_pactl_streams(out_snap, pactl_sink_inputs_json, SD_STREAM_PLAYBACK);
    apply_pactl_streams(out_snap, pactl_source_outputs_json, SD_STREAM_CAPTURE);

    sd_json_free(root);
    return true;
}

bool sd_parse_wpctl_volume(const char *output, double *out_vol, bool *out_muted) {
    if (!output) return false;
    const char *p = strstr(output, "Volume:");
    if (!p) return false;
    p += strlen("Volume:");
    while (*p && isspace((unsigned char)*p)) p++;
    char *end = NULL;
    double v = strtod(p, &end);
    if (end == p) return false;
    if (out_vol) *out_vol = sd_clamp_volume(v);
    if (out_muted) *out_muted = (strstr(output, "[MUTED]") != NULL);
    return true;
}
