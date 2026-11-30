# ⚡ Zed IDE Power Guide: OpenCode, Subagents & Smart Destructive-Only Permissions

> **Target Environment:** Zed `1.30.x` (Linux / VSCode Keymap) + OpenCode `v2.4.x` (ACP) + Google Antigravity (`antigravity-acp`)  
> **Template Integration:** [AGENTS.md](../../AGENTS.md) │ [.zed/settings.json](../../.zed/settings.json) │ [.zed/tasks.json](../../.zed/tasks.json) │ [scripts/dev/hook_safety_gate.py](../../scripts/dev/hook_safety_gate.py) │ [Portable Config Snapshot](zed_portable_configs.md)

---

## 1. Mental Model: The 3 Agent Engines Inside Zed

Zed's Agent Panel hosts multiple AI engines under one roof. **Knowing which engine owns your current thread is the key** to configuring permissions, models, and subagents without frustration:

| Thread Type                           | Who Runs Tools & Prompts?    | Where Permissions Are Controlled                                                                                   | Where Subagents Live                                                                         |
| :------------------------------------ | :--------------------------- | :----------------------------------------------------------------------------------------------------------------- | :------------------------------------------------------------------------------------------- |
| **Zed Agent** (Native)                | Zed itself                   | `~/.config/zed/settings.json` → `agent.tool_permissions` + `agent.sandbox_permissions`                             | Built-in `spawn_agent` tool (`agent.subagent_model`)                                         |
| **OpenCode** (External ACP)           | `opencode acp` subprocess    | `~/.config/opencode/opencode.jsonc` (global) or `<project>/opencode.jsonc`                                         | Built-in (`general`, `explore`) + `~/.config/opencode/agents/*.md` / `.opencode/agents/*.md` |
| **Google Antigravity** (External ACP) | `antigravity-acp` subprocess | `agent_servers.antigravity-acp.default_config_options.mode` + `~/.gemini/config/hooks.json` + `.agents/hooks.json` | Native Antigravity subagents (`invoke_subagent`)                                             |
| **Terminal Thread**                   | Your shell (`bash`/`zsh`)    | Direct interactive shell                                                                                           | Run any CLI (`opencode`, `agy`, `./run.sh`) directly                                         |

> [!IMPORTANT]
> Zed's `agent.tool_permissions` setting **only governs Zed's Native Agent**. External ACP agents run their own permission engines: **OpenCode** reads `~/.config/opencode/opencode.jsonc`, and **Antigravity-ACP** uses its ACP session mode (`default` / `auto_edit` / `yolo`) paired with `PreToolUse` hooks (`~/.gemini/config/hooks.json` and `.agents/hooks.json`).

---

## 2. Smart Permissions: Auto-Allow Safe Work, Ask ONLY on Destructive Commands

By default, Zed prompts you on almost every tool action (`Allow once`, `Always allow`, `Deny`). You can invert that behavior so normal reading, editing, testing, and building run uninterrupted, while **only destructive, irreversible, or sensitive commands pause and ask for confirmation**.

### 2A. Zed Native Agent Setup (`~/.config/zed/settings.json`)

Zed evaluates `agent.tool_permissions` in strict priority order:

1. **Built-in hard blocks** (e.g., `rm -rf /`, `rm -rf ~`, `rm -rf .`) — always blocked.
2. `always_deny` — auto-blocked even when default is `"allow"`.
3. `always_confirm` — **always pops the confirmation prompt**, even when default is `"allow"`.
4. `always_allow` — auto-approved.
5. Tool-level `default` (e.g., `tools.delete_path.default`).
6. Global `tool_permissions.default`.

Add `"agent.tool_permissions"` to `~/.config/zed/settings.json` (or `.zed/settings.json` per project):

