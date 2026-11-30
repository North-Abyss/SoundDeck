/**
 * @file ipc_client.c
 * @brief Unix domain socket JSON request/response client implementation.
 *
 * [WHY]
 * Keeps CLI and GUI responsive and decoupled from PipeWire subprocesses by
 * delegating all state mutations to sounddeckd over $XDG_RUNTIME_DIR/sounddeck.sock.
 */
#define _POSIX_C_SOURCE 200809L
#include "ipc_client.h"
#include "daemon.h"
#include "sd_json.h"

#include <libgen.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>

static int connect_sock(const char *sock_path) {
    char resolved[1024];
    if (sock_path && sock_path[0]) {
        snprintf(resolved, sizeof(resolved), "%s", sock_path);
    } else {
        sd_socket_default_path(resolved, sizeof(resolved));
    }

    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) return -1;

    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    size_t slen = strlen(resolved);
    if (slen >= sizeof(addr.sun_path)) {
        close(fd);
        return -1;
    }
    memcpy(addr.sun_path, resolved, slen + 1);
    if (connect(fd, (struct sockaddr *)&addr, sizeof(addr)) != 0) {
        close(fd);
        return -1;
    }
    return fd;
}

static void try_spawn_daemon(void) {
    char exe[1024] = {0};
    ssize_t n = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
    char candidate[1088] = "sounddeckd";
    if (n > 0) {
        exe[n] = '\0';
        snprintf(candidate, sizeof(candidate), "%s/sounddeckd", dirname(exe));
        if (access(candidate, X_OK) != 0) {
            snprintf(candidate, sizeof(candidate), "sounddeckd");
        }
    }
    pid_t pid = fork();
    if (pid == 0) {
        setsid();
        const char *argv[] = { candidate, "--daemon", NULL };
        execvp(candidate, (char *const *)argv);
        _exit(127);
    }
    for (int i = 0; i < 20; i++) {
        if (sd_ipc_ping(NULL)) break;
        struct timespec ts = { .tv_sec = 0, .tv_nsec = 50000000L };
        nanosleep(&ts, NULL);
    }
}

bool sd_ipc_ping(const char *socket_path) {
    int fd = connect_sock(socket_path);
    if (fd < 0) return false;
    const char *ping = "{\"cmd\":\"ping\"}\n";
    ssize_t w = write(fd, ping, strlen(ping));
    char buf[128] = {0};
    ssize_t r = (w > 0) ? read(fd, buf, sizeof(buf) - 1) : -1;
    close(fd);
    return r > 0 && strstr(buf, "\"ok\":true") != NULL;
}

char *sd_ipc_request(const char *socket_path, const char *json_line, bool ensure_daemon) {
    if (!json_line) return NULL;
    int fd = connect_sock(socket_path);
    if (fd < 0 && ensure_daemon && (!socket_path || !socket_path[0])) {
        try_spawn_daemon();
        fd = connect_sock(socket_path);
    }
    if (fd < 0) return NULL;

    size_t len = strlen(json_line);
    if (write(fd, json_line, len) < 0) {
        close(fd);
        return NULL;
    }
    if (len == 0 || json_line[len - 1] != '\n') {
        if (write(fd, "\n", 1) < 0) {
            close(fd);
            return NULL;
        }
    }

    SdStrBuf sb;
    sd_sb_init(&sb);
    char buf[4096];
    ssize_t n;
    while ((n = read(fd, buf, sizeof(buf) - 1)) > 0) {
        buf[n] = '\0';
        sd_sb_append(&sb, buf);
        if (strchr(buf, '\n') != NULL) break;
    }
    close(fd);
    return sb.data;
}
