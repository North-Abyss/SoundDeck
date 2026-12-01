# Project Task Tracker — SoundDeck

> Tracks separated workstreams and **OpenCode ZDR Free-Model vs. Primary Agent** assignments (`docs/guides/model_benchmarks_and_routing.md`).

---

## 🤖 Agent & OpenCode ZDR Task Separation

| Role / Agent                    | Model                                      | ZDR Safe?     | Assigned SoundDeck Work                                                                               |
| ------------------------------- | ------------------------------------------ | ------------- | ----------------------------------------------------------------------------------------------------- |
| **Primary Architect & Builder** | Antigravity (`Gemini 4 Hydrogen / Carbon`) | Yes           | C11/Bash implementation, Claymorphism UI design, Playwright E2E, `gh-pages` worktree deploy           |
| **`explorer` Subagent**         | `opencode/hy4-flash-free`                  | **Yes (ZDR)** | Read-only symbol tracing, release asset URL checks, `gh-pages` manifest auditing (`4.76s` avg)        |
| **`reviewer` Subagent**         | `opencode/deepseek-v4.1-flash-free`        | **Yes (ZDR)** | Staggered adversarial `git diff` review against `specs/05`, ShellCheck/docblock compliance            |
| **`tester` Subagent**           | `opencode/deepseek-v4.1-flash-free`        | **Yes (ZDR)** | Running `./run.sh --test --only ... --quiet`, installer `--dry-run` assertions, Playwright log triage |

---

## 🎯 Track A — PT OpenCode ZDR Sync & Agent Governance (Completed)

- [x] Sync PT upstream (`./update-template.sh --force`): `opencode.template.jsonc`, `opencode_agents/{explorer,reviewer,tester}.md`, `agent-architect` skill (12/12), `verify_template.py`
- [x] Import PT model benchmark & token optimization guides (`docs/guides/model_benchmarks_and_routing.md`, `antigravity_token_optimization_guide.md`, `codebase_architecture_policy.md`)
- [x] Update `AGENTS.md`, `agent-memory.md`, `agent-rules.md`, `log.md`, `TODO.md`, and `memory` MCP graph for SoundDeck (`C11 + PipeWire + GTK3`, `v1.0.0`)
- [x] Author contract-first specification `specs/05-install-script-and-gh-pages.md`

---

## 🚀 Track B — Quick-Switch/Background UI & Universal Linux `install.sh` (Completed)

- [x] Implement Quick-Switch (`--quick`) & Background (`--background` / `--quit` / hide-on-close) modes in `src/frontend/gui/` + desktop actions in `packaging/linux/sounddeck.desktop`
- [x] Write failing unit tests `tests/unit/test_install_script.py` (`--dry-run` across Debian/Ubuntu `.deb`, Fedora/RHEL `.rpm`, Arch `.tar.gz`, `--user` rootless, `--uninstall`, SHA256 mismatch fail-closed) _(TDD Red)_
- [x] Implement `packaging/linux/install.sh` (`curl -fsSL https://north-abyss.github.io/SoundDeck/install.sh | bash`) with zero-prompt piped defaults, SHA256 verification, auto runtime dependency install, `--quick`/`--background`/`--user`/`--from-source`/`--uninstall`, and `systemd --user` activation
- [x] Verify green tests (`./run.sh --test`), `bash -n`, and Broadway E2E (`./scripts/dev/verify_ui.sh` + `--quick`)

---

## 🌐 Track C — GitHub Pages Marketing & Dependency Guide (`docs/site/`) (Completed)

- [x] Craft Minimal 2D + Claymorphism 3D + Frosted Glass Blur + Gradient Mesh theme (`sounddeck-clay-dark` / `sounddeck-clay-light` toggle) following `North-Abyss/ui-themes` token architecture
- [x] Build zero-dependency static site in `docs/site/` (`index.html`, `styles.css`, `app.js`, `assets/sounddeck-{list,grid}.png`, mirrored `install.sh`, `.nojekyll`) with 1-click copy presets & 5-tab Distro Dependency Guide
- [x] Audit via **Playwright MCP** at `1280x800` & `375x812` (`0` console errors, `0` horizontal overflow; screenshots saved inside `workspace/audit/`)

---

## 📦 Track D — `git-sync.sh --pages`, `workspace/repo/gh-pages/` & `README.md` (Completed)

- [x] Extend `./git-sync.sh` with `--pages` flag managing the clean `gh-pages` orphan branch worktree at `workspace/repo/gh-pages/` (containing ONLY `index.html`, `styles.css`, `app.js`, `install.sh`, `assets/`, `.nojekyll`)
- [x] Create `.github/workflows/pages.yml` auto-syncing `docs/site/` + `install.sh` on changes to `main`
- [x] Enable GitHub Pages on `North-Abyss/SoundDeck` (`gh-pages` branch `/` root) and verify live URL + `curl -fsSL https://north-abyss.github.io/SoundDeck/install.sh`
- [x] Update `README.md` Quick Start with the `curl ... | bash` one-liner, `--quick`/`--background` docs, and live GitHub Pages guide link

---

## ✅ Completed (v0.1.0 – v1.0.0)

- [x] `v0.1.0–v0.1.1`: C11 PipeWire ACL, `sounddeckd`, `sounddeck` CLI, GTK3 UI, `stream.capture.sink` Multi-Output, `seq` auto-refresh
- [x] `v0.2.0–v0.2.1`: `GTask` async IPC, `Ctrl`+5% sliders, collapsible drawers, Color-Coded Grid, notification-ducking toggle
- [x] `v1.0.0`: Multi-distro `.deb`/`.rpm`/`.tar.gz` GitHub Actions CI/CD, `CHANGELOG.md`, `release-notes.md`, GitHub Release `v1.0.0`
