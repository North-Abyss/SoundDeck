/**
 * @file test_combine_and_profiles.c
 * @brief Unit tests for multi-output delay combine, rollback, profiles, and BT
 * rules.
 *
 * [WHY]
 * Verifies Spec 01 & Spec 02 using a deterministic mock SdCmdRunner so every
 * failure rollback, delay update, and Bluetooth precedence rule is proven safe.
 */
#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "combine.h"
#include "daemon.h"
#include "profile_store.h"
#include "sd_autostart.h"

typedef struct {
  char *pw_dump;
  char *pactl_sinks;
  bool fail_second_spawn;
  int spawn_count;
  int stop_count;
  int unload_count;
  int move_count;
  int last_default_node;
  char last_default_name[SD_MAX_NAME_LEN];
  char last_delay_arg[32];
  char last_capture_arg[SD_MAX_NAME_LEN];
  char last_capture_props[128];
  char last_move_target[SD_MAX_NAME_LEN];
} MockCtx;

static char *read_file_str(const char *path) {
  FILE *f = fopen(path, "rb");
  assert(f != NULL);
  fseek(f, 0, SEEK_END);
  long sz = ftell(f);
  fseek(f, 0, SEEK_SET);
  char *b = malloc((size_t)sz + 1);
  assert(b != NULL);
  size_t n = fread(b, 1, (size_t)sz, f);
  b[n] = '\0';
  fclose(f);
  return b;
}

static int mock_run(void *vctx, const char *const argv[], char *out,
                    size_t cap) {
  MockCtx *m = (MockCtx *)vctx;
  if (strcmp(argv[0], "pw-dump") == 0) {
    snprintf(out, cap, "%s", m->pw_dump);
    return 0;
  }
  if (strcmp(argv[0], "pactl") == 0 && strcmp(argv[1], "-f") == 0) {
    if (strcmp(argv[4], "sinks") == 0)
      snprintf(out, cap, "%s", m->pactl_sinks);
    else
      snprintf(out, cap, "[]");
    return 0;
  }
  if (strcmp(argv[0], "pactl") == 0 && strcmp(argv[1], "load-module") == 0) {
    if (out && cap > 0)
      snprintf(out, cap, "77\n");
    return 0;
  }
  if (strcmp(argv[0], "pactl") == 0 && strcmp(argv[1], "unload-module") == 0) {
    m->unload_count++;
    return 0;
  }
  if (strcmp(argv[0], "pactl") == 0 &&
      strcmp(argv[1], "set-default-sink") == 0) {
    snprintf(m->last_default_name, sizeof(m->last_default_name), "%s", argv[2]);
    return 0;
  }
  if (strcmp(argv[0], "pactl") == 0 &&
      strcmp(argv[1], "move-sink-input") == 0) {
    m->move_count++;
    snprintf(m->last_move_target, sizeof(m->last_move_target), "%s", argv[3]);
    return 0;
  }
  if (strcmp(argv[0], "wpctl") == 0 && strcmp(argv[1], "set-default") == 0) {
    m->last_default_node = atoi(argv[2]);
    return 0;
  }
  return 0;
}

static int mock_spawn(void *vctx, const char *const argv[]) {
  MockCtx *m = (MockCtx *)vctx;
  m->spawn_count++;
  for (int i = 0; argv[i]; i++) {
    if (strcmp(argv[i], "--delay") == 0 && argv[i + 1]) {
      snprintf(m->last_delay_arg, sizeof(m->last_delay_arg), "%s", argv[i + 1]);
    } else if (strcmp(argv[i], "--capture") == 0 && argv[i + 1]) {
      snprintf(m->last_capture_arg, sizeof(m->last_capture_arg), "%s",
               argv[i + 1]);
    } else if (strcmp(argv[i], "--capture-props") == 0 && argv[i + 1]) {
      snprintf(m->last_capture_props, sizeof(m->last_capture_props), "%s",
               argv[i + 1]);
    }
  }
  if (m->fail_second_spawn && m->spawn_count == 2)
    return -1;
  return 1000 + m->spawn_count;
}

static int mock_stop(void *vctx, int pid) {
  (void)pid;
  MockCtx *m = (MockCtx *)vctx;
  m->stop_count++;
  return 0;
}

