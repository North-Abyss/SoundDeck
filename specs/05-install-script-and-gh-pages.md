# Spec 05: Universal Linux `install.sh` & Lean `gh-pages` Marketing/Guide Site

## 1. Scope & Target Files
- **Installer & Tests:** `packaging/linux/install.sh`, `tests/unit/test_install_script.py`
- **Static Site Source (`main`):** `docs/site/index.html`, `docs/site/styles.css`, `docs/site/app.js`, `docs/site/install.sh` (synced copy), `docs/site/assets/{sounddeck-list,sounddeck-grid}.png`
- **CI & Docs (`main`):** `.github/workflows/pages.yml`, `README.md`
- **Deployment Branch (`gh-pages` orphan):** Contains ONLY `index.html`, `styles.css`, `app.js`, `install.sh`, `assets/*.png`, `.nojekyll` (zero C source, `build/`, or `.deb`/`.rpm` artifacts).
- **Untouched:** `src/**`, `CMakeLists.txt`, `tests/unit/*.c`.

## 2. Interface & Data Contracts
- **One-Line Install URL:**
  - `curl -fsSL https://north-abyss.github.io/SoundDeck/install.sh | bash`
  - Supported flags: `--yes` (`-y`), `--user` (rootless `~/.local`), `--from-source`, `--version <tag>`, `--uninstall`, `--dry-run`, `-h|--help`.
- **Installer Behavior (`packaging/linux/install.sh`):**
  1. Detect OS (`Linux`), arch (`x86_64`/`amd64` vs `aarch64`), and package manager (`apt-get`, `dnf`, `zypper`, `pacman`).
  2. Pre-flight check for PipeWire + WirePlumber + `pipewire-pulse` (`pw-dump`, `wpctl`, `pw-loopback`, `pactl`); abort clearly on legacy PulseAudio-only distros (e.g., Ubuntu 20.04 / Debian 11) with upgrade guidance.
  3. Resolve release tag from GitHub API (`/repos/North-Abyss/SoundDeck/releases/latest`, overridable via `--version`), download `SHA256SUMS.txt` + distro artifact (`.deb`, `.rpm`, or `.tar.gz`), and verify `sha256sum` before touching system paths.
  4. Install missing runtime dependencies + package (`sudo apt-get install -y` / `sudo dnf install -y` / `pacman -S --needed` + tar extract, or `--user` into `~/.local/bin` & `~/.local/share`). Read interactive confirmations from `/dev/tty` when piped.
  5. Enable `systemctl --user enable --now sounddeckd.service` (best-effort when D-Bus user session is active) and print `sounddeck status` / `sounddeck-ui` next steps.
- **GitHub Pages Site (`docs/site/`):**
  - Responsive dark/light static site designed via Stitch MCP using SoundDeck Calendar accent tokens (Blue, Purple, Green, Amber).
  - Sections: Hero with copyable `curl | bash` command, Distro Dependency & Install Matrix (tabs for Ubuntu/Debian, Fedora/openSUSE, Arch, `--user`, Source), Feature Showcase (`Apps & Routing`, `Multi-Output Sync`, `Color Grid & Ducking Guard`, `qpwgraph` comparison), CLI Cheat Sheet, Troubleshooting.
  - Zero external CDN runtime blockers; verified via Playwright & Chrome DevTools MCP (`workspace/audit/`).

## 3. Deterministic Test & Verification Assertions
1. `bash -n packaging/linux/install.sh` exits `0`.
2. `test_install_script.py`: `--help` exits `0`; `--dry-run` on mocked `apt-get`, `dnf`, `pacman`, `--user`, and `--uninstall` outputs expected SHA256 + install commands without mutating host files; checksum mismatch fails with non-zero exit.
3. Playwright/Chrome-DevTools MCP loads `docs/site/index.html` at `1280x800` and `375x812` with `0` console errors and working copy/distro-tab interactions.
4. `git ls-tree -r --name-only origin/gh-pages` contains ONLY `index.html`, `styles.css`, `app.js`, `install.sh`, `assets/*`, `.nojekyll`.
5. `./run.sh --test && ./run.sh --build && ./run.sh --audit` exits `0`.
