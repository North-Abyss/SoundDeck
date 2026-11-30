# Changelog — {{PROJECT_NAME}}

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

---

## [v1.5.0] - 2026-11-27
### Added
- **Scaling Team CLI & Zero-Dependency `btop`-Style TUI:** Added root [team.sh](team.sh), [scripts/dev/team.sh](scripts/dev/team.sh), and [scripts/dev/team_ui.py](scripts/dev/team_ui.py) featuring instant cache-first `<25ms` boot + batched `gh api graphql` async background refresh (4.2× faster than serial `gh` calls), 6 multi-hue themes (`[t]`) + 360° HSL Color Wheel (`[w]` / `[`/`]`) with distinct section & developer handle colors, Braille sparklines, gradient meters, plain-English 6-level bug severities (`sev:blocker` S0 through `sev:polish` S5), rework tracking, `[?] Help`, and in-UI notices for `gh-dash` / `lazygit`.
- **Team Governance & Bounty/PR Templates:** Added [.github/CODEOWNERS.template](.github/CODEOWNERS.template), [.github/ISSUE_TEMPLATE/bounty_task.md](.github/ISSUE_TEMPLATE/bounty_task.md), [config/ci/bounty-pr-sync.yml](config/ci/bounty-pr-sync.yml), updated [.github/PULL_REQUEST_TEMPLATE.md](.github/PULL_REQUEST_TEMPLATE.md), and published [docs/guides/TEAM_WORKFLOW.md](docs/guides/TEAM_WORKFLOW.md).
- **Low-Token AI Testing & Debugging Modes:** Added `--only <target>`, `-q/--quiet`, `-x/--fail-fast`, `--team`, and compact failure log capture (`workspace/tmp/last_test_failure.log`, 35-line tail) to [run.sh](run.sh); updated [scripts/dev/verify_web.sh](scripts/dev/verify_web.sh) to save browser traces into `workspace/audit/` and cap console output to top 5 unique errors.
- Added [tests/unit/test_team_cli.py](tests/unit/test_team_cli.py) (6 tests covering `team.sh` dry-run, 6-level severities, rework score deductions, TUI snapshot/IT glossary, and scoped `--only --quiet` test runner).
### Changed
- Updated [workspace/README.md](workspace/README.md) with multi-developer scratch subdirectories and `--worktree` isolation rules.
- Updated [AGENTS.md](AGENTS.md), [tdd-implementer](.agents/skills/tdd-implementer/SKILL.md), [circuit-breaker](.agents/skills/circuit-breaker/SKILL.md), and [antigravity_token_optimization_guide.md](docs/guides/antigravity_token_optimization_guide.md) with scoped low-token debugging discipline.
- Registered new team scripts and templates in [scripts/dev/verify_template.py](scripts/dev/verify_template.py), [update-template.sh](update-template.sh), [scripts/README.md](scripts/README.md), and [zed_tasks.template.json](config/mcp/zed_tasks.template.json).

## [v1.4.0] - 2026-11-26
### Added
- Deploy fast-path in `git-sync.sh` (`-d/--deploy`, `-f/--force-deploy`): empty commit + push + optional `gh run watch` to trigger CI/deploy pipelines without code changes.
- Docker anti-leak `.dockerignore.template` in `config/docker/` preventing agent governance files (`AGENTS.md`, `.agents/`, `specs/`, `workspace/`, `log.md`) from leaking into container images (backported from APIFY).
- NVM and `~/.local/bin` PATH auto-discovery in `run.sh` for headless agent shells where `node`/`npm` are not in default PATH.
- Remote tracking branch listing in `git-sync.sh` interactive branch picker.
- 4 new unit tests: `test_git_sync_version_and_help`, `test_run_sh_safe_arg_parsing`, `test_docker_ignore_template_exists`, `test_verify_code_rules_excludes_dist_playbox`.
### Changed
- Hardened `git-sync.sh` arg parsing: `-m`, `-b`, `-t` now guard against flag-swallowing with `[[ -n "$2" && ! "$2" =~ ^- ]]` before `shift 2` (backported from ggs-hotelMS).
- Hardened `run.sh` arg parsing: `--package` and `--deploy` safely default when no target follows (prevents crash on `./run.sh --package --test`).
- Replaced all `read -p` with `read -r -p` across `git-sync.sh` and `update-template.sh` (ShellCheck SC2162).
- Added `dist-playbox` to `EXCLUDED_DIRECTORIES` in `verify_code_rules.py`.
- Bumped `git-sync.sh` version header from `v0.4.0` to `v0.6.0` and `VERSION` variable from `v0.5.0` to `v0.6.0`.
### Fixed
- `git-sync.sh` header version mismatch (`v0.4.0` comment vs `v0.5.0` variable) unified to `v0.6.0`.

