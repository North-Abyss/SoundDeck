# 📦 Portable Zed, OpenCode & Antigravity-ACP Bootstrap Guide

> **Purpose:** Replicate your complete Zed IDE + Zed Native Agent + OpenCode ACP + Google Antigravity-ACP permissions, subagents, theme, fonts, and safety gates on any fresh Linux machine in under 2 minutes.  
> **Companion Guide:** [Guide-ZED.md](Guide-ZED.md)  
> **Tracked Templates:** [zed_user_preferences.template.json](../../config/mcp/zed_user_preferences.template.json) │ [zed_settings.template.json](../../config/mcp/zed_settings.template.json) │ [antigravity_hooks.template.json](../../config/mcp/antigravity_hooks.template.json) │ [opencode.template.jsonc](../../config/mcp/opencode.template.jsonc) │ [reviewer.md](../../config/mcp/opencode_agents/reviewer.md) │ [tester.md](../../config/mcp/opencode_agents/tester.md)

---

## 1. One-Command Bootstrap on a New System

1. **Install Prerequisites (Linux):**
   - **Zed IDE:** `curl -f https://zed.dev/install.sh | sh`
   - **Bubblewrap Sandbox (recommended for Zed Agent):** `sudo apt install bubblewrap` (Debian/Ubuntu) or `sudo pacman -S bubblewrap` (Arch)
   - **Node.js + Python 3 + Git:** Ensure `npx` and `python3` are on `$PATH`.
   - **Zed External Agents (inside Zed):** Open Command Palette (`Ctrl+Shift+P`) → `agent: open acp registry` (or **Agent Panel → `+` → External Agents**) and install **OpenCode** and **Antigravity-ACP**, then sign in once via OAuth.
2. **Clone PT (or any project synced from `North-Abyss/PT`) and run:**
   ```bash
   ./scripts/dev/setup_mcp.sh
   ```
   That single idempotent script installs:
   - `~/.config/zed/settings.json` (merges `agent_servers`, Antigravity-ACP `mode: "yolo"`, Zed Native `agent.tool_permissions`, `single_file_review`, `subagent_model`, `Google Antigravity Dark` theme, `Symbols Icon Theme`, Ubuntu Sans fonts, and 9 on-demand MCP servers with `enable_all_context_servers: false`)
   - `~/.config/zed/themes/antigravity.json`
   - `~/.config/opencode/opencode.jsonc` & `~/.config/opencode/agents/{reviewer,tester}.md`
   - `~/.gemini/config/hooks.json` & `~/.gemini/config/acp_safety_gate.py` (global Antigravity-ACP safety gate across all workspaces)
   - `<repo>/.zed/settings.json` & `<repo>/.zed/tasks.json`
3. **Reload Zed (`Ctrl+Shift+P` → `workspace: reload` or restart Zed)** and open a fresh Agent thread.

> [!NOTE]
> **Secrets Never Stored in Git:** OAuth tokens (`~/.gemini/antigravity-acp/acp_token.json`), OpenCode credentials, and API keys (`GITHUB_PERSONAL_ACCESS_TOKEN`, `OPENROUTER_API_KEY`, `GEMINI_API_KEY`) are **excluded** from tracked templates and remain machine-local.

---

## 2. Reload Behavior Matrix (What Applies Live vs New Thread vs Reload)

