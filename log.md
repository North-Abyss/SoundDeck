# Engineering Log — {{PROJECT_NAME}}

> **Protocol:** Append concise entries below (keep entries <10 lines for token efficiency). Archive older quarters to `docs/archive/`.
> **Entry format:** `## [YYYY-MM-DD HH:MM] Title` → `Goal`, `Changes`, `Why`, `Verified`.

---

## 📦 Archived Milestones (Oct 2026)

> Full verbatim session logs preserved in **[docs/archive/log-2026-10.md](docs/archive/log-2026-10.md)**.

| Date | Milestone | Summary |
|---|---|---|
| `2026-10-11..14` | Bootstrap, `run.sh`, `update-template.sh`, `src/` | Repo setup, multi-stack runner, upstream sync engine, 6-layer Clean Architecture |
| `2026-10-20..24` | Tokens, `workspace/`, UI Theme Engine & `ui-themes` | 3-tier design tokens, `workspace/` sandbox, Playwright MCP audits, split out `North-Abyss/ui-themes` |
| `2026-10-29..30` | `v1.0.0–v1.2.0` Governance & Deployments | What/Why docblocks, `PreToolUse` safety hooks, 10 skills, `.agentignore`/`.cursorignore`, `verify_env.py`, `.githooks`, Tauri v2, Docker, lean VPS deploy |

---

## Recent Sessions

## [2026-11-23 12:35] Zed IDE Integration, `deploy-orchestrator` & Antigravity Theme
- **Goal:** Stabilize Zed + ACP workflows, unify visual look with Antigravity IDE, and add the 11th skill.
- **Changes:** Added `.zed/{settings,tasks}.json`, `skills -> .agents/skills` symlink, `deploy-orchestrator/SKILL.md`, `zed_{settings,tasks,antigravity_theme}.template.json`, `SAFE_READ_COMMANDS` fast-path in `hook_safety_gate.py`. Fixed Zed serde `name: "Default"`, `"enable_all_context_servers": false`, `Symbols Icon Theme`, Ubuntu Mono/Sans fonts.
- **Why:** Prevents 120s MCP spawn timeouts and serde crashes while matching Antigravity IDE ergonomics.
- **Verified:** `24/24` tests, `--audit`, `Zed.log` clean.

## [2026-11-26 12:25] Zed Smart Permissions, ACP Safety Gate & Portable Configs
- **Goal:** Auto-allow safe operations while blocking destructive/remote commands across Zed Native, OpenCode, and `antigravity-acp`, plus pin JetBrains Mono & `VSCode Dark Modern`.
- **Changes:** Added `--acp-deny` + `_strip_non_executable_payloads()` to `hook_safety_gate.py`; added `zed_user_preferences.template.json`, `antigravity_hooks.template.json`, `opencode.template.jsonc`, `opencode_agents/`, and `--zed-only`/`--opencode-only` in `setup_mcp.sh`; authored `docs/guides/{Guide-ZED.md,zed_portable_configs.md}` with Rust-regex-safe patterns and `auto_install_extensions`.
- **Why:** Eliminates permission fatigue on reads/tests while keeping destructive/SSH actions gated globally without heredoc false positives.
- **Verified:** `30/30` tests, `opencode debug config`, `--audit`.

## [2026-11-26 15:10] v1.3.0 — Consolidation & UI Theme Offload
- **Goal:** Remove duplicate tooling/rules, offload inline 22-preset theme bundle to `North-Abyss/ui-themes`, and formalize SemVer `VERSION`.
- **Changes:** Standardized on `verify_template.py` (removed `verify_template.mjs` & duplicate hook), compacted `.agents/rules/project-rules.md`, `agent-rules.md`, `src/themes/README.md`, `docs/guides/ui_theme_catalog.md`; merged `--package web|server` in `run.sh`; extended `--clean`; created `VERSION` (`1.3.0`) + `CHANGELOG.md`.
- **Why:** Eliminates ~35 redundant assets/prose blocks duplicating `North-Abyss/ui-themes` and keeps one zero-dep Python auditor.
- **Verified:** `32/32` tests, `--audit`, pushed `8fb6757` (tag `v1.3.0`).

