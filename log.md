# Engineering Log — SoundDeck

> **Protocol:** Append concise entries below (keep entries <10 lines for token efficiency). Archive older quarters to `docs/archive/`.
> **Entry format:** `## [YYYY-MM-DD HH:MM] Title` → `Goal`, `Changes`, `Why`, `Verified`.

---

## 📦 Archived Template & Bootstrap History (Oct–Nov 2026)

> PT template bootstrap logs preserved in **[docs/archive/log-2026-10.md](docs/archive/log-2026-10.md)** and upstream `North-Abyss/PT`.

| Date                | Milestone                               | Summary                                                                                             |
| ------------------- | --------------------------------------- | --------------------------------------------------------------------------------------------------- |
| `2026-10-11..11-27` | PT Template Bootstrap (`v1.0.0–v1.5.0`) | 6-layer Clean Architecture, What/Why docblocks, `PreToolUse` hooks, Zed/OpenCode ACP, `team.sh` TUI |

---

## Recent Sessions

## [2026-11-30 21:47] v0.1.0 — SoundDeck Native C11 + GTK3 PipeWire Router, Daemon, CLI & `.deb` Package

- **Goal:** Build SoundDeck on top of PT template scaffolding as a lightweight native C11 + GTK3 PipeWire audio router, multi-output `pw-loopback --delay` synchronizer, and profile daemon (`sounddeckd` + `sounddeck` CLI + `sounddeck-ui`) working alongside `qpwgraph` and packaged as `.deb`/`.rpm`.
- **Changes:** Bootstrapped PT template + `CMakeLists.txt` + `run.sh` (`--test`, `--build`, `--package linux`); wrote 4 specs in `specs/`; implemented `src/shared/` (`constants.h`, `models.h`, `sd_json.c/.h`), `src/integrations/pipewire/` (`parser.c/.h`, `router.c/.h`, `combine.c/.h`), `src/backend/` (`profile_store.c/.h`, `daemon.c/.h`, `main_daemon.c`), `src/frontend/` (`main_cli.c`, `ipc_client.c/.h`, `ui_window.c/.h`, `main_gui.c`), `src/themes/tokens/gtk_semantic.css`, `packaging/linux/` (`.desktop`, `sounddeckd.service`), `tests/unit/`, and `tests/e2e/test_ui_broadway_and_atspi.py` (`scripts/dev/verify_ui.sh`).
- **Why:** C11 + GTK3 uses system-installed `gcc`, `cmake`, `gtk+-3.0`, and `dpkg-deb` directly with `<2s` builds, zero extra `apt` dependencies, native GNOME dark/light theme parity, and Broadway HTML5 UI inspection.
- **Verified:** `2/2` CTest unit suites (`parser`, `combine_and_profiles`), `--build` (`-Wall -Wextra -Werror`), `./scripts/dev/verify_ui.sh` + Playwright Broadway screenshot, live `sounddeckd` + `sounddeck status` against PipeWire 1.6.2, `dist/sounddeck_0.1.0_amd64.deb`, and `./run.sh --audit` + `verify_code_rules.py --strict` (`0` violations).

## [2026-11-30 22:10] v0.1.1 — Multi-Output `stream.capture.sink` Fix, Zero GLib Criticals, Auto-Refresh & Rounded GNOME UI

- **Goal:** Fix Multi-Output audio routing in PipeWire 1.6.2, eliminate `GLib-GObject-CRITICAL` widget destruction warnings, add live topology auto-refresh (`seq`), and refine rounded corners & palette.
- **Changes:** Updated `combine.c` (`--capture sounddeck_multi_out --capture-props '{"stream.capture.sink":true}'`), `parser.c` (filtered internal `output.sd_multi_*` / `input.sd_multi_*` loopback helper streams), `daemon.h`/`daemon.c` (stream migration on `multi_enable`/`multi_disable` + `topology_seq` & `seq` command), `ui_window.c` (`g_idle_add` deferred refresh + `750ms` `seq` auto-refresh timer + drag/popup guards + `SoundDeck Multi-Output` routing choice), and `gtk_semantic.css` (`14px` window/card radius, `10px` controls, segmented header pill, soft neutral palette).
- **Verified:** `2/2` unit tests (`parser`, `combine_and_profiles`), release build, live `pw-link -l` graph proving `mpv` & `Firefox` -> `sounddeck_multi_out` -> `sd_multi_0`/`sd_multi_1` -> `Built-in Audio` + `P9`, `./scripts/dev/verify_ui.sh` + Playwright screenshot (`sounddeck_ui_v2.png`), `dist/sounddeck_0.1.0_amd64.deb`, and `./run.sh --audit` (`0` violations).

