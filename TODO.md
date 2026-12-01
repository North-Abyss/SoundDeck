# Project Task Tracker — SoundDeck

> Tracks separated workstreams and **OpenCode ZDR Free-Model vs. Primary Agent** assignments (`docs/guides/model_benchmarks_and_routing.md`).

---

## 🤖 Agent & OpenCode ZDR Task Separation

| Role / Agent                    | Model                                      | ZDR Safe?     | Assigned SoundDeck Work                                                                               |
| ------------------------------- | ------------------------------------------ | ------------- | ----------------------------------------------------------------------------------------------------- |
| **Primary Architect & Builder** | Antigravity (`Gemini 4 Hydrogen / Carbon`) | Yes           | C11/Bash implementation, Stitch UI design, Playwright/Chrome-DevTools E2E, `gh-pages` deploy          |
| **`explorer` Subagent**         | `opencode/hy4-flash-free`                  | **Yes (ZDR)** | Read-only symbol tracing, release asset URL checks, `gh-pages` manifest auditing (`4.76s` avg)        |
| **`reviewer` Subagent**         | `opencode/deepseek-v4.1-flash-free`        | **Yes (ZDR)** | Staggered adversarial `git diff` review against `specs/05`, ShellCheck/docblock compliance            |
| **`tester` Subagent**           | `opencode/deepseek-v4.1-flash-free`        | **Yes (ZDR)** | Running `./run.sh --test --only ... --quiet`, installer `--dry-run` assertions, Playwright log triage |

---

## 🎯 Track A — PT OpenCode ZDR Sync & Agent Governance (Active / Completed)

- [x] Sync PT upstream (`./update-template.sh --force`): `opencode.template.jsonc`, `opencode_agents/{explorer,reviewer,tester}.md`, `agent-architect` skill (12/12), `verify_template.py`
- [x] Import PT model benchmark & token optimization guides (`docs/guides/model_benchmarks_and_routing.md`, `antigravity_token_optimization_guide.md`, `codebase_architecture_policy.md`)
- [x] Update `AGENTS.md`, `agent-memory.md`, `agent-rules.md`, `log.md`, `TODO.md`, and `memory` MCP graph for SoundDeck (`C11 + PipeWire + GTK3`, `v1.0.0`)
- [x] Author contract-first specification `specs/05-install-script-and-gh-pages.md`

---

## 🚀 Track B — Universal Linux `curl | bash` Installer (`packaging/linux/install.sh`)

- [ ] Write failing unit tests `tests/unit/test_install_script.py` (`--dry-run` across Debian/Ubuntu `.deb`, Fedora/RHEL `.rpm`, Arch `.tar.gz`, `--user` rootless, `--uninstall`, SHA256 mismatch fail-closed) _(TDD Red)_
- [ ] Implement `packaging/linux/install.sh` with:
  - PipeWire / WirePlumber / `pipewire-pulse` / `x86_64` vs `aarch64` pre-flight check & friendly missing-dep auto-install
  - GitHub Releases latest tag + `SHA256SUMS.txt` verification
  - Automatic `.deb` (`apt-get install -y`), `.rpm` (`dnf`/`zypper`), `.tar.gz` (Arch/generic), `--user` (`~/.local`), `--from-source` (`cmake`) paths
  - Safe `/dev/tty` prompting + `--yes` non-interactive flag for `curl ... | bash`
  - Systemd user daemon activation (`systemctl --user enable --now sounddeckd.service`) & `--uninstall`
- [ ] Verify green tests (`./run.sh --test`) and `bash -n` / `shellcheck` clean

---

## 🌐 Track C — GitHub Pages Marketing & Dependency Guide (`docs/site/`)

- [ ] Use **Stitch MCP** (`stitch_create` / `stitch_generate`) to craft high-conversion SoundDeck landing page layout (matching GNOME Calendar Blue/Purple/Green/Amber accents)
- [ ] Build zero-dependency static site in `docs/site/` (`index.html`, `styles.css`, `app.js`, `assets/sounddeck-{list,grid}.png`, mirrored `install.sh`):
  - Hero 1-click copy `curl -fsSL https://north-abyss.github.io/SoundDeck/install.sh | bash`
  - Interactive Distro Guide tabs (Ubuntu/Debian/Pop!_OS/Mint, Fedora/RHEL/openSUSE, Arch/Manjaro/Nix, Rootless `--user`, Build from Source) with exact runtime & build dependency commands
  - Feature showcase (`Apps & Routing`, `Echo-Free Multi-Output Delay Sync`, `Color-Coded Grid`, `qpwgraph` coexistence, CLI cheat sheet, troubleshooting FAQ)
- [ ] Audit locally via **Playwright** & **Chrome DevTools MCP** (desktop `1280x800` + mobile `375x812`, 0 console errors, screenshots saved only in `workspace/audit/`)

---

## 📦 Track D — Orphan `gh-pages` Branch, CI Sync & `README.md`

- [ ] Verify/create `.github/workflows/pages.yml` publishing ONLY `docs/site/` static files + `install.sh` to `gh-pages` on changes to `docs/site/**` or `packaging/linux/install.sh`
- [ ] Run `./scripts/deployment/deploy_gh_pages.sh --source-dir docs/site` to create clean orphan `gh-pages` branch (containing ONLY `index.html`, `styles.css`, `app.js`, `install.sh`, `assets/`, `.nojekyll`)
- [ ] Enable GitHub Pages on `North-Abyss/SoundDeck` (`gh-pages` branch `/` root) via GitHub API / `gh` CLI and verify live URL + `curl -fsSL https://north-abyss.github.io/SoundDeck/install.sh | head`
- [ ] Update `README.md` Quick Start with the `curl ... | bash` one-liner and live GitHub Pages guide link

---

## ✅ Completed (v0.1.0 – v1.0.0)

- [x] `v0.1.0–v0.1.1`: C11 PipeWire ACL, `sounddeckd`, `sounddeck` CLI, GTK3 UI, `stream.capture.sink` Multi-Output, `seq` auto-refresh
- [x] `v0.2.0–v0.2.1`: `GTask` async IPC, `Ctrl`+5% sliders, collapsible drawers, Color-Coded Grid, notification-ducking toggle
- [x] `v1.0.0`: Multi-distro `.deb`/`.rpm`/`.tar.gz` GitHub Actions CI/CD, `CHANGELOG.md`, `release-notes.md`, GitHub Release `v1.0.0`
