# Changelog — SoundDeck

All notable changes to **SoundDeck** are documented in this file.
Format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

---

## [v1.0.0] - 2026-11-30

First stable public release of **SoundDeck** — a lightweight native Linux **C11 + PipeWire + GTK3** audio router, multi-output delay synchronizer, CLI, and profile daemon built to complement `qpwgraph`.

### Added
- **Apps & Routing (Tab 1):** Per-stream sink dropdown, mute toggle, `0–150%` sliders with `100%`/`150%` snap detents, **`Ctrl` + drag/scroll** `5%` step snapping, smooth page wheel scrolling (`GtkScrolledWindow` forwarding), collapsible **Outputs** and **Microphones & Inputs** drawers, and single-app (`pw-link`) / microphone (`module-loopback`) feedback routing.
- **Echo-Free Multi-Output Share (Tab 2):** Virtual `sounddeck_multi_out` null sink + per-speaker `pw-loopback --delay` (`--capture-props '{"stream.capture.sink":true}'`) with `0–500 ms` delay sliders (`Ctrl` snaps `25 ms`), automatic active playback stream migration, and clean teardown on disable or daemon exit.
- **Preferences, Priority & Profiles (Tab 3):**
  - Switchable **List View** and **Color-Coded Compact Grid View** (`GtkFlowBox`).
  - **Tinted Alpha-Blend Fill + Strong Border** vs. **Left Accent Stripe** card modes.
  - **Assignable Per-Device Colors** (`Auto`, `Blue`, `Purple`, `Green`, `Amber`, `Red`, `Teal`) inherited automatically by routed app streams.
  - **Prevent Notification Volume Ducking** toggle (`wpctl settings linking.role-based.duck-level 1.0`).
  - Ranked fallback speaker priority order and 1-click saved scene profiles with optional Bluetooth auto-apply (`~/.config/sounddeck/profiles.json`).
- **Background Daemon & CLI (`sounddeckd` & `sounddeck`):** Non-blocking `GTask` Unix socket IPC, live `pactl subscribe` auto-refresh (`topology_seq`), and full terminal CLI control.
- **Multi-Distro Packaging & CI/CD:** CMake + CPack `.deb`, `.rpm`, and portable `.tar.gz` targets, systemd user service (`sounddeckd.service`), desktop entry (`sounddeck.desktop`), and GitHub Actions CI + Release workflows.