## [2026-11-30 22:52] v0.2.0 — Zero-Freeze Async IPC, Collapsible Drawers, Ctrl+5% Sliders, Color-Coded Grid & Public GitHub Release

- **Goal:** Eliminate GNOME "Wait or Close Program" freezes, add collapsible Outputs/Inputs drawers, `Ctrl`+5% precision sliders with 100%/150% detents, Calendar-style color-coded Grid vs. List layout preference, WirePlumber notification-ducking guard, full `README.md`, and publish to GitHub via `gh`.
- **Changes:** Updated `daemon.c`/`router.c`/`profile_store.c`/`models.h` (in-memory volume/mute cache, `set_prefs`, `wpctl settings linking.role-based.duck-level`, `ui_layout`/`prevent_ducking` persistence), `ui_window.c`/`main_gui.c` (`GTask` background IPC + atomic refcounting, `65ms` slider debounce, `GtkExpander` Outputs/Inputs, `GtkFlowBox` color-coded Grid mode, `Ctrl`+5% & `100%/150%` slider snapping, `G_APPLICATION_NON_UNIQUE` for E2E), `gtk_semantic.css`, `.gitignore`, `README.md`, and `docs/assets/`.
- **Verified:** `2/2` unit tests, Release build, `./scripts/dev/verify_ui.sh` + Broadway List & Grid screenshots, `dist/sounddeck_0.1.0_amd64.deb`, `./run.sh --audit` & `--strict` (`0` violations).

## [2026-11-30 23:01] v0.2.1 — Smooth Page Scrolling, Stale Daemon Auto-Restart, Tinted Cards & Assignable Colors

- **Goal:** Prevent sliders from hijacking page wheel scrolling, fix stale daemon `unknown command` on Grid toggle, add alpha-blended tinted card fills + strong outlined borders, and support assignable per-device colors in Settings/Preferences.
- **Changes:** Updated `ui_window.c` (forwarded non-Ctrl `scroll-event` to ancestor `GtkScrolledWindow`, added `card_style` and per-device color dropdowns in Tab 3), `gtk_semantic.css` (`.sd-tint-*` alpha fill + `1.5px` strong outline, `.sd-accent-*`, `.sd-pill-*`), `models.h`/`profile_store.c`/`daemon.c` (`card_style`, `device_colors[]` persistence), `run.sh` (graceful `shutdown` of stale `sounddeckd` before `--dev`), and `test_combine_and_profiles.c`.
- **Verified:** `2/2` unit tests, Release build, `./scripts/dev/verify_ui.sh`, `dist/sounddeck_0.1.0_amd64.deb`, `./run.sh --audit` & `--strict` (`0` violations), and pushed via `./git-sync.sh --sync`.

## [2026-11-30 23:17] v1.0.0 — Release Notes, Multi-Distro CI/CD Workflows & GitHub Release

- **Goal:** Prepare SoundDeck `v1.0.0` public release with changelog, multi-distro GitHub Actions CI/CD (`.deb`, `.rpm` via Fedora container, `.tar.gz`), annotated git tag, and GitHub Release via `gh`.
- **Changes:** Bumped `VERSION`, `CMakeLists.txt`, and `src/shared/constants.h` to `1.0.0`; updated `run.sh --package linux` to emit both `.deb` and `.tar.gz`; wrote `CHANGELOG.md` release notes and added Linux Distro & Desktop Compatibility matrix to `README.md`; created `.github/workflows/ci.yml` and `.github/workflows/release.yml`.
- **Verified:** `2/2` CTest suites, Release build, Broadway UI E2E, `dist/sounddeck_1.0.0_amd64.deb` + `dist/sounddeck-1.0.0-Linux.tar.gz`, `./run.sh --audit` & `--strict` (`0` violations), synced via `./git-sync.sh --sync`, tagged `v1.0.0`, and published GitHub Release via `gh`.

## [2026-12-01 13:40] PT OpenCode ZDR Sync, Governance Refresh & `install.sh` + `gh-pages` Plan

