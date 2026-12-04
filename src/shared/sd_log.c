/**
 * @file sd_log.c
 * @brief Implementation of the SoundDeck ring-buffer and file diagnostic logger.
 *
 * @remarks
 * Keeps the most recent 256 diagnostic lines in RAM for instant IPC export
 * while appending to `$XDG_STATE_HOME/sounddeck/sounddeck.log` (capped at 256 KB).
 */
#define _POSIX_C_SOURCE 200809L
#include "sd_log.h"

#include <errno.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#define SD_LOG_MAX_LINES 256
#define SD_LOG_LINE_LEN 384
#define SD_LOG_MAX_FILE_BYTES (256 * 1024)

static pthread_mutex_t g_log_mu = PTHREAD_MUTEX_INITIALIZER;
static char g_lines[SD_LOG_MAX_LINES][SD_LOG_LINE_LEN];
static int g_head = 0;
static int g_count = 0;
static char g_log_path[512] = {0};

static void ensure_parent_dir(const char *path) {
    char tmp[512];
    snprintf(tmp, sizeof(tmp), "%s", path);
    for (char *p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = '\0';
            if (mkdir(tmp, 0755) != 0 && errno != EEXIST) return;
            *p = '/';
        }
    }
}

void sd_log_init(const char *component) {
    pthread_mutex_lock(&g_log_mu);
    const char *state = getenv("XDG_STATE_HOME");
    const char *home = getenv("HOME");
    if (state && state[0]) {
        snprintf(g_log_path, sizeof(g_log_path), "%s/sounddeck/sounddeck.log", state);
    } else if (home && home[0]) {
        snprintf(g_log_path, sizeof(g_log_path), "%s/.local/state/sounddeck/sounddeck.log", home);
    }
    if (g_log_path[0]) {
        ensure_parent_dir(g_log_path);
        struct stat st;
        if (stat(g_log_path, &st) == 0 && st.st_size > SD_LOG_MAX_FILE_BYTES) {
            char rotated[544];
            snprintf(rotated, sizeof(rotated), "%s.1", g_log_path);
            rename(g_log_path, rotated);
        }
    }
    pthread_mutex_unlock(&g_log_mu);
    sd_log_write(SD_LOG_INFO, component ? component : "sounddeck", "diagnostic logger initialized");
}

static const char *level_str(SdLogLevel level) {
    switch (level) {
        case SD_LOG_WARN: return "WARN";
        case SD_LOG_ERROR: return "ERROR";
        default: return "INFO";
    }
}

void sd_log_write(SdLogLevel level, const char *scope, const char *fmt, ...) {
    time_t now = time(NULL);
    struct tm tm_now;
    localtime_r(&now, &tm_now);
    char ts[32];
    strftime(ts, sizeof(ts), "%Y-%m-%d %H:%M:%S", &tm_now);

    char msg[280];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(msg, sizeof(msg), fmt ? fmt : "", ap);
    va_end(ap);

    char line[SD_LOG_LINE_LEN];
    snprintf(line, sizeof(line), "[%s] [%s] [%s] %s", ts, level_str(level), scope ? scope : "core", msg);

    pthread_mutex_lock(&g_log_mu);
    int idx = (g_head + g_count) % SD_LOG_MAX_LINES;
    if (g_count == SD_LOG_MAX_LINES) {
        g_head = (g_head + 1) % SD_LOG_MAX_LINES;
    } else {
        g_count++;
    }
    snprintf(g_lines[idx], SD_LOG_LINE_LEN, "%s", line);

    if (g_log_path[0]) {
        FILE *f = fopen(g_log_path, "a");
        if (f) {
            fprintf(f, "%s\n", line);
            fclose(f);
        }
    }
    pthread_mutex_unlock(&g_log_mu);
}

char *sd_log_dump_alloc(void) {
    pthread_mutex_lock(&g_log_mu);
    size_t cap = (size_t)g_count * (SD_LOG_LINE_LEN + 2) + 64;
    char *out = malloc(cap);
    if (!out) {
        pthread_mutex_unlock(&g_log_mu);
        return NULL;
    }
    size_t used = 0;
    out[0] = '\0';
    for (int i = 0; i < g_count; i++) {
        int idx = (g_head + i) % SD_LOG_MAX_LINES;
        int n = snprintf(out + used, cap - used, "%s\n", g_lines[idx]);
        if (n > 0 && (size_t)n < cap - used) used += (size_t)n;
    }
    pthread_mutex_unlock(&g_log_mu);
    return out;
}