## [2026-11-26 22:46] v1.4.0 — Downstream Project Backports
- **Goal:** Backport proven improvements from 17+ PT-derived repos (`ggs-hotelMS`, `APIFY`, `ECOM-SAA`) into master PT.
- **Changes:** `git-sync.sh` v0.6.0 (flag guards, `-d/--deploy`, `-f/--force-deploy`, remote branches, `read -r -p`); `run.sh` safe `--package`/`--deploy` parsing + NVM PATH discovery; `verify_code_rules.py` added `dist-playbox`; created `config/docker/.dockerignore.template`; updated `VERSION` (`1.4.0`) & ADR-013.
- **Why:** Prevents downstream divergence by upstreaming recurring CLI/Docker/auditor fixes.
- **Verified:** `36/36` tests, `--audit`, pushed `841fd32`.

## [2026-11-27 09:30] Finish Backports, Modular Python Auditors & Log Token Optimization
- **Goal:** Complete remaining downstream refactors (`verify_*.py`, `AGENTS.md`, `mcp-tooling`), sync `README.md`/`update-template.sh`, and heavily token-optimize `log.md`.
- **Changes:**
  - Refactored `verify_template.py`, `verify_code_rules.py`, and `verify_env.py` with clean modular helpers and compiled regex constants (preserving Python 3.8+ compatibility and 11 canonical skills).
  - Added `config/docker/.dockerignore.template` to `MANAGED_FILES` in `update-template.sh`; updated `README.md` (`v1.4.0` + `-d` deploy example) & `TODO.md`.
  - Added build resource check (`free -h && nproc`) to `AGENTS.md` and `context7`/`fetch_markdown` doc recipe to `.agents/skills/mcp-tooling/SKILL.md`.
  - Archived Oct 2026 sessions verbatim to [docs/archive/log-2026-10.md](docs/archive/log-2026-10.md) and ignored `docs/archive/`, `workspace/docs/`, `*.log` in `.agentignore`/`.cursorignore`, shrinking `log.md` by ~90%.
  - Added 5 unit tests across `test_deployment_scripts.py` and `test_verify_code_rules.py` (Dart/Python class docblocks, strict `verify_env`, `update-template.sh` dotfile sync, `README.md` version parity).
- **Why:** Mandatory startup reads (`AGENTS.md` → `agent-memory.md` → `log.md`) were consuming ~16k tokens per session on stale logs; modular auditors match downstream cleanliness without breaking Python 3.8+.
- **Verified:** `41/41` unit tests, `./run.sh --test && ./run.sh --build && ./run.sh --audit`.

## [2026-11-27 09:34] Backport `ggs-hotelMS` Agent Rules into PT
- **Goal:** Audit `ggs-hotelMS` `AGENTS.md` and `agent-rules.md` and upstream universal agent guardrails into PT.
- **Changes:** Added TTY-safe resource monitoring (`free -h && nproc && top -bn1`), direct remote/live-stack guardrails, hardcoded-secret/env-parity prohibition, `./git-sync.sh --deploy` + conventional commit types, and compact **Subagent Layer Ownership** contracts in [AGENTS.md](AGENTS.md) (`GEMINI.md` symlinked) & [agent-rules.md](agent-rules.md), backed by `test_agents_md_contains_backported_guardrails`.
- **Why:** Captures `ggs-hotelMS`'s battle-tested multi-agent safety, headless `top -bn1` hang prevention, and layer ownership rules cleanly for all downstream projects.
- **Verified:** `./run.sh --test` (42 tests OK), `./run.sh --build`, `./run.sh --audit`.

## [2026-11-27 09:56] v1.5.0 — Team TUI Dashboard, 6-Level Severity Roster & Low-Token Debug Mode
- **Goal:** Add scaling team governance (roles, CODEOWNERS, multi-dev worktree rules, 6-level severity + rework roster), simple CLI/`btop`-style TUI (`./team.sh`), and low-token AI testing/debugging flags.
- **Changes:** Created `team.sh`, `scripts/dev/team.sh`, `scripts/dev/team_ui.py` (curses + `--snapshot` + IT glossary), `.github/CODEOWNERS.template`, `.github/ISSUE_TEMPLATE/bounty_task.md`, `config/ci/bounty-pr-sync.yml`, `docs/guides/TEAM_WORKFLOW.md`, and `tests/unit/test_team_cli.py`; added `--only`, `--quiet`, `-x`, `--team`, and compact failure log slicing to `run.sh` + `verify_web.sh`; updated `verify_template.py`, `update-template.sh`, skills, `VERSION` (`1.5.0`), and `ADR-014`.
- **Why:** Keeps team issues/PRs/accountability 1-command simple without extra servers while cutting AI bug-fix token burn via scoped quiet test runs and truncated error traces.
- **Verified:** `./run.sh --test --only tests/unit/test_team_cli.py --quiet`, full `./run.sh --test && ./run.sh --build && ./run.sh --audit`.