| Engine / Component | What Changed | Applies Automatically? | Exact Action Needed |
| :--- | :--- | :--- | :--- |
| **Zed Native Agent & UI** | `~/.config/zed/settings.json` (`agent.tool_permissions`, theme, fonts, `subagent_model`) | Yes — Zed hot-reloads `~/.config/zed/settings.json` immediately | **Window reload (`workspace: reload`) or restart is optional**; recommended once to verify clean `~/.local/share/zed/logs/Zed.log`. |
| **Google Antigravity (`antigravity-acp`)** | `agent_servers.antigravity-acp.default_config_options.mode = "yolo"` | Applies to **new threads** after ACP server restarts | **Reload Zed (`workspace: reload`)** or restart Zed, then start a **new Antigravity thread** (or switch the existing thread's mode picker in the bottom bar from **Default** → **YOLO**). |
| **Antigravity Safety Gate Hook** | `~/.gemini/config/hooks.json` & `.agents/hooks.json` (`acp_safety_gate.py`) | Loaded on **new sessions** / refreshed per tool call | Start a **new Antigravity thread** (or reload Zed) so `agy_acp_server` initializes `ExternalPreToolCallDecideHook` with the global hooks config. |
| **OpenCode (`opencode acp`)** | `~/.config/opencode/opencode.jsonc` & `~/.config/opencode/agents/*.md` | Loaded when OpenCode ACP starts | Start a **new OpenCode thread** (or reload Zed). Existing open threads keep their old mode/config snapshot. |

---

## 3. Portable Config Snapshot (Zero-Secret Reference)

If setting up manually without cloning PT, copy these exact files:

### 3A. `~/.config/zed/settings.json` (User Preferences + Tool Permissions + ACP Defaults)

> Tracked source: [config/mcp/zed_user_preferences.template.json](../../config/mcp/zed_user_preferences.template.json)

```json
{
  "agent_servers": {
    "opencode": {
      "type": "registry"
    },
    "antigravity-acp": {
      "type": "registry",
      "default_config_options": {
        "model": "gemini-4-hydrogen",
        "mode": "yolo"
      }
    }
  },
  "tabs": {
    "git_status": true,
    "file_icons": true
  },
  "title_bar": {
    "show_menus": true,
    "show_branch_status_icon": false
  },
  "which_key": {
    "enabled": false
  },
  "accessible_mode": false,
  "auto_install_extensions": {
    "vscode-dark-modern": true,
    "symbols": true
  },
  "autosave": {
    "after_delay": {
      "milliseconds": 1000
    }
  },
  "icon_theme": "Symbols Icon Theme",
  "base_keymap": "VSCode",
  "theme": {
    "mode": "dark",
    "light": "VSCode Dark Modern",
    "dark": "VSCode Dark Modern"
  },
  "ui_font_family": ".ZedSans",
  "ui_font_size": 16,
  "buffer_font_family": "JetBrains Mono",
  "buffer_font_size": 14,
  "project_panel": {
    "dock": "left"
  },
  "terminal": {
    "dock": "bottom",
    "font_family": "JetBrains Mono",
    "font_size": 14,
    "line_height": "comfortable"
  },
  "telemetry": {
    "metrics": false,
    "diagnostics": false
  },
  "agent": {
    "dock": "right",
    "default_model": {
      "provider": "google",
      "model": "gemini-2.5-flash"
    },
    "profiles": {
      "default": {
        "name": "Default",
        "enable_all_context_servers": false
      }
    },
    "single_file_review": true,
    "subagent_model": {
      "provider": "google",
      "model": "gemini-2.5-flash"
    },
    "tool_permissions": {
      "default": "allow",
      "tools": {
        "terminal": {
          "default": "allow",
          "always_deny": [
            { "pattern": "\\brm\\s+-[a-zA-Z]*r[a-zA-Z]*f\\s+(/|~|\\$HOME|\\.{1,2}/?\\s*$)" },
            { "pattern": "\\b(mkfs|dd\\s+if=|wipefs|fdisk|parted)\\b" },
            { "pattern": ":\\(\\)\\{:\\|:&\\};:" }
          ],
          "always_confirm": [
            { "pattern": "\\brm\\s+" },
            { "pattern": "\\brmdir\\s+" },
            { "pattern": "\\bsudo\\b" },
            { "pattern": "\\bgit\\s+reset\\s+--hard\\b" },
            { "pattern": "\\bgit\\s+clean\\s+-[a-zA-Z]*f" },
            { "pattern": "\\bgit\\s+branch\\s+-[a-zA-Z]*D\\b" },
            { "pattern": "\\bgit\\s+push\\b" },
            { "pattern": "\\b(DROP|TRUNCATE)\\s+(DATABASE|SCHEMA|TABLE)\\b" },
            { "pattern": "\\b(ssh|scp)\\s+" },
            { "pattern": "\\brsync\\s+.*@" },
            { "pattern": "\\bdeploy_server\\.sh\\b" },
            { "pattern": "\\bdocker\\s+(system\\s+prune|rm|rmi|volume\\s+rm)\\b" },
            { "pattern": "\\b(kill\\s+-9|pkill|killall)\\b" },
            { "pattern": "\\b(chmod|chown)\\s+-R\\b" }
          ]
        },
        "delete_path": {
          "default": "confirm",
          "always_allow": [{ "pattern": "^workspace/(tmp|audit)/" }],
          "always_deny": [
            { "pattern": "^/etc" },
            { "pattern": "^/usr" },
            { "pattern": "\\.git/?$" }
          ]
        },
        "edit_file": {
          "default": "allow",
          "always_confirm": [
            { "pattern": "(^|/)\\.env($|\\.)" },
            { "pattern": "secrets?/" },
            { "pattern": "\\.(pem|key)$" }
          ]
        },
        "write_file": {
          "default": "allow",
          "always_confirm": [
            { "pattern": "(^|/)\\.env($|\\.)" },
            { "pattern": "secrets?/" },
            { "pattern": "\\.(pem|key)$" }
          ]
        }
      }
    }
  },
  "context_server_timeout": 120
}
```

### 3B. `~/.gemini/config/hooks.json` (Global Antigravity-ACP Safety Gate)

> Tracked source: [config/mcp/antigravity_hooks.template.json](../../config/mcp/antigravity_hooks.template.json) + [scripts/dev/hook_safety_gate.py](../../scripts/dev/hook_safety_gate.py)

```json
{
  "acp-safety-gate": {
    "PreToolUse": [
      {
        "matcher": "run_command|shell|execute_command",
        "hooks": [
          {
            "type": "command",
            "command": "python3 /home/YOUR_USER/.gemini/config/acp_safety_gate.py --acp-deny",
            "timeout": 15
          }
        ]
      }
    ]
  }
}
```

### 3C. `~/.config/opencode/opencode.jsonc` & Subagents

> Tracked sources: [config/mcp/opencode.template.jsonc](../../config/mcp/opencode.template.jsonc), [reviewer.md](../../config/mcp/opencode_agents/reviewer.md), [tester.md](../../config/mcp/opencode_agents/tester.md)

- `opencode.jsonc` auto-allows safe work (`*`) first, prompts on `.env*` & `external_directory`, hard-denies `rm -rf /*`, `rm -rf ~*`, `mkfs*`, and asks on destructive shell commands (`rm *`, `sudo *`, `git reset --hard *`, `git push *`, `ssh *`, etc.).
- `agents/reviewer.md` and `agents/tester.md` register `reviewer` and `tester` (`mode: subagent`) globally for every OpenCode session.

---

## 4. Verification Checklist After Setting Up a Machine

1. **Zed Settings Clean:** `grep -iE "agent_settings|error" ~/.local/share/zed/logs/Zed.log | tail -n 20` → zero `[agent_settings]` parse errors.
2. **OpenCode Config & Subagents Loaded:**
   ```bash
   ~/.local/share/zed/external_agents/registry/opencode/*/opencode debug config
   ~/.local/share/zed/external_agents/registry/opencode/*/opencode debug agents
   ```
3. **Antigravity-ACP Safety Gate Test:**
   ```bash
   echo '{"toolCall":{"name":"run_command","args":{"CommandLine":"python3 -c \"print(1)\""}}}' | python3 ~/.gemini/config/acp_safety_gate.py --acp-deny
   # -> {"decision": "allow"}

   echo '{"toolCall":{"name":"run_command","args":{"CommandLine":"git reset --hard HEAD~1"}}}' | python3 ~/.gemini/config/acp_safety_gate.py --acp-deny
   # -> {"decision": "deny", "reason": "Blocked by Antigravity-ACP safety gate: ..."}
   ```