- **Full ready-to-paste config:** [config/mcp/zed_user_preferences.template.json](../../config/mcp/zed_user_preferences.template.json) (also in [zed_portable_configs.md](zed_portable_configs.md)).
- **Core rule set:** `default: "allow"`, `terminal.default: "allow"`, `edit_file`/`write_file.default: "allow"` (confirming `.env*`, `secrets/`, `*.pem|*.key`), `delete_path` allowing only `workspace/(tmp|audit)/`, `always_deny` for `rm -rf /|~|$HOME`, `mkfs|dd|wipefs|fdisk|parted`, fork bombs, and `always_confirm` for `rm`, `rmdir`, `sudo`, `git reset --hard|clean|branch -D|push`, `DROP|TRUNCATE`, `ssh|scp|rsync`, `deploy_server.sh`, `docker rm|rmi|prune`, `kill -9|pkill|killall`, `chmod|chown -R`.

#### Key Details for Zed `tool_permissions`

- **Chained commands are parsed automatically:** If an agent runs `ls && git reset --hard`, Zed splits the sub-commands and triggers `always_confirm` because `git reset --hard` matched.
- **Rust Regex Syntax (No Lookarounds):** Matching is case-insensitive by default (`"case_sensitive": false`). Double-escape backslashes inside JSON (`\\b`, `\\s`, `\\.`), and **never use lookahead/lookbehind** like `(?!...)` or `(?<=...)`—Zed's Rust `regex` engine rejects lookarounds.
- **UI & Regex Tester:** Press `Ctrl+,` → **AI** → **Tool Permissions** (or Command Palette → `zed: open settings` → search `tool_permissions`). Each tool page has a **"Test Your Rules"** input box where you can paste commands like `git status` vs `git reset --hard` to verify whether they resolve to `allow`, `confirm`, or `deny`!
- **Add OS Sandboxing (Defense in Depth):** On Linux, ensure `bubblewrap` (`bwrap`) is installed (`sudo apt install bubblewrap` or `pacman -S bubblewrap`). Zed's sandbox prevents auto-allowed terminal commands from mutating `.git/` or files outside your project without prompting. Pre-approve safe sandbox hosts under `agent.sandbox_permissions.network_hosts` (see template).

---

### 2B. OpenCode Setup (`~/.config/opencode/opencode.jsonc`)