- **Goal:** Sync PT's GEAR OpenCode ZDR free-model updates, align agent memory/rules/TODOs with SoundDeck `v1.0.0`, and plan universal `curl | bash` installer + lean `gh-pages` marketing & guide site.
- **Changes:** Ran `./update-template.sh --force` (synced `opencode.template.jsonc`, `opencode_agents/{explorer,reviewer,tester}.md`, `agent-architect` skill, `verify_template.py`); copied `model_benchmarks_and_routing.md`, `antigravity_token_optimization_guide.md`, and `codebase_architecture_policy.md`; updated `AGENTS.md`, `agent-memory.md`, `agent-rules.md`, `log.md`, `TODO.md`, `scripts/README.md`, and `memory` MCP graph; authored [specs/05-install-script-and-gh-pages.md](specs/05-install-script-and-gh-pages.md).
- **Why:** Keeps AI agents grounded in SoundDeck's actual C11 + PipeWire + GTK3 stack, offloads read-only/review/test tasks to ZDR OpenCode free models (`hy4-flash-free`, `deepseek-v4.1-flash-free`), and defines clean contracts before building `install.sh` and `gh-pages`.
- **Verified:** `./run.sh --test && ./run.sh --build && ./run.sh --audit` (12/12 skills, 0 violations).

## [2026-12-01 15:00] Quick-Switch/Background UI, Universal `install.sh`, Claymorphism Site & `gh-pages` Sync

- **Goal:** Add zero-overhead `curl | bash` Linux installation, Quick-Switch/Background UI modes, Minimal+Claymorphism+Blur marketing/distro guide in `docs/site/`, and `./git-sync.sh --pages` publishing via orphan worktree `workspace/repo/gh-pages/`.
- **Changes:** Added `--quick`, `--background`, and `--quit` CLI/application lifecycle modes + user-prefix CSS lookup in `src/frontend/gui/{main_gui.c,ui_window.c,ui_window.h}` and `packaging/linux/sounddeck.desktop`; created `packaging/linux/install.sh` + `tests/unit/test_install_script.py` and wired Python tests into `run.sh --test`; created `docs/site/` (`index.html`, `styles.css`, `app.js`, `install.sh`, `.nojekyll`, `assets/`) using `North-Abyss/ui-themes` token architecture; extended `git-sync.sh` with `--pages` (`workspace/repo/gh-pages/`), added `.github/workflows/pages.yml`, and updated `README.md`.
- **Why:** Gives Linux desktop users a single zero-prompt paste installer with SHA256 verification and quick media-switcher/background usability while isolating static Pages hosting cleanly on `gh-pages`.
- **Verified:** `./run.sh --test` (CTest + `test_install_script.py`), `./run.sh --build`, `./scripts/dev/verify_ui.sh` + `--quick`, `./run.sh --audit` + `verify_code_rules.py --strict`, Playwright desktop (`1280x800`) + mobile (`375x812`) audit (`0` console errors, `0` horizontal overflow), `bash -n`, and live `gh-pages` + `curl` fetch check.

## [2026-12-01 15:38] v1.1.0 — GNOME Top-Bar `StatusNotifierItem` Tray, Airflow-Style Pages UI & New Screenshots

- **Goal:** Ensure `curl | bash` installs a native Top-Bar Quick-Switch companion in GNOME/KDE, redesign `docs/site/` to match Apache Airflow (`airflow.apache.org`), swap in the 3 updated SoundDeck screenshots, and publish Release `v1.1.0`.
- **Changes:** Added pure GLib `GDBus` `StatusNotifierItem` + `com.canonical.dbusmenu` implementation (`src/frontend/gui/tray_icon.{c,h}`), wired into `main_gui.c`; added `packaging/linux/sounddeck-tray.desktop` and auto-start/autostart setup (`--no-tray` opt-out) in `packaging/linux/install.sh`; bumped `VERSION`, `CMakeLists.txt`, `constants.h`, `CHANGELOG.md`, `release-notes.md`, and `README.md` to `1.1.0`; replaced `sounddeck-{list,grid}.png` with `sounddeck-{routing,multi,profiles}.png`; redesigned `docs/site/{index.html,styles.css,app.js}` in Apache Airflow dark/light aesthetic; updated `test_install_script.py`.
- **Why:** GitHub Release `v1.0.0` lacked `--quick`/`--background` and a Top-Bar `StatusNotifierItem` D-Bus service; pure `GDBus` integrates natively with Ubuntu AppIndicators with zero new `.deb`/`.rpm` package dependencies.
- **Verified:** `./run.sh --test` (`2/2` CTest + `5/5` Python installer tests), `--build`, `--package linux` + `dpkg -c dist/sounddeck_1.1.0_amd64.deb`, `./scripts/dev/verify_ui.sh` + `--quick`, live Session D-Bus `gdbus` `StatusNotifierWatcher` check, `./run.sh --audit` + `--strict` (`0` violations), and Playwright `1280x800` + `375x812` visual audit (`0` console errors, `0` overflow).

