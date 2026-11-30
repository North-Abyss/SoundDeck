/**
 * @file router.c
 * @brief Safe fork/execvp PipeWire command runner and routing operations.
 *
 * [WHY]
 * Avoids /bin/sh command injection entirely by passing explicit argv arrays
 * to execvp(), while normalizing wpctl/pactl/pw-link error handling.
 */
#define _POSIX_C_SOURCE 200809L
#include "router.h"

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static int sys_run(void *ctx, const char *const argv[], char *out, size_t out_cap) {
    (void)ctx;
    int pipefd[2];
    if (pipe(pipefd) != 0) return -1;

    pid_t pid = fork();
    if (pid < 0) {
        close(pipefd[0]);
        close(pipefd[1]);
        return -1;
    }
    if (pid == 0) {
        close(pipefd[0]);
        dup2(pipefd[1], STDOUT_FILENO);
        int devnull = open("/dev/null", O_WRONLY);
        if (devnull >= 0) {
            dup2(devnull, STDERR_FILENO);
            close(devnull);
        }
        close(pipefd[1]);
        execvp(argv[0], (char *const *)argv);
        _exit(127);
    }

    close(pipefd[1]);
    size_t total = 0;
    if (out && out_cap > 0) {
        ssize_t n;
        while (total + 1 < out_cap &&
               (n = read(pipefd[0], out + total, out_cap - 1 - total)) > 0) {
            total += (size_t)n;
        }
        out[total] = '\0';
    } else {
        char discard[256];
        while (read(pipefd[0], discard, sizeof(discard)) > 0) {}
    }
    close(pipefd[0]);

    int status = 0;
    if (waitpid(pid, &status, 0) < 0) return -1;
    if (WIFEXITED(status)) return WEXITSTATUS(status);
    return -1;
}

static int sys_spawn(void *ctx, const char *const argv[]) {
    (void)ctx;
    pid_t pid = fork();
    if (pid < 0) return -1;
    if (pid == 0) {
        int devnull = open("/dev/null", O_RDWR);
        if (devnull >= 0) {
            dup2(devnull, STDIN_FILENO);
            dup2(devnull, STDOUT_FILENO);
            dup2(devnull, STDERR_FILENO);
            close(devnull);
        }
        execvp(argv[0], (char *const *)argv);
        _exit(127);
    }
    return (int)pid;
}

static int sys_stop_pid(void *ctx, int pid) {
    (void)ctx;
    if (pid <= 0) return 0;
    kill((pid_t)pid, SIGTERM);
    for (int i = 0; i < 20; i++) {
        int status = 0;
        pid_t r = waitpid((pid_t)pid, &status, WNOHANG);
        if (r == (pid_t)pid || (r < 0 && errno == ECHILD)) return 0;
        struct timespec ts = { .tv_sec = 0, .tv_nsec = 10000000L };
        nanosleep(&ts, NULL);
    }
    kill((pid_t)pid, SIGKILL);
    waitpid((pid_t)pid, NULL, 0);
    return 0;
}

static const SdCmdRunner SYS_RUNNER = {
    .ctx = NULL,
    .run = sys_run,
    .spawn = sys_spawn,
    .stop_pid = sys_stop_pid
};

const SdCmdRunner *sd_runner_system(void) {
    return &SYS_RUNNER;
}

static char *run_alloc_cmd(const SdCmdRunner *runner, const char *const argv[], size_t max_bytes) {
    char *buf = malloc(max_bytes);
    if (!buf) return NULL;
    buf[0] = '\0';
    if (runner->run(runner->ctx, argv, buf, max_bytes) != 0) {
        free(buf);
        return NULL;
    }
    return buf;
}

