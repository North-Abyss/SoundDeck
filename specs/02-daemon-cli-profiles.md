# Spec 02: Daemon, CLI & Profile Persistence

## 1. Scope & Target Files
- `src/backend/profile_store.h`, `src/backend/profile_store.c`
- `src/backend/daemon.h`, `src/backend/daemon.c`, `src/backend/main_daemon.c`
- `src/frontend/cli/main_cli.c`
- `tests/unit/test_combine_and_profiles.c`

## 2. Persistence Contract (`~/.config/sounddeck/profiles.json`)
- Respects `$XDG_CONFIG_HOME` when set; defaults to `$HOME/.config/sounddeck/profiles.json`.
- Atomic writes: write temp file in same directory -> `fsync()` -> `rename()`.
- Corrupt or missing JSON returns clean empty `ProfileConfig` (`schema_version = 1`) without crashing.
- Persists `priority_order[]` (sink names) and `profiles[]` (`name`, `default_sink`, `auto_apply_bt_device`, `multi_output_enabled`, `combine_members[]`, `loopbacks[]`).

## 3. Daemon IPC & Event Loop (`sounddeckd`)
- Unix stream socket at `$XDG_RUNTIME_DIR/sounddeck.sock` (fallback `/tmp/sounddeck-$UID.sock`), single-line JSON request/response (`{"cmd": "...", ...}\n`).
- Commands: `ping`, `snapshot`, `set_volume`, `set_mute`, `set_default`, `move_stream`, `loopback_add`, `loopback_remove`, `multi_enable`, `multi_update_delay`, `multi_disable`, `priority_set`, `priority_apply`, `profile_save`, `profile_load`, `profile_delete`, `shutdown`.
- Monitors `pactl subscribe` in background; on sink add/remove:
  1. If a newly connected Bluetooth sink matches a profile's `auto_apply_bt_device`, apply that profile.
  2. Otherwise evaluate `priority_order` and switch default sink to highest-ranked connected sink.
- On `SIGINT` / `SIGTERM` / `shutdown`, tears down all active `pw-loopback` PIDs, `sounddeck_multi_out`, and `pw-link` feedback routes, restoring the pre-combine default sink.

## 4. CLI (`sounddeck`)
- Talks to `sounddeckd` over Unix socket (auto-starts `sounddeckd --daemon` when `--ensure` or needed), works seamlessly alongside `qpwgraph`:
  - `sounddeck status`
  - `sounddeck vol <id|name> <0..150>` / `sounddeck mute <id|name> <on|off|toggle>`
  - `sounddeck route <stream_id> <sink_name>`
  - `sounddeck multi <sink1:ms> <sink2:ms>...` / `sounddeck multi off`
  - `sounddeck profile list|save|load|delete <name>`
  - `sounddeck priority set <sink1> <sink2>...` / `sounddeck priority apply`