## [2026-12-01 15:51] IDE LSP Diagnostics Fix (`clangd`, GTK CSS & Python `ruff`/`basedpyright`)

- **Goal:** Eliminate all 77 errors and 51 warnings reported in Zed across C11/GTK3 sources, GTK3 semantic CSS, and Python dev/test scripts.
- **Changes:** Enabled `CMAKE_EXPORT_COMPILE_COMMANDS ON` in `CMakeLists.txt` and added `.clangd` (`CompilationDatabase: build`) so `clangd` resolves GTK3/GLib headers; configured `.zed/settings.json` (`vscode-css-language-server` `css.validate: false`) for GTK3 `@theme_*` and `alpha()` tokens; added `.ruff.toml` + `pyrightconfig.json` (avoiding `pyproject.toml` so `run.sh` keeps C11 stack priority) and fixed type annotations/lint issues in `scripts/dev/{verify_code_rules.py,verify_template.py}`, `tests/e2e/test_ui_broadway_and_atspi.py`, and `tests/unit/test_install_script.py`.
- **Why:** Missing `compile_commands.json` prevented `clangd` from finding `<gtk/gtk.h>`, standard W3C CSS validation rejected GTK3 `@define-color`/`alpha()` syntax, and untyped `MOCK_STATE`/legacy `typing.*` imports triggered `basedpyright`/`ruff` diagnostics.
- **Verified:** `clangd --check` across all 23 C11 `.c`/`.h` files (`0` compiler/LSP diagnostics), `ruff check` (`All checks passed!`), `basedpyright` (`0` errors, `0` warnings), `./run.sh --test` (`2/2` CTest + `5/5` Python), `./run.sh --build`, `./run.sh --audit`, and `verify_code_rules.py --strict` (`0` violations).

## [2026-12-01 16:28] Full-Repo LSP Deep Audit (`0` Diagnostics) & Minimal 2D Mono Multi-Page Docs Redesign

- **Goal:** Resolve all remaining Zed diagnostics (`81 errors, 77 warnings`), and redesign `docs/site/` as a full-width, multi-page Minimal 2D Mono documentation portal responsive from `375px` mobile to `1920px+` ultrawide.
- **Changes:** Removed 5 real `unused-includes` in `src/backend/daemon.h`, `profile_store.c`, `main_gui.c`, and `test_combine_and_profiles.c` (added direct includes to `daemon.c`), linked root `compile_commands.json -> build/compile_commands.json`, stripped user-global keys from `.zed/settings.json`, and fixed `basedpyright` (`TypedDict` specs) + `ruff` findings in `scripts/dev/{team_ui.py,verify_env.py,hook_safety_gate.py}`. Rebuilt `docs/site/` in Minimal 2D Mono (Dark/Light toggle, dot-matrix canvas, 1px hairline grid, fluid 3-column shell with collapsible mobile drawer) across 5 pages: `index.html`, `install.html`, `routing.html`, `cli.html`, `distros.html`.
- **Why:** A pre-`.clangd` stale `clangd` process + genuine Python/JSON-schema/unused-include diagnostics caused Zed's persistent counters, while the 5-page fluid Mono layout scales cleanly across viewports with interactive flag/delay/tab tools.
- **Verified:** `clangd` JSON-RPC across 25 C/H files (`0` diagnostics), `ruff check .` (`0` issues), `basedpyright` (`0` errors/warnings), `./run.sh --test && --build && --audit` (`0` violations), and Playwright multi-viewport (`375x812`, `768x1024`, `1280x800`, `1920x1080`) + interactive audit (`0` overflows, `0` console/page errors, `0` broken images).