bool sd_pw_fetch_snapshot(const SdCmdRunner *runner, SdAudioSnapshot *snap, SdPortList *ports) {
    if (!runner || !snap) return false;
    const char *pw_argv[] = { "pw-dump", NULL };
    char *pw_json = run_alloc_cmd(runner, pw_argv, 1024 * 1024);
    if (!pw_json) return false;

    const char *sinks_argv[] = { "pactl", "-f", "json", "list", "sinks", NULL };
    const char *sources_argv[] = { "pactl", "-f", "json", "list", "sources", NULL };
    const char *inputs_argv[] = { "pactl", "-f", "json", "list", "sink-inputs", NULL };
    const char *outputs_argv[] = { "pactl", "-f", "json", "list", "source-outputs", NULL };

    char *sinks_j = run_alloc_cmd(runner, sinks_argv, 262144);
    char *sources_j = run_alloc_cmd(runner, sources_argv, 262144);
    char *inputs_j = run_alloc_cmd(runner, inputs_argv, 262144);
    char *outputs_j = run_alloc_cmd(runner, outputs_argv, 262144);

    bool ok = sd_parse_pw_snapshot(pw_json, sinks_j, sources_j, inputs_j, outputs_j, snap, ports);

    free(pw_json);
    free(sinks_j);
    free(sources_j);
    free(inputs_j);
    free(outputs_j);
    return ok;
}

bool sd_pw_set_volume(const SdCmdRunner *runner, int node_id, double volume) {
    if (!runner || node_id <= 0) return false;
    char id_s[32], vol_s[32];
    snprintf(id_s, sizeof(id_s), "%d", node_id);
    snprintf(vol_s, sizeof(vol_s), "%.2f", sd_clamp_volume(volume));
    const char *argv[] = { "wpctl", "set-volume", id_s, vol_s, NULL };
    return runner->run(runner->ctx, argv, NULL, 0) == 0;
}

bool sd_pw_set_mute(const SdCmdRunner *runner, int node_id, bool muted) {
    if (!runner || node_id <= 0) return false;
    char id_s[32];
    snprintf(id_s, sizeof(id_s), "%d", node_id);
    const char *argv[] = { "wpctl", "set-mute", id_s, muted ? "1" : "0", NULL };
    return runner->run(runner->ctx, argv, NULL, 0) == 0;
}

bool sd_pw_set_default_node(const SdCmdRunner *runner, int node_id) {
    if (!runner || node_id <= 0) return false;
    char id_s[32];
    snprintf(id_s, sizeof(id_s), "%d", node_id);
    const char *argv[] = { "wpctl", "set-default", id_s, NULL };
    return runner->run(runner->ctx, argv, NULL, 0) == 0;
}

bool sd_pw_set_default_name(const SdCmdRunner *runner, const char *sink_name) {
    if (!runner || !sink_name || !sink_name[0]) return false;
    const char *argv[] = { "pactl", "set-default-sink", sink_name, NULL };
    return runner->run(runner->ctx, argv, NULL, 0) == 0;
}

bool sd_pw_set_ducking(const SdCmdRunner *runner, bool prevent_ducking) {
    if (!runner) return false;
    const char *argv[] = {
        "wpctl", "settings", "linking.role-based.duck-level",
        prevent_ducking ? "1.0" : "0.3", NULL
    };
    return runner->run(runner->ctx, argv, NULL, 0) == 0;
}

bool sd_pw_move_stream(const SdCmdRunner *runner, const SdAudioStream *stream, const char *target_name) {
    if (!runner || !stream || !target_name || !target_name[0]) return false;
    char serial_s[32];
    snprintf(serial_s, sizeof(serial_s), "%d", stream->serial);
    const char *subcmd = (stream->kind == SD_STREAM_PLAYBACK) ? "move-sink-input" : "move-source-output";
    const char *argv[] = { "pactl", subcmd, serial_s, target_name, NULL };
    return runner->run(runner->ctx, argv, NULL, 0) == 0;
}

static int find_target_node_id(const SdAudioSnapshot *snap, const char *sink_name) {
    for (int i = 0; i < snap->device_count; i++) {
        if (snap->devices[i].kind == SD_DEVICE_SINK &&
            strcmp(snap->devices[i].name, sink_name) == 0) {
            return snap->devices[i].node_id;
        }
    }
    return -1;
}

