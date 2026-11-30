/**
 * @file constants.h
 * @brief Domain constants and limits for SoundDeck.
 *
 * [WHY]
 * Centralizes PipeWire class filters, volume/delay limits, and XDG storage
 * names so no magic literals appear across parser, daemon, CLI, or UI layers.
 */
#ifndef SOUNDDECK_SHARED_CONSTANTS_H
#define SOUNDDECK_SHARED_CONSTANTS_H

#define SD_VERSION_STRING        "1.0.0"

/* PipeWire media classes and internal node filters */
#define SD_PW_CLASS_SINK         "Audio/Sink"
#define SD_PW_CLASS_SOURCE       "Audio/Source"
#define SD_PW_CLASS_STREAM_OUT   "Stream/Output/Audio"
#define SD_PW_CLASS_STREAM_IN    "Stream/Input/Audio"
#define SD_PW_INTERNAL_SUFFIX    "/Internal"
#define SD_PW_TYPE_NODE          "PipeWire:Interface:Node"
#define SD_PW_TYPE_PORT          "PipeWire:Interface:Port"
#define SD_PW_TYPE_LINK          "PipeWire:Interface:Link"
#define SD_PW_TYPE_METADATA      "PipeWire:Interface:Metadata"

/* Bluetooth detection markers */
#define SD_BLUEZ_API_NAME        "bluez5"
#define SD_BLUEZ_OUTPUT_PREFIX   "bluez_output."
#define SD_BLUEZ_INPUT_PREFIX    "bluez_input."

/* Virtual multi-output bus identity */
#define SD_COMBINE_SINK_NAME     "sounddeck_multi_out"
#define SD_COMBINE_SINK_DESC     "SoundDeck_Multi_Output"

/* Safety limits & defaults */
#define SD_MIN_COMBINE_TARGETS   2
#define SD_MAX_COMBINE_MEMBERS   16
#define SD_MAX_DELAY_OFFSET_MS   500
#define SD_MIN_DELAY_OFFSET_MS   0
#define SD_DEFAULT_LOOPBACK_MS   40
#define SD_MIN_VOLUME            0.0
#define SD_MAX_VOLUME            1.5
#define SD_MONITOR_DEBOUNCE_MS   200

/* Array sizing limits */
#define SD_MAX_NAME_LEN          160
#define SD_MAX_DESC_LEN          256
#define SD_MAX_DEVICES           64
#define SD_MAX_STREAMS           128
#define SD_MAX_PORTS             512
#define SD_MAX_LINKS             512
#define SD_MAX_LOOPBACKS         32
#define SD_MAX_PROFILES          32

/* Config and IPC locations */
#define SD_CONFIG_APP_DIR        "sounddeck"
#define SD_PROFILES_FILENAME     "profiles.json"
#define SD_PROFILE_SCHEMA_VER    1
#define SD_SOCKET_FILENAME       "sounddeck.sock"

#endif /* SOUNDDECK_SHARED_CONSTANTS_H */
