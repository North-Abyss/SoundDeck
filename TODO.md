# Project Task Tracker — SoundDeck

> Tracks separated workstreams and **OpenCode ZDR Free-Model vs. Primary Agent** assignments (`docs/guides/model_benchmarks_and_routing.md`).

---

## 🤖 Agent & OpenCode ZDR Task Separation

| Role / Agent                    | Model                                      | ZDR Safe?     | Assigned SoundDeck Work                                                                               |
| ------------------------------- | ------------------------------------------ | ------------- | ----------------------------------------------------------------------------------------------------- |
| **Primary Architect & Builder** | Antigravity (`Gemini 4 Hydrogen / Carbon`) | Yes           | C11/GDBus implementation, Airflow-style UI design, Playwright E2E, `gh-pages` & `v1.1.0` release      |
| **`explorer` Subagent**         | `opencode/hy4-flash-free`                  | **Yes (ZDR)** | Read-only symbol tracing, release asset URL checks, `gh-pages` manifest auditing (`4.76s` avg)        |
| **`reviewer` Subagent**         | `opencode/deepseek-v4.1-flash-free`        | **Yes (ZDR)** | Staggered adversarial `git diff` review against `specs/05`, ShellCheck/docblock compliance            |
| **`tester` Subagent**           | `opencode/deepseek-v4.1-flash-free`        | **Yes (ZDR)** | Running `./run.sh --test --only ... --quiet`, installer `--dry-run` assertions, Playwright log triage |

---

## 🎯 Track A — PT OpenCode ZDR Sync & Agent Governance (Completed)

- [x] Sync PT upstream (`./update-template.sh --force`): `opencode.template.jsonc`, `opencode_agents/{explorer,reviewer,tester}.md`, `agent-architect` skill (12/12), `verify_template.py`
- [x] Import PT model benchmark & token optimization guides (`docs/guides/model_benchmarks_and_routing.md`, `antigravity_token_optimization_guide.md`, `codebase_architecture_policy.md`)
- [x] Update `AGENTS.md`, `agent-memory.md`, `agent-rules.md`, `log.md`, `TODO.md`, and `memory` MCP graph for SoundDeck (`C11 + PipeWire + GTK3`, `v1.1.0`)
- [x] Author contract-first specification `specs/05-install-script-and-gh-pages.md`

---

## 🚀 Track B — Quick-Switch/Background UI & Universal Linux `install.sh` (Completed)

- [x] Implement Quick-Switch (`--quick`) & Background (`--background` / `--quit` / hide-on-close) modes in `src/frontend/gui/` + desktop actions in `packaging/linux/sounddeck.desktop`
- [x] Write unit tests `tests/unit/test_install_script.py` (`--dry-run` across Debian/Ubuntu `.deb`, Fedora/RHEL `.rpm`, Arch `.tar.gz`, `--user` rootless, `--no-tray`, `--uninstall`, SHA256 mismatch fail-closed)
- [x] Implement `packaging/linux/install.sh` (`curl -fsSL https://north-abyss.github.io/SoundDeck/install.sh | bash`) with zero-prompt piped defaults, SHA256 verification, auto runtime dependency install, `--quick`/`--background`/`--no-tray`/`--user`/`--from-source`/`--uninstall`, and `systemd --user` activation
- [x] Verify green tests (`./run.sh --test`), `bash -n`, and Broadway E2E (`./scripts/dev/verify_ui.sh` + `--quick`)

---

## 🌐 Track C — GitHub Pages Marketing & Dependency Guide (`docs/site/`) (Completed)

- [x] Redesign `docs/site/` in **Apache Airflow (`airflow.apache.org`)** dark/light architectural aesthetic (`airflow-dark` / `airflow-light` Sun/Moon toggle, floating rotated squares, `#017cee` CTAs, tabbed screenshots)
- [x] Replace old screenshots with `sounddeck-{routing,multi,profiles}.png` in `docs/assets/` and `docs/site/assets/`, and sync `README.md`
- [x] Audit via **Playwright MCP** at `1280x800` & `375x812` (`0` console errors, `0` horizontal overflow, all 3 screenshots `200 OK`; screenshots saved inside `workspace/audit/`)

---

## 📦 Track D — `git-sync.sh --pages`, `workspace/repo/gh-pages/` & `v1.1.0` Release (Completed)

- [x] Implement zero-dependency `GDBus` `StatusNotifierItem` + `com.canonical.dbusmenu` tray (`src/frontend/gui/tray_icon.{c,h}`), `packaging/linux/sounddeck-tray.desktop`, and `install.sh` autostart/auto-launch (`--no-tray` opt-out)
- [x] Extend `./git-sync.sh` with `--pages` flag managing the clean `gh-pages` orphan branch worktree at `workspace/repo/gh-pages/` (containing ONLY `index.html`, `styles.css`, `app.js`, `install.sh`, `assets/`, `.nojekyll`)
- [x] Bump `v1.1.0` (`VERSION`, `CMakeLists.txt`, `constants.h`, `CHANGELOG.md`, `release-notes.md`), verify `dist/sounddeck_1.1.0_amd64.deb`, sync `main` & `gh-pages`, and release `v1.1.0` via `.github/workflows/release.yml`

## Next / Backlog

- [ ] **In-App Update Checker & Notification Reminder (`v1.1.3+`):**
  - Check latest GitHub Release tag asynchronously on app startup (non-blocking).
  - Show a desktop notification / in-app update banner when a newer release is available, with one-click copy/run for `install.sh` or release notes link.
  - Add a **"Do not remind me about updates"** checkbox (and a toggle in **Priority & Profiles → Preferences**, persisted in `profiles.json` / `config`).