bool sd_pw_add_loopback(
    const SdCmdRunner *runner,
    const SdAudioSnapshot *snap,
    const SdPortList *ports,
    bool is_stream,
    int source_node_id,
    const char *source_name,
    const char *target_sink_name,
    SdLoopbackRoute *out_route
) {
    if (!runner || !target_sink_name || !out_route) return false;
    memset(out_route, 0, sizeof(*out_route));
    out_route->source_node_id = source_node_id;
    snprintf(out_route->source_name, sizeof(out_route->source_name), "%s", source_name ? source_name : "");
    snprintf(out_route->target_sink_name, sizeof(out_route->target_sink_name), "%s", target_sink_name);

    if (!is_stream) {
        if (!source_name || !source_name[0]) return false;
        char src_arg[SD_MAX_NAME_LEN + 16], dst_arg[SD_MAX_NAME_LEN + 16], lat_arg[32], out[64];
        snprintf(src_arg, sizeof(src_arg), "source=%s", source_name);
        snprintf(dst_arg, sizeof(dst_arg), "sink=%s", target_sink_name);
        snprintf(lat_arg, sizeof(lat_arg), "latency_msec=%d", SD_DEFAULT_LOOPBACK_MS);
        const char *argv[] = { "pactl", "load-module", "module-loopback", src_arg, dst_arg, lat_arg, NULL };
        if (runner->run(runner->ctx, argv, out, sizeof(out)) != 0) return false;
        out_route->kind = SD_LOOPBACK_SOURCE_MODULE;
        out_route->module_id = atoi(out);
        return out_route->module_id > 0;
    }

    if (!snap || !ports) return false;
    int target_id = find_target_node_id(snap, target_sink_name);
    if (target_id <= 0) return false;

    int out_ports[8], in_ports[8], n_out = 0, n_in = 0;
    for (int i = 0; i < ports->count; i++) {
        const SdAudioPort *p = &ports->items[i];
        if (p->node_id == source_node_id && strcmp(p->direction, "output") == 0 && n_out < 8) {
            out_ports[n_out++] = p->id;
        } else if (p->node_id == target_id && strcmp(p->direction, "input") == 0 && n_in < 8) {
            in_ports[n_in++] = p->id;
        }
    }
    int pairs = (n_out < n_in) ? n_out : n_in;
    if (pairs <= 0) return false;

    out_route->kind = SD_LOOPBACK_STREAM_PWLINK;
    for (int i = 0; i < pairs; i++) {
        char op[32], ip[32];
        snprintf(op, sizeof(op), "%d", out_ports[i]);
        snprintf(ip, sizeof(ip), "%d", in_ports[i]);
        const char *argv[] = { "pw-link", op, ip, NULL };
        if (runner->run(runner->ctx, argv, NULL, 0) != 0) {
            sd_pw_remove_loopback(runner, out_route);
            return false;
        }
        out_route->link_out_ports[out_route->link_count] = out_ports[i];
        out_route->link_in_ports[out_route->link_count] = in_ports[i];
        out_route->link_count++;
    }
    return true;
}

bool sd_pw_remove_loopback(const SdCmdRunner *runner, const SdLoopbackRoute *route) {
    if (!runner || !route) return false;
    if (route->kind == SD_LOOPBACK_SOURCE_MODULE) {
        if (route->module_id <= 0) return true;
        char mod_s[32];
        snprintf(mod_s, sizeof(mod_s), "%d", route->module_id);
        const char *argv[] = { "pactl", "unload-module", mod_s, NULL };
        return runner->run(runner->ctx, argv, NULL, 0) == 0;
    }

    bool all_ok = true;
    for (int i = 0; i < route->link_count; i++) {
        char op[32], ip[32];
        snprintf(op, sizeof(op), "%d", route->link_out_ports[i]);
        snprintf(ip, sizeof(ip), "%d", route->link_in_ports[i]);
        const char *argv[] = { "pw-link", "-d", op, ip, NULL };
        if (runner->run(runner->ctx, argv, NULL, 0) != 0) all_ok = false;
    }
    return all_ok;
}
