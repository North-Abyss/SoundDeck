/**
 * @file parser.h
 * @brief PipeWire pw-dump + pactl JSON Anti-Corruption Layer parser.
 *
 * [WHY]
 * Isolates PipeWire 1.6.2 / WirePlumber 0.5.13 JSON schema quirks (Internal
 * BlueZ nodes, id vs serial, AVRCP perceptual volume) from backend and UI.
 */
#ifndef SOUNDDECK_INTEGRATIONS_PW_PARSER_H
#define SOUNDDECK_INTEGRATIONS_PW_PARSER_H

#include "models.h"

typedef struct {
    int count;
    SdAudioPort items[SD_MAX_PORTS];
} SdPortList;

/**
 * @brief Parses pw-dump and optional pactl JSON dumps into an SdAudioSnapshot.
 */
bool sd_parse_pw_snapshot(
    const char *pw_dump_json,
    const char *pactl_sinks_json,
    const char *pactl_sources_json,
    const char *pactl_sink_inputs_json,
    const char *pactl_source_outputs_json,
    SdAudioSnapshot *out_snap,
    SdPortList *out_ports
);

/**
 * @brief Parses `wpctl get-volume <id>` output ("Volume: 0.28 [MUTED]").
 */
bool sd_parse_wpctl_volume(const char *output, double *out_vol, bool *out_muted);

#endif /* SOUNDDECK_INTEGRATIONS_PW_PARSER_H */