## [v1.3.0] - 2026-11-26
### Added
- Root SemVer release marker `VERSION` (`1.3.0`) validated against `CHANGELOG.md` in unit tests.
- Native Zed IDE & OpenCode integration: `.zed/settings.json`, `.zed/tasks.json`, 9 on-demand MCP context servers, `Google Antigravity Dark` Zed theme, `VSCode Dark Modern` + `JetBrains Mono` / `.ZedSans` defaults, autosave, and runtime idle/compaction guards.
- 11th canonical skill (`deploy-orchestrator`) and root `skills -> .agents/skills` symlink.
- Portable configuration templates (`config/mcp/zed_user_preferences.template.json`, `antigravity_hooks.template.json`, `opencode.template.jsonc`, `opencode_agents/`) and automated global `~/.gemini/config/acp_safety_gate.py` setup in `scripts/dev/setup_mcp.sh`.
- Zed power-user guide (`docs/guides/Guide-ZED.md`) and portable bootstrap guide (`docs/guides/zed_portable_configs.md`).
- External UI Theme pointer in `src/themes/README.md` linking to [`North-Abyss/ui-themes`](https://github.com/North-Abyss/ui-themes) (34 Vanilla CSS themes & 11 palettes).
### Changed
- Standardized on `scripts/dev/verify_template.py` as the single zero-dependency template governance auditor across `run.sh`, `update-template.sh`, and `scripts/README.md`.
- Upgraded `scripts/dev/hook_safety_gate.py` with `--acp-deny` support for Antigravity-ACP and heredoc/quoted-prose false-positive stripping.
- Consolidated `.agents/rules/project-rules.md`, `agent-rules.md`, `docs/guides/Guide-ZED.md`, and `docs/guides/ui_theme_catalog.md` to eliminate duplicated prose and raw config blocks.
- Simplified `run.sh` (`--audit`, `--package`, `--clean`, immediate `$ENV_FILE` sourcing).
### Removed
- Redundant Node template auditor (`scripts/dev/verify_template.mjs`, `tests/unit/test_verify_template.test.mjs`) and duplicate `.agents/scripts/dev/hook_safety_gate.py`.
- Heavyweight inline 22-preset theme showcase bundle (`src/themes/index.css`, `src/themes/presets/*`, `src/themes/showcase.html`, `src/themes/tokens/primitives.css`, `docs/guides/assets/themes/*`), offloaded to `North-Abyss/ui-themes`.

## [v1.2.0] - 2026-10-30
### Added
- Context window shielding files: `.cursorignore` and `.agentignore` stripping lockfiles, build distributions, and transient test logs (saving 50–80% tokens).
- Remote network execution safety interceptor in `scripts/dev/hook_safety_gate.py` guarding against unauthorized `ssh`, `scp`, and remote `rsync` executions.
- Zero-dependency environment variable parity auditor: `scripts/dev/verify_env.py`.
- Zero-dependency native pre-commit quality gate: `.githooks/pre-commit` configured via `git config core.hooksPath .githooks`.
- Canonical application specification blueprint template: `docs/APP_SPEC.md.template`.
- Full-stack Docker Compose starter templates in `config/docker/` (`compose.dev.yml`, `compose.prod.yml`, `Dockerfile.web.template`).
### Changed
- Integrated environment parity validation into `./run.sh --audit`.
- Updated `init.sh` to initialize `workspace/audit` and configure `.githooks` automatically.
- Updated `update-template.sh` to synchronize new context ignore files, git hooks, and docker templates downstream.

## [v1.1.0] - 2026-10-30
### Added
- Lean zero-downtime server deployment automation: `scripts/deployment/deploy_server.sh` and `config/ci/deploy-server.yml` with Capistrano-style atomic symlinks.
- GitHub Pages zero-config publishing automation: `scripts/deployment/deploy_gh_pages.sh` and `config/ci/pages.yml`.
- Native desktop compilation harness with Tauri v2 in `packaging/desktop/` and `config/ci/desktop-release.yml`.
- Universal zero-dependency Python template governance auditor: `scripts/dev/verify_template.py`.
- Application runner modes: `./run.sh --package <desktop|web|server>` and `./run.sh --deploy <pages|server>`.

## [v1.0.0] - 2026-10-29
### Added
- What & Why function and provider documentation standard across `src/ARCHITECTURE.md` and `agent-rules.md`.
- Antigravity lifecycle hooks configuration (`.agents/hooks.json`) and safety gate proxy.
- 10 canonical on-demand skills suite in `.agents/skills/`.
- Automated code rules and hex color auditor: `scripts/dev/verify_code_rules.py`.

---

## [v0.1.0] - {{INITIAL_DATE}}
### Added
- Initial project structure created.
- Development and deployment configuration directories (`config/`, `docs/`, `scripts/`, `src/`, `tests/`).
- Automated branch synchronization and release management script.
