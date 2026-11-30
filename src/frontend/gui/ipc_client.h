/**
 * @file ipc_client.h
 * @brief Shared Unix domain socket JSON client for CLI and GTK3 frontend.
 *
 * [WHY]
 * Centralizes sounddeckd socket connection, auto-launch (--ensure), and
 * request/response framing so CLI and GUI share one transport helper.
 */
#ifndef SOUNDDECK_FRONTEND_IPC_CLIENT_H
#define SOUNDDECK_FRONTEND_IPC_CLIENT_H

#include <stdbool.h>

char *sd_ipc_request(const char *socket_path, const char *json_line, bool ensure_daemon);
bool sd_ipc_ping(const char *socket_path);

#endif /* SOUNDDECK_FRONTEND_IPC_CLIENT_H */