## 2026-12-02 — Docs Site Multi-Flavor Redesign (`docs/site/`)

- **Goal:** Upgrade the GitHub Pages documentation site (`docs/site/`) from plain monochrome to a modern, vibrant multi-flavor developer/audio product site.
- **Changes:**
  - [docs/site/styles.css](docs/site/styles.css): Added 4 curated theme flavors (`pulse` Obsidian + Cyan/Indigo, `yaru` Ubuntu Charcoal + Orange/Blue, `tokyo` Midnight + Violet/Cyan, `daylight` Crisp Light + Cobalt), ambient dual radial aura gradients, gradient CTA/headline treatments, glowing `.dot-live` status dot, and color-coded PipeWire channel accents (`.topo-wired`, `.topo-bt`, `.topo-multi`, `.topo-mic`).
  - [docs/site/app.js](docs/site/app.js): Hydrated the top-bar `.theme-toggle` across all 5 docs pages with `.flavor-btn` swatch pills (`Pulse`, `Yaru`, `Tokyo`, `Light`), mapped legacy `mono-dark`/`mono-light` preferences, and added subtle Web Audio API tactile feedback on theme switching.
  - [docs/site/index.html](docs/site/index.html): Applied `.accent-gradient-text` to the hero headline and channel-colored `.topo-multi` / `.topo-wired` / `.topo-bt` classes to the live architecture schematic.
- **Verified:** Playwright headless verification at `1280x800` and `375x812` (`0` console errors, `0` horizontal overflow, all 4 theme flavors switching cleanly), plus `./run.sh --clean && ./run.sh --audit && python3 scripts/dev/verify_code_rules.py --src src/ --strict` (`0` violations).

## 2026-12-02 — Separate CI Build/Test/E2E/Audit Lines & Fix Broadway CI Flake

- **Goal:** Diagnose the failing `SoundDeck CI / build-and-test` GitHub Actions check and separate the build line from tests, UI E2E, and governance audits.
- **Root Cause:** `tests/e2e/test_ui_broadway_and_atspi.py` used fixed `time.sleep(0.5)` / `time.sleep(1.0)` delays, causing `assert "snapshot" in cmds` to fail on cold `ubuntu-24.04` runners before `sounddeck-ui` finished initializing GTK3/D-Bus.
- **Changes:**
  - [tests/e2e/test_ui_broadway_and_atspi.py](tests/e2e/test_ui_broadway_and_atspi.py): Replaced fixed sleeps with readiness polling (`8s` for `broadwayd` HTTP listener, `15s` for initial `snapshot` IPC request with early exit check).
  - [.github/workflows/ci.yml](.github/workflows/ci.yml): Split the monolithic `build-and-test` job into four independent CI check lines: `Build & Package` (`build`), `Unit Tests` (`test`), `Broadway UI E2E` (`ui-e2e` with `dbus-run-session`), and `PT Governance & Code Rules` (`audit`).
- **Verified:** `./run.sh --test`, `./run.sh --build`, `./scripts/dev/verify_ui.sh`, and `./run.sh --audit` all passed locally (`0` errors).

## 2026-12-04 — Live Multi-Output Toggle Fix, Diagnostic Logging, & In-App/Web Help FAQs

- **Goal:** Fix checking/adding a 2nd/3rd Bluetooth speaker while Multi-Output is active, add a diagnostic logging system with Menu export, and add Help & FAQ guides in both the GTK3 app and `docs/site/`.
- **Changes:**
  - [src/frontend/gui/ui_window.c](src/frontend/gui/ui_window.c) & [src/backend/daemon.c](src/backend/daemon.c): Connected `"toggled"` on Multi-Output speaker checkboxes to live-restart `multi_enable` with all checked speakers, and preserved `previous_default_sink` when re-enabling an active combine session.
  - [src/shared/sd_log.h](src/shared/sd_log.h), [src/shared/sd_log.c](src/shared/sd_log.c), [CMakeLists.txt](CMakeLists.txt), [src/integrations/pipewire/combine.c](src/integrations/pipewire/combine.c), [src/backend/main_daemon.c](src/backend/main_daemon.c), [src/frontend/gui/main_gui.c](src/frontend/gui/main_gui.c): Added thread-safe ring-buffer + rotating `$XDG_STATE_HOME/sounddeck/sounddeck.log` logger, `{"cmd":"logs"}` daemon IPC, and in-app header `? Help` dialog + Menu button (`Export Diagnostic Logs...` / `Copy Logs to Clipboard`).
  - [docs/site/faq.html](docs/site/faq.html) & `docs/site/*.html`: Added a dedicated FAQs & Help Guide page and topbar `? Help` + navigation links across all docs pages.
  - [tests/unit/test_combine_and_profiles.c](tests/unit/test_combine_and_profiles.c): Added unit assertions for live 3-member `multi_enable` `previous_default_sink` preservation and `{"cmd":"logs"}` output.
