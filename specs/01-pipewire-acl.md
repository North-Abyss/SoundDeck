# Spec 01: PipeWire Anti-Corruption Layer (ACL)

## 1. Scope & Target Files
- `src/shared/constants.h`, `src/shared/models.h`
- `src/integrations/pipewire/parser.h`, `src/integrations/pipewire/parser.c`
- `src/integrations/pipewire/router.h`, `src/integrations/pipewire/router.c`
- `src/integrations/pipewire/combine.h`, `src/integrations/pipewire/combine.c`
- `tests/unit/test_pipewire_parser.c`, `tests/unit/test_combine_and_profiles.c`

## 2. Parsing Contracts (`pw-dump` + `pactl -f json`)
- Exclude nodes whose `media.class` ends with `/Internal` (WirePlumber BlueZ helpers).
- Exclude `sounddeck_multi_out` from physical target sink lists.
- Track both PipeWire `node_id` (for `wpctl`) and `object.serial` (for `pactl`).
- Detect Bluetooth endpoints via `device.api == "bluez5"` OR `node.name` prefix `bluez_output.` / `bluez_input.` (supports 2+ BT devices concurrently).
- Enrich device/stream perceptual `volume` (`0.0..1.5`) and `muted` state from `pactl -f json list sinks|sources|sink-inputs|source-outputs`, falling back to `pw-dump` `Props` when absent.
- Resolve each `AudioStream`'s `target_node_id` and `target_sink_name` from `PipeWire:Interface:Link` objects (`output-node-id` -> `input-node-id`), and defaults from `Metadata` (`default.audio.sink` / `default.audio.source`).

## 3. Control & Multi-Output Delay Contracts
- Volume/Mute/Default: `wpctl set-volume <node_id> <0.00..1.50>`, `wpctl set-mute <node_id> <1|0>`, `wpctl set-default <node_id>`.
- Stream move: `pactl move-sink-input <serial> <sink_name>` (or `move-source-output`).
- Feedback/Loopback:
  - Source -> Sink: `pactl load-module module-loopback source=<src> sink=<dst> latency_msec=40` (unload by module id).
  - App Stream -> Sink: `pw-link <stream_port_id> <sink_port_id>` per channel pair (`pw-link -d` to unlink).
- Multi-Output Combine (`>= 2` sinks, `0..500 ms` delay):
  - `pactl load-module module-null-sink sink_name=sounddeck_multi_out sink_properties=device.description=SoundDeck_Multi_Output`
  - Spawn one `pw-loopback --delay=<sec> --capture=sounddeck_multi_out.monitor --playback=<sink_name>` per member; track PIDs for live single-member reload and guaranteed `SIGTERM`/`waitpid` teardown.

## 4. Test Assertions
1. BlueZ `*/Internal` nodes are excluded; multiple BT sinks (`P9`, `WH-1000XM5`) both parse with `is_bluetooth = true`.
2. `pactl` AVRCP volume (`0.28`) overrides `pw-dump` `Props` (`1.00`).
3. `combine_enable` rejects `< 2` targets, clamps delay `0..500 ms`, and rolls back `null-sink` if any `pw-loopback` fails to spawn.
