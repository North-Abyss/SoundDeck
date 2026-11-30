# Scripts Reference Manual — {{PROJECT_NAME}}

> **Upstream Master:** [North-Abyss/PT](https://github.com/North-Abyss/PT)  
> **Related Documentation:** [agent-rules.md](agent-rules.md) | [src/ARCHITECTURE.md](src/ARCHITECTURE.md)

---

## Directory Organization

```text
scripts/
├── dev/                        # Local development & audit utilities
│   ├── verify_template.py      # Universal zero-dep Python directory governance auditor
│   ├── verify_code_rules.py    # What & Why docblock + theme token auditor
│   ├── verify_env.py           # Environment variable parity validator (.env vs template)
│   ├── hook_safety_gate.py     # Antigravity PreToolUse destructive & remote command gate
│   ├── team.sh                 # Team issues, 6-level severity, bounties, PRs CLI + TUI launcher
│   ├── team_ui.py              # Zero-dep btop-style Team Dashboard & Contributor Roster UI
│   ├── verify_web.sh           # Headless browser verification script
│   └── setup_mcp.sh            # Universal MCP configurator for Antigravity, Zed & OpenCode
├── deployment/                 # Build, packaging & release automation
│   ├── deploy_gh_pages.sh      # Static site publishing to GitHub Pages
│   └── deploy_server.sh        # Zero-downtime lean VPS / bare server deployment
└── README.md                   # This documentation manual
```

---

## Development Scripts (`scripts/dev/`)

### 1. `verify_template.py`

- **Purpose:** Verifies project template integrity, canonical file presence, directory governance, and skill frontmatters.
- **Runtime:** Python 3.8+ (zero external dependencies).
- **Usage:**
  ```bash
  python3 scripts/dev/verify_template.py
  # Or via application runner:
  ./run.sh --audit
  ```
- **Checks:**
  - Presence of all 18 required architecture directories (`src/frontend`, `src/backend`, `src/database`, `src/integrations`, `src/shared`, `src/themes`, `scripts/dev`, `tests/unit`, `.agents/skills`, `workspace/audit`, etc.).
  - Presence of all 17 canonical governance files (`AGENTS.md`, `run.sh`, `git-sync.sh`, `agent-memory.md`, `log.md`, `.agents/hooks.json`, etc.).
  - Validation of all 11 on-demand skills in `.agents/skills/` (valid `SKILL.md` with `name:` and `description:`).
  - Absence of prohibited duplicate root directories (`apps/`, `packages/`, `pb_data/`).

### 2. `verify_code_rules.py`

- **Purpose:** Scans source code for compliance with the "What & Why" documentation standard, module provider headers, and design token rules.
- **Runtime:** Python 3.8+ (stdlib only, zero pip dependencies).
- **Usage:**
  ```bash
  # Soft audit (warns but exits 0):
  python3 scripts/dev/verify_code_rules.py --src src/

  # Strict mode (exits 1 on any violation, ideal for CI):
  python3 scripts/dev/verify_code_rules.py --src src/ --strict
  ```
- **Checks:**
  - Exported functions/methods/classes without docblocks.
  - Docblocks missing rationale (`@remarks` for TS/JS, `[WHY]` for Python/Dart).
  - Raw inline hex colors (`#[0-9a-fA-F]{3,8}`) outside theme token directories.
  - Hardcoded magic numbers in business logic files.

### 3. `verify_env.py`

- **Purpose:** Verifies that all required keys declared in `config/environments/.env.example` are present in `.env`, and detects undocumented keys.
- **Runtime:** Python 3.8+ (zero dependencies).
- **Usage:**
  ```bash
  python3 scripts/dev/verify_env.py
  # Or via application runner:
  ./run.sh --audit
  ```

### 4. `hook_safety_gate.py`

- **Purpose:** Antigravity `PreToolUse` lifecycle hook intercepting destructive shell commands (`git reset --hard`, `git clean`, `rm -rf`, force-push) and unauthorized remote network executions (`ssh`, `scp`, `rsync.*@`, live deploy scripts). Fast-paths and allows safe read inspection commands (`cd`, `ls`, `tree`, `cat`, `grep`, `find`, `git status`).
- **Runtime:** Python 3.8+ (zero dependencies).
- **Usage:**
  ```bash
  echo '{"toolCall":{"name":"run_command","args":{"CommandLine":"git reset --hard"}}}' | python3 scripts/dev/hook_safety_gate.py
  ```

### 5. `verify_web.sh`

- **Purpose:** Headless browser validation using Chromium / Playwright.
- **Usage:**
  ```bash
  ./scripts/dev/verify_web.sh http://localhost:8080
  ```

### 6. `setup_mcp.sh`

- **Purpose:** Universal MCP server configurator supporting both Antigravity IDE (`~/.gemini/config/mcp_config.json`) and Zed IDE (`.zed/settings.json`, `.zed/tasks.json`, and `~/.config/zed/settings.json`).
- **Usage:**
  ```bash
  ./scripts/dev/setup_mcp.sh
  ./scripts/dev/setup_mcp.sh --zed-only
  ./scripts/dev/setup_mcp.sh --antigravity-only
  ./scripts/dev/setup_mcp.sh --dry-run
  ```

---

## Deployment Scripts (`scripts/deployment/`)

### 1. `deploy_gh_pages.sh`

- **Purpose:** Compiles static web assets and publishes them cleanly to the `gh-pages` branch using temporary worktrees.
- **Runtime:** Bash + Git.
- **Usage:**
  ```bash
  ./scripts/deployment/deploy_gh_pages.sh
  ./scripts/deployment/deploy_gh_pages.sh --dry-run
  # Or via application runner:
  ./run.sh --deploy pages
  ```

### 2. `deploy_server.sh`

- **Purpose:** Deploys pre-compiled distributions to remote Linux servers using atomic symlink swaps (`releases/<timestamp>` and `current -> releases/<timestamp>`), shared `.env` linking, and systemd reloading with zero build overhead on the server.
- **Runtime:** Bash + SSH + rsync.
- **Usage:**
  ```bash
  ./scripts/deployment/deploy_server.sh --host 192.168.1.10 --user deploy --service myapp
  ./scripts/deployment/deploy_server.sh --dry-run
  # Or via application runner:
  ./run.sh --deploy server
  ```

---

## Universal Script Conventions

All scripts in this directory must adhere to the following standards:

1. **Header Comment:** Clear purpose description and usage syntax at the top of the file.
2. **Idempotence:** Safe to run repeatedly without unintended side effects.
3. **CLI Help:** Must support `-h` and `--help` flags displaying usage documentation.
4. **Permissions:** Must have executable permissions (`chmod +x`).
5. **Documentation:** Must be registered in this `scripts/README.md` and referenced in `log.md`.
