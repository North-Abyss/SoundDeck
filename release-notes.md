# SoundDeck v1.1.0

**SoundDeck v1.1.0** adds a native **GNOME / KDE / Wayland Top-Bar Quick-Switch tray companion** (`StatusNotifierItem` via pure `GDBus`), `--quick` / `--background` / `--quit` application modes, and a universal **`curl | bash`** Linux installer (`packaging/linux/install.sh`) hosted via GitHub Pages.

### Top-Bar Quick-Switch & Background Tray Companion

- **Zero New Dependencies:** Registers `org.kde.StatusNotifierItem` + `com.canonical.dbusmenu` directly via GLib `GDBus` (`tray_icon.c`), rendering natively in Ubuntu AppIndicators, KDE Plasma, XFCE, and Wayland panels.
- **Instant Mini-Player (`sounddeck-ui --quick`):** Left-clicking the top-bar icon opens the compact Quick-Switch audio control view without disturbing your workspace; closing hides cleanly to the background.
- **Lifecycle Controls:** Supports `--quick` (`-q`), `--background` (`-b`), and `--quit`, plus automatic login tray startup via `~/.config/autostart/sounddeck-tray.desktop` configured by `install.sh` (opt out with `--no-tray`).

### Zero-Overhead One-Paste Linux Installer (`curl | bash`)

```bash
curl -fsSL https://north-abyss.github.io/SoundDeck/install.sh | bash
```

- Auto-detects **Ubuntu/Debian** (`.deb`), **Fedora/RHEL/openSUSE** (`.rpm`), **Arch/Manjaro** (`.tar.gz`), `--user` rootless installs, and `--from-source` fallback.
- Verifies `SHA256SUMS.txt` fail-closed before installation, cleanly replaces running `sounddeck-ui` processes, enables `sounddeckd.service`, and launches the background tray indicator immediately when a GUI session is active.

### Core Audio & PipeWire Features (Included)

- **Apps & Routing (Tab 1):** Per-app speaker routing, `0–150%` sliders (`100%`/`150%` detents, `Ctrl` 5% precision steps), loopback feedback routing, and collapsible Outputs & Microphones drawers.
- **Echo-Free Multi-Output Sync (Tab 2):** Virtual `sounddeck_multi_out` + `pw-loopback --delay` workers with `0–500 ms` per-speaker delay sync.
- **Color-Coded Grid & Profiles (Tab 3):** Grid vs. List layout, per-device color accents, WirePlumber notification ducking protection (`linking.role-based.duck-level 1.0`), fallback priority rank, and Bluetooth auto-apply scene profiles.

### Multi-Distro Packages & Verification

- **Debian / Ubuntu / Pop!\_OS / Mint:** `sounddeck_1.1.0_amd64.deb` (`sudo apt install ./sounddeck_1.1.0_amd64.deb`)
- **Fedora / RHEL / openSUSE:** `sounddeck-1.1.0-1.x86_64.rpm` (`sudo dnf install ./sounddeck-1.1.0-1.x86_64.rpm`)
- **Arch / Other PipeWire Distros:** `sounddeck-1.1.0-Linux.tar.gz` or source build via `cmake`
- **Verify Checksums:** Compare against `SHA256SUMS.txt`
