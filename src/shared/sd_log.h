/**
 * @file sd_log.h
 * @brief Lightweight ring-buffer and rotating file logger for SoundDeck.
 *
 * @remarks
 * Provides a thread-safe in-memory log buffer and optional XDG state file
 * persistence so both `sounddeckd` and `sounddeck-ui` can export diagnostic
 * PipeWire/routing traces from the in-app menu or CLI.
 */
#ifndef SOUNDDECK_LOG_H
#define SOUNDDECK_LOG_H

#include <stddef.h>

/**
 * @brief Severity levels for SoundDeck diagnostic log entries.
 * @remarks Mirrors standard INFO/WARN/ERROR tiers for exported user diagnostics.
 */
typedef enum {
    SD_LOG_INFO = 0,
    SD_LOG_WARN = 1,
    SD_LOG_ERROR = 2
} SdLogLevel;

/**
 * @brief Initializes the rotating log file path under XDG_STATE_HOME.
 *
 * @param component Short prefix such as "sounddeckd" or "sounddeck-ui".
 * @remarks Safe to skip in unit tests; ring-buffer logging still works in memory.
 */
void sd_log_init(const char *component);

/**
 * @brief Appends a formatted timestamped entry to the ring buffer and log file.
 *
 * @param level Severity level (INFO, WARN, ERROR).
 * @param scope Module or subsystem label (e.g., "combine", "daemon", "ui").
 * @param fmt printf-style format string.
 * @remarks Thread-safe via internal pthread mutex; truncates single lines at 384 bytes.
 */
void sd_log_write(SdLogLevel level, const char *scope, const char *fmt, ...);

/**
 * @brief Copies all buffered log lines into a newly allocated string.
 *
 * @return Heap-allocated NUL-terminated log text (caller must free()), or NULL on OOM.
 * @remarks Used by `sounddeckd` to serve `{"cmd":"logs"}` IPC requests cleanly.
 */
char *sd_log_dump_alloc(void);

#endif
