/**
 * @file combine.h
 * @brief Multi-Output virtual bus and pw-loopback per-device delay controller.
 *
 * [WHY]
 * Uses a null-sink bus plus individual `pw-loopback --delay=<sec>` workers
 * so wired speakers can wait for slower Bluetooth headphones without echo.
 */
#ifndef SOUNDDECK_INTEGRATIONS_PW_COMBINE_H
#define SOUNDDECK_INTEGRATIONS_PW_COMBINE_H

#include "models.h"
#include "router.h"

bool sd_combine_enable(
    const SdCmdRunner *runner,
    const SdCombineMember *members,
    int member_count,
    const char *previous_default_sink,
    SdCombineSession *out_session
);

bool sd_combine_update_delay(
    const SdCmdRunner *runner,
    SdCombineSession *session,
    const char *sink_name,
    int delay_ms
);

bool sd_combine_disable(
    const SdCmdRunner *runner,
    SdCombineSession *session
);

#endif /* SOUNDDECK_INTEGRATIONS_PW_COMBINE_H */