- **Verified:** `./run.sh --test`, `./run.sh --build`, `./scripts/dev/verify_ui.sh`, `./run.sh --audit`, `verify_code_rules.py --strict`, and Playwright `faq.html` check (`0` errors, `0` overflow) all passed.

## 2026-12-04 — GNOME Window/Dock Icon Fix & Updated Linux Packages (`dist/`)

- **Goal:** Fix the generic gear icon shown for `sounddeck-ui` in GNOME Overview/Dock and rebuild the Linux packages in `dist/`.
- **Root Cause:** `sounddeck.desktop` lacked `StartupWMClass=com.sounddeck.App`, `sounddeck-ui` did not set `g_set_prgname("com.sounddeck.App")` or `gtk_window_set_icon_name`, and no `hicolor` SVG icon was installed for `sounddeck` / `com.sounddeck.App`.
- **Changes:**
  - [packaging/linux/sounddeck.svg](packaging/linux/sounddeck.svg): Added branded 64x64 SoundDeck SVG icon.
  - [packaging/linux/sounddeck.desktop](packaging/linux/sounddeck.desktop) & [packaging/linux/sounddeck-tray.desktop](packaging/linux/sounddeck-tray.desktop): Set `Icon=sounddeck` and added `StartupWMClass=com.sounddeck.App`.
  - [CMakeLists.txt](CMakeLists.txt) & [packaging/linux/install.sh](packaging/linux/install.sh): Installed `sounddeck.svg` and `com.sounddeck.App.svg` into `share/icons/hicolor/scalable/apps/`.
  - [src/frontend/gui/main_gui.c](src/frontend/gui/main_gui.c) & [src/frontend/gui/ui_window.c](src/frontend/gui/ui_window.c): Set `g_set_prgname("com.sounddeck.App")`, `g_set_application_name("SoundDeck")`, and `gtk_window_set_default_icon_name` / `gtk_window_set_icon_name` with `multimedia-volume-control` fallback.
- **Verified:** `./run.sh --package linux` regenerated `dist/sounddeck_1.1.0_amd64.deb` and `dist/sounddeck-1.1.0-Linux.tar.gz` (verified icon + `.desktop` inside `.deb` via `dpkg-deb -c`); `./run.sh --test`, `./run.sh --build`, `./scripts/dev/verify_ui.sh`, and `./run.sh --audit` all exited with code `0`.

## 2026-12-04 — Release `v1.1.1`

- **Goal:** Bump version to `v1.1.1`, sync `docs/site/install.sh`, and publish the `v1.1.1` tag via `git-sync.sh` so GitHub Actions builds and publishes `.deb`, `.rpm`, `.tar.gz`, and `SHA256SUMS.txt`.
- **Changes:** [CMakeLists.txt](CMakeLists.txt) (`1.1.1`), [docs/site/install.sh](docs/site/install.sh), `docs/site/*.html` (`v1.1.1`).
- **Verified:** `./run.sh --test`, `./run.sh --package linux` (`sounddeck_1.1.1_amd64.deb`, `sounddeck-1.1.1-Linux.tar.gz`), and `./run.sh --audit` passed cleanly.

## 2026-12-04 — Portable AppImage Packaging (`--appimage`) with Embedded Icon