When using **OpenCode** (`v2.4.1` in Zed's ACP registry), permissions live in OpenCode's config file—not Zed's `settings.json`.

- **Global config (all projects):** `~/.config/opencode/opencode.jsonc`
- **Per-project override:** `<project-root>/opencode.jsonc`
- **Evaluation rule:** OpenCode evaluates `"permissions"` **top-to-bottom, and the LAST matching rule wins**. Put broad `"allow"` rules first (`* -> allow`) and specific `"ask"` / `"deny"` destructive rules last (`rm -rf /*`, `sudo *`, `git push *`, `*.env*`).
- **V2 Schema Note:** Always use V2 field names (`permissions`, `shell`, `subagent`)—not deprecated V1 names (`permission`, `bash`, `task`).
- **Full ready-to-paste config:** Install via `./scripts/dev/setup_mcp.sh --opencode-only` from [config/mcp/opencode.template.jsonc](../../config/mcp/opencode.template.jsonc) (or copy from [zed_portable_configs.md](zed_portable_configs.md)).

> [!TIP]
> **Shell Scanner Protection:** OpenCode parses chained commands (`echo hi && rm -rf build`). Each subcommand is checked individually against your `"shell"` rules. Notice that a trailing `*` in OpenCode (like `"git push *"`) matches both `git push` with no arguments and `git push origin main`.
>
> **Beware "Allow Always" in the UI:** When an `ask` prompt appears in Zed, choosing **Allow once** approves only that invocation, whereas **Always allow** saves a persistent project-scoped allow rule (e.g., `shell: rm * -> allow`). Reserve **Allow always** for safe prefixes like `pytest *` or `./run.sh *`, never for `rm *`!

---

### 2C. Google Antigravity (`antigravity-acp`) Setup — Zero Read Prompts + Destructive Gate

By default, **Antigravity-ACP** starts every new thread in `default` mode:

- Built-in file-read tools (`view_file`, `client_view_file`, `list_directory`) auto-allow, **but every `run_command` (even `ls`, `git status`, `python3`) prompts** with `Allow Always (risky) / Allow / Deny`.
- Worse, Antigravity-ACP caches `"Allow Always (risky)"` by the **exact `CommandLine` string** for that session only—so changing one flag or script re-prompts every single time.
- Antigravity-ACP has 3 session modes (`default`, `auto_edit`, `yolo`), and its `PreToolUse` hook engine (`ExternalPreToolCallDecideHook`) enforces `"decision": "deny"` (whereas `"decision": "ask"` only pauses inside Antigravity IDE/CLI, not over ACP).

**The Clean Fix (Two Layers Working Together):**

1. **Pin `"mode": "yolo"` in `~/.config/zed/settings.json`** so read-only inspections, tests, builds, searches, and in-workspace edits run smoothly without repetitive popups:
   ```json
   "agent_servers": {
     "antigravity-acp": {
       "type": "registry",
       "default_config_options": {
         "model": "gemini-4-hydrogen",
         "mode": "yolo"
       }
     }
   }
   ```
2. **Enforce Destructive Safety Globally via `PreToolUse` (`~/.gemini/config/hooks.json`) + Per-Project ([.agents/hooks.json](../../.agents/hooks.json)):**
   - [scripts/dev/hook_safety_gate.py](../../scripts/dev/hook_safety_gate.py) (installed globally to `~/.gemini/config/acp_safety_gate.py`) intercepts every `run_command`/`shell`/`execute_command` call **before execution**, even in `yolo` mode.
   - Safe commands (`ls`, `cat`, `git status`, `python3`, `./run.sh --test`, `rm -rf workspace/tmp/...`) pass immediately.
   - Destructive commands (`rm`, `rmdir`, `sudo`, `mkfs`/`dd`, `git reset --hard`, `git clean -f`, `git branch -D`, `git push -f`, `DROP`/`TRUNCATE`, `ssh`/`scp`, `rsync ...@`, `deploy_server.sh`, `docker system prune`/`rm`, `kill -9`, `chmod/chown -R`) are **blocked at the harness boundary (`"decision": "deny"`)** when running under `antigravity-acp`, forcing the agent to stop and ask you explicitly in chat before proceeding.

---

## 3. How to Use Subagents in OpenCode & Zed

Subagents solve the two biggest problems in AI coding: **context window bloat** and **burning expensive model quota on simple search/review tasks**. A subagent runs in its own isolated child session with fresh context and returns only the distilled result to your main thread.

### 3A. Subagents Inside OpenCode (`opencode` v2.4.1)

OpenCode ships with built-in agents and lets you define custom subagents in Markdown or `opencode.jsonc`:

- **Built-in Primary Agents:** `build` (full access), `plan` (read-only planner; edits denied except plan files)
- **Built-in Subagents:**
  - `general` — multi-step research & parallel execution subagent
  - `explore` — fast codebase exploration subagent (read/search only)

#### Creating Custom Subagents (Markdown Files)

Save agent files globally in `~/.config/opencode/agents/<name>.md` or per-project in `.opencode/agents/<name>.md` (pre-packaged in [config/mcp/opencode_agents/](../../config/mcp/opencode_agents/)):

**Example 1 — Read-Only Code & "What & Why" Reviewer (`~/.config/opencode/agents/reviewer.md`):**

```markdown
---
description: Audits git diffs for bugs, security issues, and PT What & Why docblock compliance without editing files.
mode: subagent
steps: 10
permissions:
  - action: edit
    resource: "*"
    effect: deny
  - action: shell
    resource: "*"
    effect: deny
  - action: shell
    resource: "git diff *"
    effect: allow
  - action: shell
    resource: "git status *"
    effect: allow
---

Review the current changes against `AGENTS.md` and `specs/`.
Check for:

1. Regressions, edge cases, and missing error handling.
2. Missing `@remarks` / `[WHY]` docblocks on exported symbols.
3. Hardcoded magic colors or scratch files outside `workspace/`.
   List findings in severity order with exact file paths and line numbers.
```

**Example 2 — Fast TDD Runner (`~/.config/opencode/agents/tester.md`):**

```markdown
---
description: Writes and runs unit/E2E tests using ./run.sh --test and reports concise failure diagnostics.
mode: subagent
steps: 12
permissions:
  - action: edit
    resource: "src/*"
    effect: deny
  - action: edit
    resource: "tests/*"
    effect: allow
  - action: shell
    resource: "./run.sh --test*"
    effect: allow
  - action: shell
    resource: "./run.sh --audit*"
    effect: allow
---

Run the project's test suite and fix or add tests under `tests/`.
Never modify production code under `src/`. Report exact failing assertions and tracebacks.
```

> [!NOTE]
> **Optional `model:` per subagent:** Add `model: <provider>/<model-id>` (e.g., a fast/free model for `explore` and `tester`, and a stronger reasoning model for `reviewer`) in the YAML frontmatter. Run `opencode models` in a terminal to see the exact `provider/model` IDs authenticated in your OpenCode setup.

#### How to Trigger Subagents in an OpenCode Thread inside Zed

1. Start an **OpenCode** thread in Zed's Agent Panel (`+` → **OpenCode**).
2. Delegate naturally in your prompt, naming the subagent and task:
   - Single delegation: _"Use the `explore` subagent to map every file touching authentication, then summarize the flow."_
   - Parallel fan-out: _"Run two subagents in parallel: use `reviewer` to audit my current `git diff`, and use `tester` to run `./run.sh --test` and check test coverage."_
3. **Restricting subagent spawning (optional):** In `opencode.jsonc`, you can limit which subagents an agent may launch using `"action": "subagent"`:
   ```jsonc
   {
     "agents": {
       "build": {
         "permissions": [
           { "action": "subagent", "resource": "*", "effect": "allow" },
         ],
       },
     },
   }
   ```
4. **Verify your registered agents anytime** in Zed's terminal:
   ```bash
   ~/.local/share/zed/external_agents/registry/opencode/*/opencode debug agents
   ```

---

### 3B. Subagents in Zed Native Agent (`spawn_agent`)

Zed's Native Agent includes a built-in **`spawn_agent`** tool. When you ask Zed Agent to investigate multiple modules or parallelize research, it spawns subagents with isolated context windows.

**Pro Tip — Route Subagents to a Fast/Cheap Model:**
In `~/.config/zed/settings.json`, set `agent.subagent_model` so your main thread can use a strong reasoning model while background subagents run on a fast model (like Gemini Flash):

```json
{
  "agent": {
    "default_model": {
      "provider": "google",
      "model": "gemini-2.5-flash"
    },
    "subagent_model": {
      "provider": "google",
      "model": "gemini-2.5-flash"
    }
  }
}
```

Prompt example for Zed Agent:

> _"Spawn 2 subagents in parallel: (1) inspect `scripts/dev/` for how `--audit` works, and (2) inspect `config/mcp/` templates. Summarize the findings without reading whole files into this main thread."_

---

### 3C. Parallel Threads & Git Worktree Isolation (Multi-Agent Mastery)

You don't have to keep everything inside one chat thread. Zed's **Threads Sidebar** lets you orchestrate multiple agents simultaneously—even **mixing Zed Agent, OpenCode, Antigravity, and Terminal Threads** side by side:

1. **Open Threads Sidebar:** Press `Ctrl+Alt+J` (focus with `Ctrl+Alt+;`, cycle recent threads with `Ctrl+Tab`).
2. **Switch to Agentic Layout:** Command Palette (`Ctrl+Shift+P`) → `workspace: use agentic layout` (places Agent Panel + Threads Sidebar on the left, code + Project/Git panels on the right).
3. **Isolate Parallel Edits with Git Worktrees:**
   - If **OpenCode** is refactoring `src/backend/` while **Zed Agent** is building UI in `src/frontend/`, prevent file collisions by clicking the **Worktree Picker** in Zed's top title bar (next to the project name) → **Create Worktree**.
   - Zed creates an isolated Git checkout in detached `HEAD` state; you can give each thread its own worktree, review diffs independently, and merge cleanly.
   - Automate setup on new worktrees (e.g., copying `.env` or running `npm install`) with a `create_worktree` hook in `.zed/tasks.json` using `$ZED_WORKTREE_ROOT` and `$ZED_MAIN_GIT_WORKTREE`.

---

## 4. Power-User Tips for Zed IDE (Speed, Context & PT Workflow)

### 4A. Editor & Navigation Speed (VSCode Keymap on Linux)

| Shortcut                   | Action                               | Why It's a Superpower                                                                              |
| :------------------------- | :----------------------------------- | :------------------------------------------------------------------------------------------------- |
| `Ctrl+Shift+P`             | **Command Palette**                  | Run any Zed action without touching the mouse                                                      |
| `Ctrl+P`                   | **Fuzzy File Finder**                | Jump to any file in milliseconds (respects `.gitignore` + `file_scan_exclusions`)                  |
| `Ctrl+Shift+O` / `Ctrl+T`  | **Symbol Outline / Project Symbols** | Jump directly to functions, classes, or headings across the repo                                   |
| `Ctrl+Shift+F`             | **Project Search → Multi-buffer**    | Results open in a **single editable multi-buffer**—edit 15 files in one view and hit `Ctrl+S` once |
| `Ctrl+Enter` _(in editor)_ | **Inline Assistant**                 | Select a function or line, press `Ctrl+Enter`, and transform code in-place with an inline diff     |
| `Ctrl+Shift+R`             | **Review Changes**                   | Opens a multi-buffer diff of all agent edits with per-hunk Accept / Reject buttons                 |
| `Ctrl+Alt+J` / `Ctrl+Tab`  | **Threads Sidebar / Switcher**       | Run & jump between parallel agent threads effortlessly                                             |

### 4B. Agent Panel Power Techniques

- **Surgical Context with `@` and `Ctrl+>`:**
  - Never paste whole files into chat. Select the exact lines in your editor and press `Ctrl+>` (`agent: add selection to thread`) to attach a lightweight `@file#L10-L35` reference.
  - Use `@diagnostics` (sends compiler/linter errors directly), `@diff` (sends current git branch diff), `@thread` (references a prior thread's context), `@skill`, or drag-and-drop PNG screenshots directly into the message box.
  - Need to paste raw code without Zed converting it into an `@`-pill? Use `Ctrl+Shift+V`.
- **Single-File Inline Diff Review:** Add `"single_file_review": true` under `"agent"` in `~/.config/zed/settings.json` to see agent keep/reject hunk controls directly inside open file tabs.
- **Queueing & Steering:** Send follow-up prompts while an agent is still working—they queue automatically. On Zed Agent, toggle **Steer** on a queued message to redirect the agent at its very next tool boundary instead of waiting for the turn to finish.
- **Edit & Rewind Mistakes:** Click any previous user message card in the thread to edit your prompt and re-run from that point cleanly.
- **Keep Context Lean (`/compact` & `New From Summary`):**
  - Type `/compact` in a Zed Agent thread to summarize older turns, or click `+` → **New From Summary** to start a fresh thread seeded with a tight summary.
  - Add `"auto_compact": { "enabled": true, "threshold": "85%" }` under `"agent"` to auto-compact before hitting model limits.
- **Follow the Agent Live:** Click the crosshair icon at the bottom-left of the Agent Panel—or hold `Ctrl` when pressing Enter—to make Zed's editor jump to every file the agent inspects or edits.
- **Background Notifications & Sleep Lock:** Enable `"notify_when_agent_waiting": "primary_screen"` (or `"all_windows"` / `"when_hidden"`) and `"prevent_idle_sleep": true` under `"agent"` so Linux won't suspend mid-generation and notifies you when a confirmation or review is needed.
- **Instant Model Switching:** Press `Ctrl+Alt+/` to open the model picker, star your top models (e.g., `gemini-2.5-flash` + free OpenRouter models), and press **`Alt+L`** to cycle favorites without opening menus.

### 4C. Community Tips & Things to Watch (`r/ZedEditor` + Official Docs)

- **Multi-Cursor Inside Multibuffers:** In `Ctrl+Shift+F` (Project Search) or Project Diagnostics, add cursors with `Alt+Shift+Up/Down` or `Ctrl+D`, edit across multiple files in one view, and press `Ctrl+S` once to save all source files. Press `Ctrl+Enter` inside the search input for multiline queries.
- **Inspect Live Keybinding Contexts:** Before customizing `~/.config/zed/keymap.json`, run `Ctrl+Shift+P` → **`dev: open key context view`** to see the exact active scope (`Workspace > Pane > Editor`).
- **Keep Extensions & Themes Portable:** Set `"auto_install_extensions": { "vscode-dark-modern": true, "symbols": true }` in `settings.json` so your theme & icon pack auto-install on any new machine. Use `"theme_overrides"` (e.g. italic comments or background tweaks) instead of cloning full theme JSONs.
- **Watch #1 — Restricted Mode on New Folders:** Newly opened folders/worktrees start in Restricted Mode (blocking `.zed/settings.json`, LSPs, and MCPs) until you click the trust warning icon in the title bar.
- **Watch #2 — Memory Creep on Marathon Agent Threads:** Even after `/compact` reduces LLM tokens, Zed retains raw tool outputs, diffs, and screenshots in RAM for UI scrolling. Start a fresh thread (**`+` → New From Summary**) or restart Zed after long sessions.
- **Watch #3 — Monorepo Roots, Heavy LSPs & NTFS/FUSE Polling:** Always open narrow project roots (e.g. `/mnt/sda5/Projects/PT`, never `/mnt/sda5/Projects`). On NTFS FUSE mounts (`/mnt/sda5`), Zed uses a `2000ms` poll watcher—keeping `file_scan_exclusions` clean and disabling unused LSPs prevents sluggish saves and CPU spikes.
- **Watch #4 — Engine Config Isolation:** Zed's `agent.tool_permissions`, `auto_compact`, and `default_model` control **Zed Native Agent** only; `antigravity-acp` and `opencode` use their own configs (`default_config_options`, `~/.gemini/config/hooks.json`, `~/.config/opencode/opencode.jsonc`).

---

## 5. PT Project Integration (`.zed/`, Skills & MCPs)

This repository already ships tuned Zed automation in [.zed/settings.json](../../.zed/settings.json) and [.zed/tasks.json](../../.zed/tasks.json):

### 5A. Pre-Wired PT Tasks (`Alt+Shift+R` or `task: spawn`)

Run any of PT's 11 governance and deployment workflows from Zed's task picker without typing commands:

- `PT: Dev Server` (`./run.sh`)
- `PT: Run Tests (TDD)` (`./run.sh --test`)
- `PT: Build Production` (`./run.sh --build`)
- `PT: Quality & Governance Audit` (`./run.sh --audit`)
- `PT: Clean Temp & Audit Media` (`./run.sh --clean`)
- `PT: Safe Git Sync & Push` (`./git-sync.sh`)
- `PT: Configure Universal MCPs` (`./scripts/dev/setup_mcp.sh`)
- `PT: Check Upstream Template Updates` (`./update-template.sh --check`)
- `PT: Package Desktop App (Tauri)` / `PT: Deploy GitHub Pages` / `PT: Deploy Lean Server (VPS)`

### 5B. Using PT's 11 On-Demand Skills in Zed

PT's canonical skills in [.agents/skills/](../../.agents/skills/) (also exposed via the root `skills -> .agents/skills` symlink) are auto-discovered by Zed:

- Open the Skills Manager with `Ctrl+Alt+L` (`...` → **Skills**).
- Invoke any skill explicitly in the Agent Panel with `/spec-planner`, `/tdd-implementer`, `/code-review`, `/circuit-breaker`, `/security-auditor`, `/db-migrator`, `/deploy-orchestrator`, etc., or `@skill`.

### 5C. Why `enable_all_context_servers` Is `false`

In PT's `.zed/settings.json` and `~/.config/zed/settings.json`, `agent.profiles.default.enable_all_context_servers` is intentionally `false` with `"context_server_timeout": 120`:

- Spawning all 9+ `npx` MCP servers (`playwright`, `chrome-devtools`, `stitch`, `memory`, `fetch`, `github`, `sqlite`, `context7`, `sequential-thinking`) simultaneously at startup causes CPU spikes and 60s–120s timeouts.
- Keep them off by default and toggle only the MCP servers needed for your active task (or create specialized Zed Agent Profiles via `agent: manage profiles`—e.g., a **UI Audit** profile with `playwright` + `chrome-devtools` enabled, and a **Coding** profile with zero MCPs for ultra-low token overhead).

---

## 6. Replicating This Setup on Other Systems

All Zed, OpenCode, and Antigravity-ACP preferences (excluding secrets/tokens) are version-controlled in this repository:

- **One-Command Machine Bootstrap:** Run `./scripts/dev/setup_mcp.sh` after cloning PT on any new Linux setup.
- **Full Copy-Paste Config Reference & Window Reload Matrix:** See [docs/guides/zed_portable_configs.md](zed_portable_configs.md).

---

## 7. Troubleshooting & Diagnostics

| Issue                                                 | Quick Diagnostic / Fix                                                                                                                                                                                                                                                         |
| :---------------------------------------------------- | :----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **OpenCode or Antigravity-ACP fails or hangs in Zed** | Command Palette → `dev: open acp logs` to inspect raw ACP JSON-RPC traffic between Zed and the external agent.                                                                                                                                                                 |
| **Settings deserialization error / theme mismatch**   | Inspect `~/.local/share/zed/logs/Zed.log`. Re-run `./scripts/dev/setup_mcp.sh --zed-only` to restore valid `agent.profiles` (`"name": "Default"`), `Google Antigravity Dark` theme, and `Symbols Icon Theme`.                                                                  |
| **OpenCode ignores `opencode.jsonc` changes**         | Run `~/.local/share/zed/external_agents/registry/opencode/*/opencode debug config` and `opencode debug agents` to verify loaded files and rule order, then start a new OpenCode thread in Zed.                                                                                 |
| **Antigravity still asks on read commands**           | Confirm `agent_servers["antigravity-acp"].default_config_options.mode` is `"yolo"` in `~/.config/zed/settings.json`, reload Zed (`workspace: reload`), and start a **new Antigravity thread** (or switch the existing thread's mode selector to **YOLO**).                     |
| **External agent not showing MCP tools**              | Remember `enable_all_context_servers: false` hides Zed MCPs unless enabled in your profile/settings, or configure MCP servers natively in OpenCode (`opencode mcp`).                                                                                                           |
| **Zed still asks on `edit_file` or `terminal`**       | Check if your thread is **Zed Agent** (`~/.config/zed/settings.json` → `agent.tool_permissions`) or **OpenCode** (`~/.config/opencode/opencode.jsonc` → `permissions`), and verify the exact regex/pattern with **"Test Your Rules"** in `Ctrl+,` → `AI` → `Tool Permissions`. |