int main(void) {
  MockCtx m = {0};
  m.pw_dump = read_file_str(FIXTURE_DIR "/pw_dump_sample.json");
  m.pactl_sinks = read_file_str(FIXTURE_DIR "/pactl_sinks_sample.json");
  SdCmdRunner runner = {
      .ctx = &m, .run = mock_run, .spawn = mock_spawn, .stop_pid = mock_stop};

  /* 1. Reject fewer than 2 combine targets */
  SdCombineSession sess = {0};
  SdCombineMember one[1] = {
      {.sink_name = "alsa_output.pci-0000_00_1f.3.analog-stereo",
       .delay_ms = 200}};
  assert(sd_combine_enable(&runner, one, 1,
                           "alsa_output.pci-0000_00_1f.3.analog-stereo",
                           &sess) == false);

  /* 2. Rollback cleanly if second pw-loopback spawn fails */
  SdCombineMember two[2] = {
      {.sink_name = "alsa_output.pci-0000_00_1f.3.analog-stereo",
       .delay_ms = 220},
      {.sink_name = "bluez_output.41:42:A1:23:DE:57", .delay_ms = 0}};
  m.fail_second_spawn = true;
  assert(sd_combine_enable(&runner, two, 2,
                           "alsa_output.pci-0000_00_1f.3.analog-stereo",
                           &sess) == false);
  assert(m.stop_count == 1 && m.unload_count == 1 && sess.active == false);

  /* 3. Enable succeed, live delay update reloads only that member, disable
   * restores default */
  m.fail_second_spawn = false;
  m.spawn_count = 0;
  m.stop_count = 0;
  m.unload_count = 0;
  assert(sd_combine_enable(&runner, two, 2,
                           "alsa_output.pci-0000_00_1f.3.analog-stereo",
                           &sess) == true);
  assert(sess.active == true && sess.member_count == 2);
  assert(strcmp(m.last_capture_arg, SD_COMBINE_SINK_NAME) == 0);
  assert(strstr(m.last_capture_props, "stream.capture.sink") != NULL);
  assert(strcmp(m.last_default_name, SD_COMBINE_SINK_NAME) == 0);
  assert(sd_combine_update_delay(&runner, &sess,
                                 "alsa_output.pci-0000_00_1f.3.analog-stereo",
                                 999) == true);
  assert(strcmp(m.last_delay_arg, "0.500") == 0); /* Clamped to 500ms */
  assert(m.stop_count == 1);
  assert(sd_combine_disable(&runner, &sess) == true);
  assert(strcmp(m.last_default_name,
                "alsa_output.pci-0000_00_1f.3.analog-stereo") == 0);
  assert(m.unload_count == 1 && m.stop_count == 3);

  /* 4. Atomic ProfileStore roundtrip & corrupt JSON resilience */
  char cfg_path[256];
  snprintf(cfg_path, sizeof(cfg_path), "/tmp/sounddeck_test_%d.json",
           (int)getpid());
  unlink(cfg_path);

  SdDaemonState st;
  assert(sd_daemon_init(&st, &runner, cfg_path) == true);

  /* Save priority & scene profile via daemon JSON IPC */
  char *r1 = sd_daemon_handle_json(
      &st, "{\"cmd\":\"priority_set\",\"priority_order\":[\"alsa_output.pci-"
           "0000_00_1f.3.analog-stereo\",\"bluez_output.41:42:A1:23:DE:57\"]}");
  assert(strstr(r1, "\"ok\":true") != NULL);
  free(r1);

  char *r2 = sd_daemon_handle_json(&st, "{\"cmd\":\"priority_apply\"}");
  assert(strstr(r2, "\"ok\":true") != NULL && m.last_default_node == 57);
  free(r2);

  char *r3 = sd_daemon_handle_json(
      &st, "{\"cmd\":\"multi_enable\",\"members\":[{\"sink_name\":\"alsa_"
           "output.pci-0000_00_1f.3.analog-stereo\",\"delay_ms\":240},{\"sink_"
           "name\":\"bluez_output.41:42:A1:23:DE:57\",\"delay_ms\":0}]}");
  assert(strstr(r3, "\"ok\":true") != NULL);
  assert(m.move_count >= 1 &&
         strcmp(m.last_move_target, SD_COMBINE_SINK_NAME) == 0);
  free(r3);

  /* Live-adding a 3rd Bluetooth device while Multi-Output is active preserves previous_default_sink */
  char expected_prev[SD_MAX_NAME_LEN];
  snprintf(expected_prev, sizeof(expected_prev), "%s",
           st.combine.previous_default_sink);
  assert(expected_prev[0] != '\0');
  char *r3b = sd_daemon_handle_json(
      &st, "{\"cmd\":\"multi_enable\",\"members\":[{\"sink_name\":\"alsa_"
           "output.pci-0000_00_1f.3.analog-stereo\",\"delay_ms\":240},{\"sink_"
           "name\":\"bluez_output.41:42:A1:23:DE:57\",\"delay_ms\":0},{\"sink_"
           "name\":\"bluez_output.AA:BB:CC:DD:EE:FF\",\"delay_ms\":0}]}");
  assert(strstr(r3b, "\"ok\":true") != NULL);
  assert(st.combine.member_count == 3);
  assert(strcmp(st.combine.previous_default_sink, expected_prev) == 0);
  free(r3b);

  /* Restore 2-member combine for profile_save assertion below */
  char *r3c = sd_daemon_handle_json(
      &st, "{\"cmd\":\"multi_enable\",\"members\":[{\"sink_name\":\"alsa_"
           "output.pci-0000_00_1f.3.analog-stereo\",\"delay_ms\":240},{\"sink_"
           "name\":\"bluez_output.41:42:A1:23:DE:57\",\"delay_ms\":0}]}");
  assert(strstr(r3c, "\"ok\":true") != NULL);
  free(r3c);

  char *rseq = sd_daemon_handle_json(&st, "{\"cmd\":\"seq\"}");
  assert(strstr(rseq, "\"seq\":4") != NULL);
  free(rseq);

  char *rlogs = sd_daemon_handle_json(&st, "{\"cmd\":\"logs\"}");
  assert(strstr(rlogs, "\"ok\":true") != NULL &&
         strstr(rlogs, "multi_enable") != NULL);
  free(rlogs);

  char *r4 = sd_daemon_handle_json(
      &st, "{\"cmd\":\"profile_save\",\"name\":\"DualBT\",\"auto_apply_bt_"
           "device\":\"bluez_output.41:42:A1:23:DE:57\"}");
  assert(strstr(r4, "\"ok\":true") != NULL);
  free(r4);

  char *r5 = sd_daemon_handle_json(
      &st, "{\"cmd\":\"set_prefs\",\"ui_layout\":\"grid\",\"card_style\":"
           "\"tinted\",\"color_device\":\"bluez_output.41:42:A1:23:DE:57\","
           "\"color_value\":\"teal\",\"prevent_ducking\":true}");
  assert(strstr(r5, "\"ok\":true") != NULL);
  free(r5);

  /* Reload from disk and verify profile + prefs persisted */
  SdProfileConfig loaded;
  assert(sd_profile_load(cfg_path, &loaded) == true);
  assert(strcmp(loaded.ui_layout, "grid") == 0 &&
         strcmp(loaded.card_style, "tinted") == 0 &&
         loaded.prevent_ducking == true);
  assert(loaded.color_count == 1 &&
         strcmp(loaded.device_colors[0].color, "teal") == 0);
  assert(loaded.priority_count == 2 && loaded.profile_count == 1);
  assert(loaded.profiles[0].multi_output_enabled == true &&
         loaded.profiles[0].member_count == 2);
  assert(loaded.profiles[0].members[0].delay_ms == 240);

  /* Simulate BT disconnect -> reconnect auto-apply precedence over priority */
  sd_daemon_cleanup(&st);
  st.prev_bt_count = 0; /* Pretend P9 was not previously connected */
  assert(sd_daemon_on_topology_event(&st) == true);
  assert(st.combine.active ==
         true); /* DualBT profile won over priority_order! */

  sd_daemon_cleanup(&st);
  unlink(cfg_path);

  /* 5. XDG autostart enable/disable roundtrip in isolated temp XDG_CONFIG_HOME */
  char xdg_dir[256];
  snprintf(xdg_dir, sizeof(xdg_dir), "/tmp/sounddeck_xdg_%d", (int)getpid());
  setenv("XDG_CONFIG_HOME", xdg_dir, 1);
  assert(sd_autostart_set(true, false) == true);
  assert(sd_autostart_is_enabled() == true);
  assert(sd_autostart_set(false, false) == true);
  assert(sd_autostart_is_enabled() == false);
  char desktop_path[512];
  if (sd_autostart_desktop_path(desktop_path, sizeof(desktop_path))) unlink(desktop_path);
  rmdir("/tmp"); /* no-op if non-empty */

  free(m.pw_dump);
  free(m.pactl_sinks);
  printf("test_combine_and_profiles: ALL PASSED\n");
  return 0;
}
