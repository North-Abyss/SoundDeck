/**
 * @file test_pipewire_parser.c
 * @brief Unit tests for PipeWire JSON parsing, BlueZ filtering, and ports.
 *
 * [WHY]
 * Enforces Spec 01 contracts against realistic PipeWire 1.6.2 + pactl JSON
 * fixtures before integrating live subprocess execution.
 */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "models.h"
#include "parser.h"

static char *read_fixture(const char *path) {
    FILE *f = fopen(path, "rb");
    assert(f != NULL);
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *buf = malloc((size_t)sz + 1);
    assert(buf != NULL);
    size_t n = fread(buf, 1, (size_t)sz, f);
    buf[n] = '\0';
    fclose(f);
    return buf;
}

static const SdAudioDevice *find_dev(const SdAudioSnapshot *s, const char *name) {
    for (int i = 0; i < s->device_count; i++) {
        if (strcmp(s->devices[i].name, name) == 0) return &s->devices[i];
    }
    return NULL;
}

int main(void) {
    char *pw = read_fixture(FIXTURE_DIR "/pw_dump_sample.json");
    char *psinks = read_fixture(FIXTURE_DIR "/pactl_sinks_sample.json");
    char *pinputs = read_fixture(FIXTURE_DIR "/pactl_sink_inputs_sample.json");

    SdAudioSnapshot snap;
    SdPortList ports;
    bool ok = sd_parse_pw_snapshot(pw, psinks, NULL, pinputs, NULL, &snap, &ports);
    assert(ok == true);

    /* Internal nodes 96 and 99 must be filtered out: 3 sinks + 1 source = 4 devices */
    assert(snap.device_count == 4);
    assert(find_dev(&snap, "bluez_output.41_42_A1_23_DE_57.1") == NULL);

    /* Both Bluetooth devices P9 and WH-1000XM5 must be detected concurrently */
    const SdAudioDevice *p9 = find_dev(&snap, "bluez_output.41:42:A1:23:DE:57");
    const SdAudioDevice *xm5 = find_dev(&snap, "bluez_output.AA:BB:CC:11:22:33");
    const SdAudioDevice *alsa = find_dev(&snap, "alsa_output.pci-0000_00_1f.3.analog-stereo");
    assert(p9 != NULL && p9->is_bluetooth == true && p9->is_default == true);
    assert(xm5 != NULL && xm5->is_bluetooth == true && xm5->muted == true);
    assert(alsa != NULL && alsa->is_bluetooth == false && alsa->is_default == false);

    /* pactl AVRCP perceptual volume (0.28) overrides pw-dump Props (1.0) */
    assert(fabs(p9->volume - 0.28) < 0.01);
    assert(fabs(alsa->volume - 0.76) < 0.01);
    assert(fabs(xm5->volume - 0.65) < 0.01);

    /* mpv stream preserves node_id=118, serial=1201, target P9, and 0.85 volume */
    assert(snap.stream_count == 1);
    assert(snap.streams[0].node_id == 118);
    assert(snap.streams[0].serial == 1201);
    assert(snap.streams[0].target_node_id == 100);
    assert(strcmp(snap.streams[0].target_sink_name, "bluez_output.41:42:A1:23:DE:57") == 0);
    assert(fabs(snap.streams[0].volume - 0.85) < 0.01);

    /* Ports parsed cleanly */
    assert(ports.count == 4);

    /* wpctl output parser */
    double wvol = 0.0;
    bool wmuted = false;
    assert(sd_parse_wpctl_volume("Volume: 0.28 [MUTED]\n", &wvol, &wmuted));
    assert(fabs(wvol - 0.28) < 0.001 && wmuted == true);

    /* DTO clamping checks */
    assert(sd_clamp_volume(2.5) == 1.5);
    assert(sd_clamp_volume(-0.2) == 0.0);
    assert(sd_clamp_delay_ms(999) == 500);
    assert(sd_clamp_delay_ms(-5) == 0);

    free(pw);
    free(psinks);
    free(pinputs);
    printf("test_pipewire_parser: ALL PASSED\n");
    return 0;
}
