# Spec 05: Quick-Switch UI, Universal `install.sh` & Lean `gh-pages` Site

## 1. Scope & Target Files

- **Quick-Switch & Background UI (Track B1):** `src/frontend/gui/{ui_window.h,ui_window.c,main_gui.c}`, `packaging/linux/sounddeck.desktop`, `tests/e2e/test_ui_broadway_and_atspi.py`
- **Universal Installer & Tests (Track B2):** `packaging/linux/install.sh`, `tests/unit/test_install_script.py`
- **Static Site (`main` -> Track C):** `docs/site/{index.html,styles.css,app.js,install.sh,.nojekyll}`, `docs/site/assets/{sounddeck-list,sounddeck-grid}.png`
- **Git Sync & Orphan Pages Worktree (Track D):** `git-sync.sh`, `.github/workflows/pages.yml`, `README.md`, worktree `workspace/repo/gh-pages/` (`gh-pages` branch)
- **Untouched:** `src/shared/*`, `src/integrations/*`, `src/backend/*`, `CMakeLists.txt`.

## 2. Interface & Data Contracts

- **Quick-Switch & Background Mode (`sounddeck-ui`):**
  - `--quick` (`-q`): Compact media-player/quick-switch mode (`430x380`, `btn-quick-mode`) showing quick output selector pills + Multi-Output switch + active playback streams while hiding drawers/tabs.
  - `--background` (`-b`): Holds `GtkApplication` alive (`g_application_hold`); closing the window hides it (`delete-event`) for instant reopen; `--quit` exits cleanly.
  - `load_css()` checks `src/themes/tokens/gtk_semantic.css`, `$XDG_DATA_HOME/sounddeck/gtk_semantic.css`, `/usr/local/share/sounddeck/`, and `/usr/share/sounddeck/`.
- **Universal Installer (`packaging/linux/install.sh`):**
  - Command: `curl -fsSL https://north-abyss.github.io/SoundDeck/install.sh | bash`
  - Zero-prompt default when piped; flags: `--yes`, `--user`, `--from-source`, `--version <tag>`, `--quick`, `--background`, `--uninstall`, `--dry-run`, `-h|--help`.
  - Pre-flight checks PipeWire (`pw-dump`, `pw-loopback`), WirePlumber (`wpctl`), `pipewire-pulse` (`pactl`), verifies `SHA256SUMS.txt` before installing `.deb`/`.rpm`/`.tar.gz` + distro deps, and enables `systemctl --user enable --now sounddeckd.service`.
- **Marketing & Guide Site (`docs/site/`) + `workspace/repo/gh-pages/`:**
  - Uses `North-Abyss/ui-themes` token architecture combining **Minimal 2D + Claymorphism 3D + Frosted Glass Blur + Gradient Mesh** (`sounddeck-clay-dark` / `sounddeck-clay-light` toggle).
  - `./git-sync.sh --pages` syncs `docs/site/` into `workspace/repo/gh-pages/` (orphan `gh-pages` worktree containing ONLY static site files + `install.sh` + `.nojekyll`) and pushes `origin/gh-pages`.

## 3. Deterministic Test & Verification Assertions

1. `bash -n packaging/linux/install.sh` & `bash -n git-sync.sh` exit `0`.
2. `test_install_script.py`: `--help`, `--dry-run` (mocked `apt-get`, `dnf`, `pacman`, `--user`, `--uninstall`), and corrupted SHA256 fail-closed assertions pass.
3. Broadway E2E (`./scripts/dev/verify_ui.sh`) passes for full mode and `--quick` mode.
4. Playwright/Chrome-DevTools MCP verifies `docs/site/index.html` at `1280x800` & `375x812` with `0` console errors (screenshots saved only in `workspace/audit/`).
5. `git ls-tree -r --name-only origin/gh-pages` contains ONLY `index.html`, `styles.css`, `app.js`, `install.sh`, `assets/*`, `.nojekyll`.
6. `./run.sh --test && ./run.sh --build && ./run.sh --audit` exits `0`.