- **Goal:** Add an AppImage build/release pipeline and `--appimage` installer option with the SoundDeck PNG/SVG icon embedded for file managers and Linux docks.
- **Changes:**
  - [packaging/linux/build_appimage.sh](packaging/linux/build_appimage.sh): Stages `AppDir`, renders 256×256 `sounddeck.png` + `.DirIcon`, embeds `sounddeck.desktop` and `AppRun`, and packages `dist/SoundDeck-<ver>-x86_64.AppImage`.
  - [.github/workflows/release.yml](.github/workflows/release.yml): Added `build-appimage` job to upload `dist/*.AppImage` to GitHub Releases and `SHA256SUMS.txt`.
  - [packaging/linux/install.sh](packaging/linux/install.sh), [docs/site/install.sh](docs/site/install.sh), & [docs/site/install.html](docs/site/install.html): Added `--appimage` flag to download, SHA256-verify, and install `SoundDeck.AppImage`.
- **Verified:** `./packaging/linux/build_appimage.sh` built `dist/SoundDeck-1.1.1-x86_64.AppImage` cleanly with valid PNG `.DirIcon`; `./packaging/linux/install.sh --appimage --dry-run`, `./run.sh --test`, and `./run.sh --audit` all passed.

## 2026-12-06 — `v1.2.0` CLI Lifecycle, Autostart, Preferences & Release

- **Goal:** Add CLI commands for booting SoundDeck in background/quick mode with a saved profile, toggling login/power-on autostart, managing preferences/logs from terminal, and releasing `v1.2.0`.
- **Changes:**
  - [src/shared/sd_autostart.h](src/shared/sd_autostart.h), [src/shared/sd_autostart.c](src/shared/sd_autostart.c), [CMakeLists.txt](CMakeLists.txt): Added shared XDG autostart (`sounddeck-tray.desktop`) + `systemd --user` (`sounddeckd.service`) helper.
  - [src/frontend/cli/main_cli.c](src/frontend/cli/main_cli.c): Added `start [--background|--quick] [--profile <name>]`, `stop`, `autostart <on|off|status>`, `prefs [list|set ...]`, and `logs`.
  - [src/frontend/gui/ui_window.c](src/frontend/gui/ui_window.c): Added **"Start SoundDeck on Login (Background Tray)"** switch in Priority & Profiles → Preferences.
  - [tests/unit/test_combine_and_profiles.c](tests/unit/test_combine_and_profiles.c): Added `XDG_CONFIG_HOME` autostart enable/disable roundtrip test.
  - [VERSION](VERSION), [docs/site/cli.html](docs/site/cli.html), `docs/site/*.html`: Bumped to `1.2.0` and documented new CLI subcommands.
- **Verified:** `./run.sh --test`, `./run.sh --build`, `./run.sh --package linux`, `./packaging/linux/build_appimage.sh`, `./scripts/dev/verify_ui.sh`, `./run.sh --audit`, and `verify_code_rules.py --strict` all exited with code `0`.

## 2026-12-06 — Fix `build_appimage.sh` Permissions & Release `v1.1.2`

- **Goal:** Fix `Permission denied` on `./packaging/linux/build_appimage.sh` in GitHub Actions and keep patch versioning (`1.1.2`) under `v1.1.x`.
- **Changes:**
  - [packaging/linux/build_appimage.sh](packaging/linux/build_appimage.sh) & [.github/workflows/release.yml](.github/workflows/release.yml): Marked `build_appimage.sh` executable (`100755`) in git index and invoked via `bash ./packaging/linux/build_appimage.sh`.
  - [VERSION](VERSION), [CMakeLists.txt](CMakeLists.txt), `docs/site/*.html`: Set version to `1.1.2` and replaced `v1.2.0` tag with `v1.1.2`.
- **Verified:** `./run.sh --test`, `./run.sh --package linux`, `bash ./packaging/linux/build_appimage.sh` (`dist/SoundDeck-1.1.2-x86_64.AppImage`), and `./run.sh --audit` all passed (`0` errors).

## 2026-12-06 — Clean Stale `/usr/local/bin/sounddeck*` on Package Install

- **Goal:** Prevent older `/usr/local/bin/sounddeck*` binaries from shadowing `/usr/bin/sounddeck*` when upgrading via `.deb` or `.rpm` in `install.sh`.
- **Changes:** [packaging/linux/install.sh](packaging/linux/install.sh) & [docs/site/install.sh](docs/site/install.sh) (`run_sudo rm -f /usr/local/bin/sounddeck /usr/local/bin/sounddeckd /usr/local/bin/sounddeck-ui` before `apt`/`dnf`/`zypper` install).
- **Verified:** `bash -n packaging/linux/install.sh` and `./run.sh --audit` passed (`0` violations).
