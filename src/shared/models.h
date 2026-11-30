/**
 * @file models.h
 * @brief Pure Data Transfer Objects (DTOs) and clamping helpers for SoundDeck.
 *
 * [WHY]
 * Keeps PipeWire topology, multi-output sessions, loopback routes, and scene
 * profiles decoupled from subprocess formats and GTK3 widgets.
 */
#ifndef SOUNDDECK_SHARED_MODELS_H
#define SOUNDDECK_SHARED_MODELS_H

#include <stdbool.h>
#include <stdint.h>
#include "constants.h"

typedef enum {
    SD_DEVICE_SINK = 0,
    SD_DEVICE_SOURCE = 1
} SdDeviceKind;

typedef enum {
    SD_STREAM_PLAYBACK = 0,
    SD_STREAM_CAPTURE = 1
} SdStreamKind;

typedef enum {
    SD_LOOPBACK_SOURCE_MODULE = 0,
    SD_LOOPBACK_STREAM_PWLINK = 1
} SdLoopbackKind;

typedef struct {
    int id;
    int node_id;
    char name[SD_MAX_NAME_LEN];
    char direction[16]; /* "in" or "out" */
    char channel[16];   /* "FL", "FR", "MONO", etc. */
} SdAudioPort;

typedef struct {
    int node_id;
    int serial;
    SdDeviceKind kind;
    char name[SD_MAX_NAME_LEN];
    char description[SD_MAX_DESC_LEN];
    bool is_bluetooth;
    bool is_default;
    bool is_virtual;
    double volume;
    bool muted;
} SdAudioDevice;

typedef struct {
    int node_id;
    int serial;
    SdStreamKind kind;
    char name[SD_MAX_NAME_LEN];
    char app_name[SD_MAX_NAME_LEN];
    char media_name[SD_MAX_DESC_LEN];
    int target_node_id;
    char target_sink_name[SD_MAX_NAME_LEN];
    double volume;
    bool muted;
} SdAudioStream;

typedef struct {
    char sink_name[SD_MAX_NAME_LEN];
    int delay_ms;
    int loopback_pid;
} SdCombineMember;

typedef struct {
    bool active;
    int null_sink_module_id;
    char previous_default_sink[SD_MAX_NAME_LEN];
    int member_count;
    SdCombineMember members[SD_MAX_COMBINE_MEMBERS];
} SdCombineSession;

typedef struct {
    int route_id;
    SdLoopbackKind kind;
    int source_node_id;
    char source_name[SD_MAX_NAME_LEN];
    char target_sink_name[SD_MAX_NAME_LEN];
    int module_id;
    int link_count;
    int link_out_ports[8];
    int link_in_ports[8];
} SdLoopbackRoute;

typedef struct {
    char name[SD_MAX_NAME_LEN];
    char default_sink[SD_MAX_NAME_LEN];
    char auto_apply_bt_device[SD_MAX_NAME_LEN];
    bool multi_output_enabled;
    int member_count;
    SdCombineMember members[SD_MAX_COMBINE_MEMBERS];
} SdRoutingProfile;

typedef struct {
    char device_name[SD_MAX_NAME_LEN];
    char color[24]; /* "auto", "blue", "purple", "green", "amber", "red", "teal" */
} SdDeviceColor;

typedef struct {
    int schema_version;
    char ui_layout[16]; /* "list" or "grid" */
    char card_style[16]; /* "tinted" or "accent" */
    bool prevent_ducking;
    int color_count;
    SdDeviceColor device_colors[SD_MAX_DEVICES];
    int priority_count;
    char priority_order[SD_MAX_DEVICES][SD_MAX_NAME_LEN];
    int profile_count;
    SdRoutingProfile profiles[SD_MAX_PROFILES];
} SdProfileConfig;

typedef struct {
    int device_count;
    SdAudioDevice devices[SD_MAX_DEVICES];
    int stream_count;
    SdAudioStream streams[SD_MAX_STREAMS];
    char default_sink_name[SD_MAX_NAME_LEN];
    char default_source_name[SD_MAX_NAME_LEN];
    SdCombineSession combine;
    int loopback_count;
    SdLoopbackRoute loopbacks[SD_MAX_LOOPBACKS];
} SdAudioSnapshot;

/**
 * @brief Clamps a volume scalar to [SD_MIN_VOLUME, SD_MAX_VOLUME].
 * [WHY] Prevents PipeWire distortion or negative volume errors from CLI/UI input.
 */
static inline double sd_clamp_volume(double vol) {
    if (vol < SD_MIN_VOLUME) return SD_MIN_VOLUME;
    if (vol > SD_MAX_VOLUME) return SD_MAX_VOLUME;
    return vol;
}

/**
 * @brief Clamps a multi-output delay offset to [0, SD_MAX_DELAY_OFFSET_MS].
 * [WHY] Bounds pw-loopback delay buffers to safe real-time limits.
 */
static inline int sd_clamp_delay_ms(int ms) {
    if (ms < SD_MIN_DELAY_OFFSET_MS) return SD_MIN_DELAY_OFFSET_MS;
    if (ms > SD_MAX_DELAY_OFFSET_MS) return SD_MAX_DELAY_OFFSET_MS;
    return ms;
}

#endif /* SOUNDDECK_SHARED_MODELS_H */
