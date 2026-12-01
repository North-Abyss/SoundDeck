#!/usr/bin/env bash

# ==============================================================================
# Universal MCP & Agent Preferences Configurator (scripts/dev/setup_mcp.sh)
# Detects local Node/npx paths and configures MCP servers & agent safety rules for:
# - Antigravity AI IDE & Antigravity-ACP (~/.gemini/config/mcp_config.json, hooks.json)
# - Zed IDE Workspace (.zed/settings.json, .zed/tasks.json)
# - Zed IDE Global User Settings (~/.config/zed/settings.json)
# - OpenCode Global Config & Subagents (~/.config/opencode/opencode.jsonc, agents/*.md)
# ==============================================================================

set -e

# Output Colors
GREEN='\033[0;32m'
BLUE='\033[0;34m'
YELLOW='\033[1;33m'
RED='\033[0;31m'
BOLD='\033[1m'
NC='\033[0m'

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"
CONFIG_DIR="$PROJECT_ROOT/config/mcp"
MCP_TEMPLATE="$CONFIG_DIR/mcp_config.template.json"
ZED_SETTINGS_TEMPLATE="$CONFIG_DIR/zed_settings.template.json"
ZED_USER_PREFS_TEMPLATE="$CONFIG_DIR/zed_user_preferences.template.json"
ZED_TASKS_TEMPLATE="$CONFIG_DIR/zed_tasks.template.json"
ZED_THEME_TEMPLATE="$CONFIG_DIR/zed_antigravity_theme.template.json"
AGY_HOOKS_TEMPLATE="$CONFIG_DIR/antigravity_hooks.template.json"
AGY_SAFETY_GATE_SRC="$PROJECT_ROOT/scripts/dev/hook_safety_gate.py"
OPENCODE_TEMPLATE="$CONFIG_DIR/opencode.template.jsonc"
OPENCODE_AGENTS_DIR="$CONFIG_DIR/opencode_agents"

DRY_RUN=false
TARGET_ENV="all"

for arg in "$@"; do
    case "$arg" in
        --dry-run) DRY_RUN=true ;;
        --zed-only) TARGET_ENV="zed" ;;
        --antigravity-only) TARGET_ENV="antigravity" ;;
        --opencode-only) TARGET_ENV="opencode" ;;
        -h|--help)
            echo "Usage: ./scripts/dev/setup_mcp.sh [options]"
            echo ""
            echo "Options:"
            echo "  --dry-run           Preview generated configuration without writing files"
            echo "  --zed-only          Configure Zed IDE (.zed, ~/.config/zed, and Antigravity-ACP/OpenCode) only"
            echo "  --antigravity-only  Configure Antigravity global MCP & ACP safety gate configs only"
            echo "  --opencode-only     Configure OpenCode global permissions & subagents only"
            echo "  -h, --help          Show this help message"
            exit 0
            ;;
    esac
done

echo -e "${BOLD}${BLUE}=== Universal MCP & Agent Configurator (Antigravity, Zed IDE & OpenCode) ===${NC}"

# 1. Locate Node and NPX binary (optional when --opencode-only)
NPX_BIN="$(which npx 2>/dev/null || true)"
if [[ -z "$NPX_BIN" || ! -x "$NPX_BIN" ]]; then
    if [[ -x "$HOME/.local/bin/npx" ]]; then
        NPX_BIN="$HOME/.local/bin/npx"
    elif [[ -x "$HOME/.nvm/versions/node/v22.18.0/bin/npx" ]]; then
        NPX_BIN="$HOME/.nvm/versions/node/v22.18.0/bin/npx"
    elif [[ -x "$HOME/.gemini/antigravity-ide/bin/npx" ]]; then
        NPX_BIN="$HOME/.gemini/antigravity-ide/bin/npx"
    fi
fi

if [[ -z "$NPX_BIN" && "$TARGET_ENV" != "opencode" ]]; then
    echo -e "${RED}Error: Could not locate 'npx' executable.${NC}"
    echo "Please install Node.js / npm on your system."
    exit 1
fi

NODE_DIR=""
if [[ -n "$NPX_BIN" ]]; then
    NODE_DIR="$(dirname "$NPX_BIN")"
    echo -e "${GREEN}✓ Located NPX:${NC}  $NPX_BIN"
    echo -e "${GREEN}✓ Node Directory:${NC} $NODE_DIR"
fi

GH_TOKEN="${GITHUB_TOKEN:-${GH_TOKEN:-}}"

