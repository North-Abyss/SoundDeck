/**
 * @file router.h
 * @brief PipeWire command runner interface and routing/volume/loopback ACL.
 *
 * [WHY]
 * Wraps wpctl, pactl, pw-dump, and pw-link behind an injectable SdCmdRunner
 * so every routing operation is unit-tested without mutating host audio.
 */
#ifndef SOUNDDECK_INTEGRATIONS_PW_ROUTER_H
#define SOUNDDECK_INTEGRATIONS_PW_ROUTER_H

#include <stddef.h>
#include "models.h"
#include "parser.h"

typedef struct {
    void *ctx;
    int (*run)(void *ctx, const char *const argv[], char *out, size_t out_cap);
    int (*spawn)(void *ctx, const char *const argv[]);
    int (*stop_pid)(void *ctx, int pid);
} SdCmdRunner;

const SdCmdRunner *sd_runner_system(void);

bool sd_pw_fetch_snapshot(const SdCmdRunner *runner, SdAudioSnapshot *snap, SdPortList *ports);
bool sd_pw_set_volume(const SdCmdRunner *runner, int node_id, double volume);
bool sd_pw_set_mute(const SdCmdRunner *runner, int node_id, bool muted);
bool sd_pw_set_default_node(const SdCmdRunner *runner, int node_id);
bool sd_pw_set_default_name(const SdCmdRunner *runner, const char *sink_name);
bool sd_pw_set_ducking(const SdCmdRunner *runner, bool prevent_ducking);
bool sd_pw_move_stream(const SdCmdRunner *runner, const SdAudioStream *stream, const char *target_name);
bool sd_pw_add_loopback(
    const SdCmdRunner *runner,
    const SdAudioSnapshot *snap,
    const SdPortList *ports,
    bool is_stream,
    int source_node_id,
    const char *source_name,
    const char *target_sink_name,
    SdLoopbackRoute *out_route
);
bool sd_pw_remove_loopback(const SdCmdRunner *runner, const SdLoopbackRoute *route);

#endif /* SOUNDDECK_INTEGRATIONS_PW_ROUTER_H */
