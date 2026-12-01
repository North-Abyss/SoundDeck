# SoundDeck

**SoundDeck** is a lightweight native Linux **C11 + PipeWire + GTK3** audio router, multi-output millisecond delay synchronizer, GNOME/KDE Top-Bar Quick-Switch companion, and Bluetooth profile daemon — built to work seamlessly alongside **`qpwgraph`**.

Instead of wrestling with node-graph wires just to change an app's speaker, fix Bluetooth audio echo, or stop notifications from ducking your music, SoundDeck gives you an instant native GNOME interface (plus `--quick`, `--background` Top-Bar `StatusNotifierItem` tray, and `--quit`), a fast terminal CLI (`sounddeck`), and a background daemon (`sounddeckd`).

> **Website & Distro Setup Guide:** [https://north-abyss.github.io/SoundDeck/](https://north-abyss.github.io/SoundDeck/)

---

## One-Paste Linux Install (`curl`)

Copy and paste into any Linux terminal running PipeWire + WirePlumber (`Ubuntu 22.10+`, `Debian 12+`, `Fedora 36+`, `Arch`, `openSUSE Tumbleweed`):

```bash
curl -fsSL https://north-abyss.github.io/SoundDeck/install.sh | bash
```

Optional installer presets:

```bash
# Rootless install into ~/.local/bin (no sudo required)
curl -fsSL https://north-abyss.github.io/SoundDeck/install.sh | bash -s -- --user

# Install and immediately launch Quick-Switch mini player mode
curl -fsSL https://north-abyss.github.io/SoundDeck/install.sh | bash -s -- --quick

# Install without auto-starting the Top-Bar background tray icon
curl -fsSL https://north-abyss.github.io/SoundDeck/install.sh | bash -s -- --no-tray

# Clean uninstall
curl -fsSL https://north-abyss.github.io/SoundDeck/install.sh | bash -s -- --uninstall
```

---

## Features

- **Top-Bar Quick-Switch Companion & Apps Routing (Tab 1):**
  - **GNOME / KDE Top-Bar Tray (`StatusNotifierItem`):** Registers directly via `GDBus` (`sounddeck-ui --background`, auto-enabled by `install.sh` + `~/.config/autostart/sounddeck-tray.desktop`). Left-click opens the compact **Quick-Switch** mini player (`sounddeck-ui --quick`), and the menu provides instant access to the full mixer or clean quit (`sounddeck-ui --quit`).
  - Per-stream output selector (`GtkComboBox`), mute toggle, and `0–150%` volume sliders.
  - **Precision Sliders:** Smooth `1%` drag with gentle snap detents at **`100%`** and **`150%`**, plus **`Ctrl` + drag/scroll** for exact **`5%` multiples** (`5, 10, 15, ...`).
  - **Collapsible Drawers:** Fold/unfold **Outputs** and **Microphones & Inputs** cleanly.
  - **Loopback / Feedback Routing:** Route any playback app (`pw-link` by port ID) or microphone (`pactl load-module module-loopback`) to an additional output sink.
- **Echo-Free Multi-Output Share (Tab 2):**
  - Stream audio simultaneously to **2+ outputs** (e.g., Built-in Speakers + Bluetooth headphones, or multiple Bluetooth devices).
  - Creates a virtual `sounddeck_multi_out` sink and spawns per-speaker **`pw-loopback --delay=<sec>`** (`--capture-props '{"stream.capture.sink":true}'`) workers with **`0–500 ms`** delay sliders (`Ctrl` snaps to `25 ms`) so faster wired speakers wait for Bluetooth without echo.
  - Moves active playback streams automatically and cleans up virtual sinks/links on disable or daemon exit.
- **Color-Coded Grid vs. List Layout & Preferences (Tab 3):**
  - Switch anytime between **List View** and **Color-Coded Compact Grid View** (`GtkFlowBox` vertical tiles) persisted in `~/.config/sounddeck/profiles.json`.
  - **Calendar-style Color Indicators:** Wired Speakers (Blue), Bluetooth (Purple), Multi-Output (Green), Mics (Amber) — active apps inherit their target speaker's color stripe.
  - **Prevent Notification Volume Ducking:** One-click toggle (`wpctl settings linking.role-based.duck-level 1.0`) so Firefox/GNOME alerts stop dimming YouTube or music playback.
  - **Fallback Priority & Scene Profiles:** Ranked speaker fallback list + 1-click saved scene profiles with optional **auto-apply when a Bluetooth device connects**.
- **Works Alongside `qpwgraph` & Auto-Refreshes Live:**
  - Background `pactl subscribe` monitor updates the UI automatically when apps start/stop or Bluetooth devices connect/disconnect, while keeping all IPC off the GTK main thread (`GTask`) for zero freezes.

---

## Screenshots

|                Apps & Routing (Color-Coded Cards)                |                   Echo-Free Multi-Output Delay Sync                   |                    Priority, Grid & Scene Profiles                     |
| :--------------------------------------------------------------: | :-------------------------------------------------------------------: | :--------------------------------------------------------------------: |
| ![SoundDeck Apps and Routing](docs/assets/sounddeck-routing.png) | ![SoundDeck Multi-Output Delay Sync](docs/assets/sounddeck-multi.png) | ![SoundDeck Priority and Profiles](docs/assets/sounddeck-profiles.png) |

---

## Quick Start (Build from Source)

### Dependencies (Ubuntu / Debian)

```bash
sudo apt install build-essential cmake pkg-config libgtk-3-dev pipewire-bin wireplumber pulseaudio-utils
```

### Build, Test & Run

```bash
./run.sh --test     # Compile and run CTest + script unit suites
./run.sh --build    # Build Release binaries (sounddeckd, sounddeck, sounddeck-ui)
./run.sh --dev      # Start sounddeckd + launch GTK3 UI
```

### Build & Install `.deb` / Portable `.tar.gz`

```bash
./run.sh --package linux
sudo apt install ./dist/sounddeck_1.1.0_amd64.deb
```

Pre-built **`.deb`**, **`.rpm`**, and **`.tar.gz`** archives are also published on [GitHub Releases](https://github.com/North-Abyss/SoundDeck/releases).

---

## Linux Distro & Desktop Compatibility

SoundDeck works on any Linux distribution running **PipeWire + WirePlumber + `pipewire-pulse`**:

| Distribution                                                | Package / Install Method                                                   | Status        |
| :---------------------------------------------------------- | :------------------------------------------------------------------------- | :------------ |
| **Ubuntu 22.10+ / Debian 12+ / Pop!\_OS / Mint 22+**        | `.deb` via `install.sh` or `sudo apt install ./sounddeck_*.deb`            | Supported     |
| **Fedora 36+ / RHEL / openSUSE Tumbleweed**                 | `.rpm` via `install.sh` or `sudo dnf install ./sounddeck-*.rpm`            | Supported     |
| **Arch / Manjaro / EndeavourOS / Void / NixOS**             | `install.sh` portable `.tar.gz` or `cmake -B build && cmake --build build` | Supported     |
| **Older PulseAudio-only distros (Ubuntu 20.04, Debian 11)** | Missing `pw-dump`, `wpctl`, `pw-loopback`                                  | Not supported |

### Desktop Environments (Wayland & X11)

- **GNOME / Ubuntu (Yaru / Adwaita):** Inherits your active light or dark GTK3 theme natively; shows Top-Bar Quick-Switch icon via Ubuntu AppIndicators (`ubuntu-appindicators@ubuntu.com`).
- **KDE Plasma:** Automatically styled by `breeze-gtk` (Wayland & X11) with full System Tray SNI integration.
- **XFCE, Cinnamon, MATE, Budgie, LXQt:** Full native GTK3 & StatusNotifierItem tray integration.
- **Sway, Hyprland, i3, COSMIC:** Runs cleanly on Wayland/XWayland (`waybar` tray compatible), and the `sounddeck` CLI works headless with zero GUI dependencies.

---

## CLI Cheat Sheet (`sounddeck`)

`sounddeck` communicates with `sounddeckd` over `$XDG_RUNTIME_DIR/sounddeck.sock` (auto-starting the daemon when needed):

```bash
sounddeck status
sounddeck vol mpv 85
sounddeck mute Firefox on
sounddeck route mpv alsa_output.pci-0000_00_1f.3.analog-stereo
sounddeck multi alsa_output.pci-0000_00_1f.3.analog-stereo:220 bluez_output.41:42:A1:23:DE:57:0
sounddeck multi off
sounddeck profile save DualBT bluez_output.41:42:A1:23:DE:57
sounddeck profile load DualBT
sounddeck priority set bluez_output.41:42:A1:23:DE:57 alsa_output.pci-0000_00_1f.3.analog-stereo
```

---

## Architecture

```text
src/
├── shared/                 # Pure DTOs (models.h), limits (constants.h), zero-dep JSON (sd_json.c)
├── integrations/pipewire/  # PipeWire ACL: pw-dump/pactl parser, wpctl/pw-link router, pw-loopback combine
├── backend/                # sounddeckd Unix socket server, pactl subscribe monitor, atomic profiles.json
├── frontend/
│   ├── cli/                # sounddeck CLI
│   └── gui/                # Non-blocking GTask GTK3 UI (ui_window.c, tray_icon.c, ipc_client.c, --quick/--background)
└── themes/tokens/          # Semantic GTK3 CSS + Calendar color accents (gtk_semantic.css)
```

### Automated UI Verification (`broadwayd`)

```bash
./scripts/dev/verify_ui.sh           # Launches GTK3 Broadway HTML5 backend against an isolated mock daemon
./scripts/dev/verify_ui.sh --quick   # Verifies Quick-Switch mini player layout
```

---

## License

MIT — see [LICENSE](LICENSE).