# 2. Render Template Function
render_template() {
    local template_path="$1"
    python3 - "$template_path" "$NPX_BIN" "$NODE_DIR" "$GH_TOKEN" "$HOME" <<'EOF'
import sys

template_path, npx_bin, node_dir, gh_token, home_dir = sys.argv[1:6]
with open(template_path, "r", encoding="utf-8") as f:
    content = f.read()

content = content.replace("{{NPX_PATH}}", npx_bin)
content = content.replace("{{NODE_DIR}}", node_dir)
content = content.replace("{{GITHUB_TOKEN}}", gh_token)
content = content.replace("{{HOME}}", home_dir)
print(content, end="")
EOF
}

# 3. Configure Antigravity Targets (MCP + Global ACP Safety Gate)
if [[ "$TARGET_ENV" == "all" || "$TARGET_ENV" == "antigravity" || "$TARGET_ENV" == "zed" ]]; then
    if [[ "$TARGET_ENV" != "zed" && -f "$MCP_TEMPLATE" ]]; then
        ANTIGRAVITY_JSON="$(render_template "$MCP_TEMPLATE")"
        if [[ "$DRY_RUN" == true ]]; then
            echo -e "\n${YELLOW}--- Antigravity MCP Dry Run ---${NC}"
            echo "$ANTIGRAVITY_JSON"
        else
            TARGET_1="$HOME/.gemini/config/mcp_config.json"
            TARGET_2="$HOME/.gemini/antigravity-ide/mcp_config.json"
            mkdir -p "$(dirname "$TARGET_1")" "$(dirname "$TARGET_2")"
            echo "$ANTIGRAVITY_JSON" > "$TARGET_1"
            echo "$ANTIGRAVITY_JSON" > "$TARGET_2"
            echo -e "\n${GREEN}✓ Updated Antigravity MCP configs:${NC}"
            echo -e "  - $TARGET_1"
            echo -e "  - $TARGET_2"
        fi
    fi

    # Install Global Antigravity-ACP Safety Gate (~/.gemini/config/hooks.json + acp_safety_gate.py)
    if [[ -f "$AGY_HOOKS_TEMPLATE" && -f "$AGY_SAFETY_GATE_SRC" ]]; then
        AGY_HOOKS_JSON="$(render_template "$AGY_HOOKS_TEMPLATE")"
        if [[ "$DRY_RUN" == true ]]; then
            echo -e "\n${YELLOW}--- Antigravity Global Safety Gate Dry Run ---${NC}"
            echo "$AGY_HOOKS_JSON"
        else
            AGY_HOOKS_TARGET="$HOME/.gemini/config/hooks.json"
            AGY_GATE_TARGET="$HOME/.gemini/config/acp_safety_gate.py"
            mkdir -p "$(dirname "$AGY_HOOKS_TARGET")"
            cp "$AGY_SAFETY_GATE_SRC" "$AGY_GATE_TARGET"
            chmod +x "$AGY_GATE_TARGET"
            echo "$AGY_HOOKS_JSON" > "$AGY_HOOKS_TARGET"
            echo -e "\n${GREEN}✓ Installed Global Antigravity-ACP Safety Gate:${NC}"
            echo -e "  - $AGY_GATE_TARGET"
            echo -e "  - $AGY_HOOKS_TARGET"
        fi
    fi
fi

# 4. Configure Zed IDE Workspace & User Settings
if [[ "$TARGET_ENV" == "all" || "$TARGET_ENV" == "zed" ]]; then
    if [[ -f "$ZED_SETTINGS_TEMPLATE" ]]; then
        ZED_SETTINGS_JSON="$(render_template "$ZED_SETTINGS_TEMPLATE")"
        ZED_WORKSPACE_DIR="$PROJECT_ROOT/.zed"
        ZED_WORKSPACE_SETTINGS="$ZED_WORKSPACE_DIR/settings.json"
        ZED_WORKSPACE_TASKS="$ZED_WORKSPACE_DIR/tasks.json"

        if [[ "$DRY_RUN" == true ]]; then
            echo -e "\n${YELLOW}--- Zed Settings Dry Run ---${NC}"
            echo "$ZED_SETTINGS_JSON"
            if [[ -f "$ZED_USER_PREFS_TEMPLATE" ]]; then
                echo -e "\n${YELLOW}--- Zed User Preferences Dry Run ---${NC}"
                cat "$ZED_USER_PREFS_TEMPLATE"
            fi
        else
            mkdir -p "$ZED_WORKSPACE_DIR"
            echo "$ZED_SETTINGS_JSON" > "$ZED_WORKSPACE_SETTINGS"
            echo -e "\n${GREEN}✓ Updated Zed workspace settings:${NC}"
            echo -e "  - $ZED_WORKSPACE_SETTINGS"

            if [[ -f "$ZED_TASKS_TEMPLATE" ]]; then
                cp "$ZED_TASKS_TEMPLATE" "$ZED_WORKSPACE_TASKS"
                echo -e "  - $ZED_WORKSPACE_TASKS"
            fi

            # Install Google Antigravity Dark theme to Zed global themes directory
            ZED_THEMES_DIR="$HOME/.config/zed/themes"
            if [[ -f "$ZED_THEME_TEMPLATE" ]]; then
                mkdir -p "$ZED_THEMES_DIR"
                cp "$ZED_THEME_TEMPLATE" "$ZED_THEMES_DIR/antigravity.json"
                echo -e "  - $ZED_THEMES_DIR/antigravity.json (Google Antigravity Dark theme)"
            fi

            # Merge MCP servers, Antigravity theme, ACP defaults, and tool_permissions into global Zed settings
            ZED_GLOBAL_SETTINGS="$HOME/.config/zed/settings.json"
            mkdir -p "$(dirname "$ZED_GLOBAL_SETTINGS")"
            if [[ ! -f "$ZED_GLOBAL_SETTINGS" ]]; then
                echo "{}" > "$ZED_GLOBAL_SETTINGS"
            fi
            python3 - "$ZED_GLOBAL_SETTINGS" "$ZED_WORKSPACE_SETTINGS" "$ZED_USER_PREFS_TEMPLATE" <<'EOF'
