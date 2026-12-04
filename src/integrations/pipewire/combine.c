/**
 * @file combine.c
 * @brief Implementation of multi-output null-sink + pw-loopback --delay engine.
 *
 * [WHY]
 * Guarantees rollback if any loopback worker fails to spawn, allows live
 * single-slider delay tuning without tearing down sibling speakers, and
 * restores the user's previous default sink cleanly on disable/exit.
 */
#define _POSIX_C_SOURCE 200809L
#include "combine.h"
#include "sd_log.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int spawn_member_loopback(const SdCmdRunner *runner, const char *sink_name, int delay_ms, int idx) {
    char name_arg[64], delay_arg[32], pb_arg[SD_MAX_NAME_LEN + 16];
    int clamped = sd_clamp_delay_ms(delay_ms);
    snprintf(name_arg, sizeof(name_arg), "sd_multi_%d", idx);
    snprintf(delay_arg, sizeof(delay_arg), "%.3f", (double)clamped / 1000.0);
    snprintf(pb_arg, sizeof(pb_arg), "%s", sink_name);

    /* PipeWire sink capture requires node name (not .monitor) + stream.capture.sink=true */
    const char *argv[] = {
        "pw-loopback",
        "--name", name_arg,
        "--delay", delay_arg,
        "--capture", SD_COMBINE_SINK_NAME,
        "--capture-props", "{\"stream.capture.sink\":true}",
        "--playback", pb_arg,
        NULL
    };
    return runner->spawn(runner->ctx, argv);
}

bool sd_combine_enable(
    const SdCmdRunner *runner,
    const SdCombineMember *members,
    int member_count,
    const char *previous_default_sink,
    SdCombineSession *out_session
) {
    if (!runner || !members || !out_session) return false;
    if (member_count < SD_MIN_COMBINE_TARGETS || member_count > SD_MAX_COMBINE_MEMBERS) return false;

    if (out_session->active) {
        sd_combine_disable(runner, out_session);
    }
    memset(out_session, 0, sizeof(*out_session));

    char mod_out[64] = {0};
    char sink_arg[64], prop_arg[128];
    snprintf(sink_arg, sizeof(sink_arg), "sink_name=%s", SD_COMBINE_SINK_NAME);
    snprintf(prop_arg, sizeof(prop_arg), "sink_properties=device.description=%s", SD_COMBINE_SINK_DESC);
    const char *load_argv[] = { "pactl", "load-module", "module-null-sink", sink_arg, prop_arg, NULL };
    if (runner->run(runner->ctx, load_argv, mod_out, sizeof(mod_out)) != 0) {
        return false;
    }

    int mod_id = atoi(mod_out);
    if (mod_id <= 0) return false;
    out_session->null_sink_module_id = mod_id;

    for (int i = 0; i < member_count; i++) {
        int clamped = sd_clamp_delay_ms(members[i].delay_ms);
        int pid = spawn_member_loopback(runner, members[i].sink_name, clamped, i);
        if (pid <= 0) {
            sd_log_write(SD_LOG_ERROR, "combine", "failed to spawn pw-loopback for %s", members[i].sink_name);
            out_session->active = true;
            sd_combine_disable(runner, out_session);
            return false;
        }
        sd_log_write(SD_LOG_INFO, "combine", "spawned sd_multi_%d pid=%d sink=%s delay=%dms",
                     i, pid, members[i].sink_name, clamped);
        SdCombineMember *dst = &out_session->members[out_session->member_count++];
        snprintf(dst->sink_name, sizeof(dst->sink_name), "%s", members[i].sink_name);
        dst->delay_ms = clamped;
        dst->loopback_pid = pid;
    }

    if (previous_default_sink && strcmp(previous_default_sink, SD_COMBINE_SINK_NAME) != 0) {
        snprintf(out_session->previous_default_sink, sizeof(out_session->previous_default_sink),
                 "%s", previous_default_sink);
    }
    out_session->active = true;
    sd_pw_set_default_name(runner, SD_COMBINE_SINK_NAME);
    return true;
}

bool sd_combine_update_delay(
    const SdCmdRunner *runner,
    SdCombineSession *session,
    const char *sink_name,
    int delay_ms
) {
    if (!runner || !session || !session->active || !sink_name) return false;
    for (int i = 0; i < session->member_count; i++) {
        SdCombineMember *m = &session->members[i];
        if (strcmp(m->sink_name, sink_name) == 0) {
            int clamped = sd_clamp_delay_ms(delay_ms);
            if (m->loopback_pid > 0) {
                runner->stop_pid(runner->ctx, m->loopback_pid);
                m->loopback_pid = 0;
            }
            int pid = spawn_member_loopback(runner, m->sink_name, clamped, i);
            if (pid <= 0) return false;
            m->delay_ms = clamped;
            m->loopback_pid = pid;
            return true;
        }
    }
    return false;
}

bool sd_combine_disable(const SdCmdRunner *runner, SdCombineSession *session) {
    if (!runner || !session) return false;
    for (int i = 0; i < session->member_count; i++) {
        if (session->members[i].loopback_pid > 0) {
            runner->stop_pid(runner->ctx, session->members[i].loopback_pid);
            session->members[i].loopback_pid = 0;
        }
    }
    if (session->null_sink_module_id > 0) {
        char mod_s[32];
        snprintf(mod_s, sizeof(mod_s), "%d", session->null_sink_module_id);
        const char *argv[] = { "pactl", "unload-module", mod_s, NULL };
        runner->run(runner->ctx, argv, NULL, 0);
        session->null_sink_module_id = 0;
    }
    if (session->previous_default_sink[0] != '\0') {
        sd_pw_set_default_name(runner, session->previous_default_sink);
    }
    memset(session, 0, sizeof(*session));
    return true;
}