## [2026-11-27 10:16] Upgrade Team TUI to TrueColor `btop` Grid, Simple Bug Names & OSS Links
- **Goal:** Upgrade `team_ui.py` to match native `btop` aesthetics inside compact IDE terminals (135x19+), simplify 6-level bug names (`Blocker -> Polish`), rename Help to `[?] Help`, and wire optional OSS TUIs (`gh-dash`, `lazygit`).
- **Changes:** Rewrote `scripts/dev/team_ui.py` using pure Python 24-bit TrueColor ANSI + `termios` raw keys, 2-column responsive `¹activity`/`²roster`/`³issues`/`⁴prs` panels with Braille sparklines & green-yellow-red `■■■` meters adapting down to 14 rows; updated `sev:blocker|critical|high|normal|minor|polish` across `team.sh`, `bounty_task.md`, `TEAM_WORKFLOW.md`, and `tests/unit/test_team_cli.py`; added `./team.sh dash` (`gh-dash`) and `./team.sh git` (`lazygit`).
- **Verified:** `48/48` unit tests (`--quiet`), `135x19` snapshot preview, `--build`, `--audit`.

## [2026-11-27 10:40] Sub-30ms Cache-First GraphQL Boot & 4-Panel Color Wheel
- **Goal:** Eliminate 3s startup wait & `Ctrl+C` traceback in `./team.sh`, add distinct `btop`-style multi-section colors + 360° HSL Color Wheel, and handle missing `lazygit` cleanly inside the UI.
- **Changes:** Added `<2ms` local `.git` parser, warm cache (`workspace/tmp/.team_cache.json`), single batched `gh api graphql` async background sync, 6 multi-hue themes (`[t]`), 360° HSL Color Wheel (`[w]` / `[`/`]`), per-`@developer` pastel colors, clean `KeyboardInterrupt` cleanup, and non-blocking footer toast when `lazygit`/`gh-dash` is absent.
- **Verified:** `50/50` unit tests (`--quiet`), GraphQL + cache + Color Wheel tests, `--build`, `--audit`.

## [2026-11-27 10:52] Added Git/PR/Jira Learning Handbook & Team SOP (`LEARNING_GIT_JIRA_AND_TEAM.md`)
- **Goal:** Create beginner-friendly docs explaining Git PRs, Jira hierarchies, team instructions, documentation ownership, and a 4-week learning roadmap using memorable Idli/Dosa/Samosa analogies.
- **Changes:** Added [specs/learning_git_jira_team_guide.md](specs/learning_git_jira_team_guide.md), [docs/guides/LEARNING_GIT_JIRA_AND_TEAM.md](docs/guides/LEARNING_GIT_JIRA_AND_TEAM.md), linked in `TEAM_WORKFLOW.md` & `README.md`, registered in `verify_template.py` & `update-template.sh`, and added `test_learning_git_jira_and_team_guide_exists`.
- **Verified:** `./run.sh --test --quiet`, `./run.sh --build`, `./run.sh --audit`.

## [2026-11-27 10:59] Standardize `LEARNING_GIT_JIRA_AND_TEAM.md` with Real-World IT Explanations
- **Goal:** Replace playful food analogies with clean, standard software engineering analogies and terminology.
- **Changes:** Rewrote `docs/guides/LEARNING_GIT_JIRA_AND_TEAM.md`, updated `TEAM_WORKFLOW.md`, `specs/learning_git_jira_team_guide.md`, and `test_learning_git_jira_and_team_guide_exists`.
- **Verified:** `51/51` unit tests (`--quiet`), `--build`, `--audit`, synced to GitHub.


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