import json
import os
import sys

global_path, workspace_path, prefs_path = sys.argv[1:4]

def deep_merge(dst, src):
    for k, v in src.items():
        if isinstance(v, dict) and isinstance(dst.get(k), dict):
            deep_merge(dst[k], v)
        else:
            dst[k] = v
    return dst

try:
    with open(global_path, "r", encoding="utf-8") as f:
        global_cfg = json.load(f)

    with open(workspace_path, "r", encoding="utf-8") as f:
        workspace_cfg = json.load(f)

    if os.path.isfile(prefs_path):
        with open(prefs_path, "r", encoding="utf-8") as f:
            prefs_cfg = json.load(f)
        deep_merge(global_cfg, prefs_cfg)

    if "context_servers" not in global_cfg:
        global_cfg["context_servers"] = {}

    for srv_name, srv_def in workspace_cfg.get("context_servers", {}).items():
        global_cfg["context_servers"][srv_name] = srv_def

    # Enforce mandatory 'name' field and on-demand context server loading
    global_cfg.setdefault("agent", {}).setdefault("profiles", {}).setdefault("default", {})
    global_cfg["agent"]["profiles"]["default"]["name"] = "Default"
    global_cfg["agent"]["profiles"]["default"]["enable_all_context_servers"] = False

    with open(global_path, "w", encoding="utf-8") as f:
        json.dump(global_cfg, f, indent=2)
        f.write("\n")
    print(f"  - {global_path} (merged context_servers, theme, ACP modes & tool_permissions)")
except Exception as e:
    print(f"  ! Warning: could not merge into global Zed settings: {e}")
EOF
        fi
    fi
fi

# 5. Configure OpenCode Global Permissions & Starter Subagents
if [[ "$TARGET_ENV" == "all" || "$TARGET_ENV" == "opencode" || "$TARGET_ENV" == "zed" ]]; then
    if [[ -f "$OPENCODE_TEMPLATE" ]]; then
        OPENCODE_DIR="$HOME/.config/opencode"
        OPENCODE_TARGET="$OPENCODE_DIR/opencode.jsonc"
        OPENCODE_AGENTS_TARGET="$OPENCODE_DIR/agents"
        if [[ "$DRY_RUN" == true ]]; then
            echo -e "\n${YELLOW}--- OpenCode Config Dry Run ---${NC}"
            cat "$OPENCODE_TEMPLATE"
        else
            mkdir -p "$OPENCODE_AGENTS_TARGET"
            cp "$OPENCODE_TEMPLATE" "$OPENCODE_TARGET"
            if [[ -d "$OPENCODE_AGENTS_DIR" ]]; then
                cp "$OPENCODE_AGENTS_DIR"/*.md "$OPENCODE_AGENTS_TARGET"/ 2>/dev/null || true
            fi
            echo -e "\n${GREEN}✓ Updated OpenCode permissions & subagents:${NC}"
            echo -e "  - $OPENCODE_TARGET"
            echo -e "  - $OPENCODE_AGENTS_TARGET/ (reviewer.md, tester.md, explorer.md)"
        fi
    fi
fi

echo -e "\n${GREEN}================================================================${NC}"
echo -e "${GREEN}✓ Universal MCP & Agent Configuration complete!                ${NC}"
echo -e "${GREEN}================================================================${NC}"
echo -e "• Antigravity: Click ${BOLD}Refresh 🔄${NC} in Settings > Customizations"
echo -e "• Zed IDE: Reload window or open a new Agent thread to apply ACP mode & tool rules."
