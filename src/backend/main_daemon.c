/**
 * @file main_daemon.c
 * @brief sounddeckd background daemon entrypoint and pactl subscribe watcher.
 *
 * [WHY]
 * Hosts the Unix IPC socket and PipeWire topology event monitor in one tiny
 * poll() loop, ensuring virtual combine/loopback cleanup on signal exit.
 */
#define _POSIX_C_SOURCE 200809L
#include "daemon.h"
#include "ipc_client.h"
#include "sd_log.h"

#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static volatile sig_atomic_t g_stop = 0;

static void on_signal(int sig) {
    (void)sig;
    g_stop = 1;
}

static int start_pactl_subscribe(pid_t *out_pid) {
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
        if (devnull >= 0) { dup2(devnull, STDERR_FILENO); close(devnull); }
        close(pipefd[1]);
        const char *argv[] = { "pactl", "subscribe", NULL };
        execvp("pactl", (char *const *)argv);
        _exit(127);
    }
    close(pipefd[1]);
    int flags = fcntl(pipefd[0], F_GETFL, 0);
    if (flags >= 0) fcntl(pipefd[0], F_SETFL, flags | O_NONBLOCK);
    *out_pid = pid;
    return pipefd[0];
}

static int bind_unix_socket(const char *sock_path) {
    unlink(sock_path);
    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) return -1;
    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    size_t slen = strlen(sock_path);
    if (slen >= sizeof(addr.sun_path)) {
        close(fd);
        return -1;
    }
    memcpy(addr.sun_path, sock_path, slen + 1);
    if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) != 0 || listen(fd, 16) != 0) {
        close(fd);
        return -1;
    }
    return fd;
}

static void handle_client(SdDaemonState *st, int cfd) {
    char buf[16384];
    ssize_t total = 0;
    while (total + 1 < (ssize_t)sizeof(buf)) {
        ssize_t n = read(cfd, buf + total, sizeof(buf) - 1 - (size_t)total);
        if (n <= 0) break;
        total += n;
        buf[total] = '\0';
        if (strchr(buf, '\n') != NULL) break;
    }
    if (total > 0) {
        char *reply = sd_daemon_handle_json(st, buf);
        if (reply) {
            ssize_t w = write(cfd, reply, strlen(reply));
            (void)w;
            free(reply);
        }
    }
    close(cfd);
}

int main(int argc, char **argv) {
    bool ensure_only = false;
    bool daemonize = false;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--ensure") == 0) ensure_only = true;
        else if (strcmp(argv[i], "--daemon") == 0) daemonize = true;
    }

    char sock_path[1024];
    sd_socket_default_path(sock_path, sizeof(sock_path));

    if (sd_ipc_ping(sock_path)) {
        return 0; /* Already running */
    }
    sd_log_init("sounddeckd");
    if (ensure_only || daemonize) {
        pid_t bg = fork();
        if (bg < 0) return 1;
        if (bg > 0) {
            if (ensure_only) {
                for (int i = 0; i < 20; i++) {
                    if (sd_ipc_ping(sock_path)) return 0;
                    struct timespec ts = { .tv_sec = 0, .tv_nsec = 50000000L };
                    nanosleep(&ts, NULL);
                }
            }
            return 0;
        }
        setsid();
    }

    signal(SIGINT, on_signal);
    signal(SIGTERM, on_signal);
    signal(SIGPIPE, SIG_IGN);

    SdDaemonState st;
    if (!sd_daemon_init(&st, sd_runner_system(), NULL)) {
        fprintf(stderr, "sounddeckd: failed to initialize state\n");
        return 1;
    }

    int sfd = bind_unix_socket(sock_path);
    if (sfd < 0) {
        fprintf(stderr, "sounddeckd: failed to bind %s: %s\n", sock_path, strerror(errno));
        sd_daemon_cleanup(&st);
        return 1;
    }

    pid_t sub_pid = -1;
    int sub_fd = start_pactl_subscribe(&sub_pid);
    bool pending_topology = false;

    while (!g_stop && !st.should_exit) {
        struct pollfd fds[2];
        fds[0].fd = sfd;
        fds[0].events = POLLIN;
        fds[1].fd = sub_fd;
        fds[1].events = POLLIN;
        nfds_t nfds = (sub_fd >= 0) ? 2 : 1;

        int timeout_ms = pending_topology ? SD_MONITOR_DEBOUNCE_MS : 1000;
        int rc = poll(fds, nfds, timeout_ms);
        if (rc < 0) {
            if (errno == EINTR) continue;
            break;
        }
        if (rc == 0 && pending_topology) {
            sd_daemon_on_topology_event(&st);
            pending_topology = false;
        }
        if (fds[0].revents & POLLIN) {
            int cfd = accept(sfd, NULL, NULL);
            if (cfd >= 0) handle_client(&st, cfd);
        }
        if (nfds == 2 && (fds[1].revents & POLLIN)) {
            char line[2048];
            ssize_t n = read(sub_fd, line, sizeof(line) - 1);
            if (n > 0) {
                line[n] = '\0';
                if (strstr(line, "sink") || strstr(line, "source") || strstr(line, "card")) {
                    pending_topology = true;
                }
            }
        }
    }

    close(sfd);
    unlink(sock_path);
    if (sub_fd >= 0) close(sub_fd);
    if (sub_pid > 0) {
        kill(sub_pid, SIGTERM);
        waitpid(sub_pid, NULL, 0);
    }
    sd_daemon_cleanup(&st);
    return 0;
}
