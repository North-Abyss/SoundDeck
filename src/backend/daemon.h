/**
 * @file daemon.h
 * @brief SoundDeck background orchestrator state, IPC command handler, and cleanup.
 *
 * [WHY]
 * Centralizes state reconciliation, priority fallback, Bluetooth auto-apply,
 * and clean route teardown behind a JSON protocol shared by CLI and GTK UI.
 */
#ifndef SOUNDDECK_BACKEND_DAEMON_H
#define SOUNDDECK_BACKEND_DAEMON_H

#include "combine.h"
#include "models.h"
#include "profile_store.h"
#include "router.h"

typedef struct {
    const SdCmdRunner *runner;
    char config_path[1024];
    SdProfileConfig config;
    SdAudioSnapshot snapshot;
    SdPortList ports;
    SdCombineSession combine;
    int loopback_count;
    SdLoopbackRoute loopbacks[SD_MAX_LOOPBACKS];
    int next_route_id;
    int prev_bt_count;
    char prev_bt_sinks[SD_MAX_DEVICES][SD_MAX_NAME_LEN];
    uint64_t topology_seq;
    bool should_exit;
} SdDaemonState;

bool sd_daemon_init(SdDaemonState *st, const SdCmdRunner *runner, const char *config_path_override);
void sd_daemon_cleanup(SdDaemonState *st);
bool sd_daemon_refresh(SdDaemonState *st);
bool sd_daemon_on_topology_event(SdDaemonState *st);
bool sd_daemon_apply_priority(SdDaemonState *st);
bool sd_daemon_apply_profile(SdDaemonState *st, const char *name);

/* Returns heap-allocated JSON line (caller frees). */
char *sd_daemon_handle_json(SdDaemonState *st, const char *req_json);

bool sd_socket_default_path(char *out_path, size_t cap);

#endif /* SOUNDDECK_BACKEND_DAEMON_H */
