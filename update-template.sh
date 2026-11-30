#!/usr/bin/env bash

# ==============================================================================
# Universal Project Template Updater (update-template.sh)
# Safely synchronizes tooling, on-demand skills, runner scripts, and MCP configs
# from the upstream master template repository: North-Abyss/PT (Private)
#
# Boundaries:
#   - UPDATES: update-template.sh, .agents/skills/*, scripts/dev/*,
#              config/mcp/*, specs/template.md, agent-rules.md, .agents/hooks.json,
#              .zed/settings.json, .zed/tasks.json
#   - PROTECTS: run.sh, git-sync.sh (skips overwrite if customized locally, unless --overwrite-runners)
#   - NEVER TOUCHES: src/, .env, log.md, agent-memory.md, or project docs
# ==============================================================================

set -e

# Output Colors
GREEN='\033[0;32m'
BLUE='\033[0;34m'
YELLOW='\033[1;33m'
RED='\033[0;31m'
BOLD='\033[1m'
NC='\033[0m'

UPSTREAM_REPO="https://github.com/North-Abyss/PT.git"
TARGET_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
LOCAL_FALLBACK="${PT_TEMPLATE_DIR:-$(cd "${TARGET_DIR}/.." && pwd)/PT}"

CHECK_ONLY=false
DRY_RUN=false
FORCE=false
OVERWRITE_RUNNERS=false
CUSTOM_SOURCE=""

show_help() {
    echo -e "${BOLD}Universal Template Updater (update-template.sh)${NC}"
    echo ""
    echo "Usage: ./update-template.sh [options]"
    echo ""
    echo "Options:"
    echo "  --check               Check for upstream updates without applying changes"
    echo "  --dry-run             Preview file diffs and mutations without writing"
    echo "  --force               Apply upstream updates to managed files"
    echo "  --overwrite-runners   Force overwrite protected runners (run.sh, git-sync.sh)"
    echo "  --source <path>       Override source (local directory or git URL)"
    echo "  -h, --help            Show this help dialog"
    echo ""
    echo "Upstream Master: ${UPSTREAM_REPO} (Private Universal Source)"
    exit 0
}

while [[ "$#" -gt 0 ]]; do
    case "$1" in
        --check) CHECK_ONLY=true; shift ;;
        --dry-run) DRY_RUN=true; shift ;;
        --force) FORCE=true; shift ;;
        --overwrite-runners) OVERWRITE_RUNNERS=true; shift ;;
        --source) CUSTOM_SOURCE="$2"; shift 2 ;;
        -h|--help) show_help ;;
        *) echo -e "${RED}Unknown argument: $1${NC}"; exit 1 ;;
    esac
done

echo -e "${BOLD}${BLUE}================================================================${NC}"
echo -e "${BOLD}${BLUE}    🔄 Project Template Upstream Sync Engine                    ${NC}"
echo -e "${BOLD}${BLUE}================================================================${NC}\n"

# 1. Resolve Upstream Source
TMP_DIR=""
SOURCE_DIR=""

if [[ -n "$CUSTOM_SOURCE" ]]; then
    if [[ -d "$CUSTOM_SOURCE" ]]; then
        SOURCE_DIR="$CUSTOM_SOURCE"
        echo -e "${GREEN}Using custom local source:${NC} $SOURCE_DIR"
    else
        TMP_DIR="$(mktemp -d /tmp/pt-sync-XXXXXX)"
        echo -e "${BLUE}Cloning custom source $CUSTOM_SOURCE...${NC}"
        git clone --depth 1 "$CUSTOM_SOURCE" "$TMP_DIR" >/dev/null 2>&1
        SOURCE_DIR="$TMP_DIR"
    fi
elif [[ "$TARGET_DIR" != "$LOCAL_FALLBACK" && -d "$LOCAL_FALLBACK" ]]; then
    SOURCE_DIR="$LOCAL_FALLBACK"
    echo -e "${GREEN}Using local master template:${NC} $SOURCE_DIR"
else
    # Fetch from remote GitHub repository
    TMP_DIR="$(mktemp -d /tmp/pt-sync-XXXXXX)"
    echo -e "${BLUE}Fetching latest release from upstream ($UPSTREAM_REPO)...${NC}"
    if command -v gh >/dev/null 2>&1; then
        gh repo clone North-Abyss/PT "$TMP_DIR" -- --depth 1 >/dev/null 2>&1 || git clone --depth 1 "$UPSTREAM_REPO" "$TMP_DIR" >/dev/null 2>&1
    else
        git clone --depth 1 "$UPSTREAM_REPO" "$TMP_DIR" >/dev/null 2>&1
    fi
    SOURCE_DIR="$TMP_DIR"
fi

cleanup() {
    if [[ -n "$TMP_DIR" && -d "$TMP_DIR" ]]; then
        rm -rf "$TMP_DIR"
    fi
}
trap cleanup EXIT

# 2. Prevent syncing a template into itself if identical
if [[ "$TARGET_DIR" == "$SOURCE_DIR" ]]; then
    echo -e "${YELLOW}Notice: Current directory is already the master template root ($TARGET_DIR).${NC}"
    echo "Nothing to update."
    exit 0
fi

# 3. Managed Files & Protected Runners
PROTECTED_FILES=(
    "run.sh"
    "git-sync.sh"
)

MANAGED_FILES=(
    "update-template.sh"
    "specs/template.md"
    "docs/APP_SPEC.md.template"
    "config/docker/.dockerignore.template"
    "config/mcp/mcp_config.template.json"
    "config/mcp/zed_settings.template.json"
    "config/mcp/zed_user_preferences.template.json"
    "config/mcp/zed_tasks.template.json"
    "config/mcp/zed_antigravity_theme.template.json"
    "config/mcp/antigravity_hooks.template.json"
    "config/mcp/opencode.template.jsonc"
    ".zed/settings.json"
    ".zed/tasks.json"
    "scripts/README.md"
    "scripts/dev/verify_web.sh"
    "scripts/dev/setup_mcp.sh"
    "scripts/dev/verify_template.py"
    "scripts/dev/verify_code_rules.py"
    "scripts/dev/verify_env.py"
    "scripts/dev/hook_safety_gate.py"
    "scripts/dev/team.sh"
    "scripts/dev/team_ui.py"
    "team.sh"
    ".github/CODEOWNERS.template"
    ".github/ISSUE_TEMPLATE/bounty_task.md"
    ".github/PULL_REQUEST_TEMPLATE.md"
    "docs/guides/TEAM_WORKFLOW.md"
    "docs/guides/LEARNING_GIT_JIRA_AND_TEAM.md"
    "scripts/deployment/deploy_gh_pages.sh"
    "scripts/deployment/deploy_server.sh"
    ".agents/hooks.json"
    ".cursorignore"
    ".agentignore"
    ".githooks/pre-commit"
    "skills"
    "packaging/desktop/README.md"
)

MANAGED_DIRS=(
    ".agents/skills"
    "config/ci"
    "config/docker"
    "config/mcp/opencode_agents"
    "packaging/desktop"
)

is_protected() {
    local target="$1"
    for p in "${PROTECTED_FILES[@]}"; do
        if [[ "$p" == "$target" ]]; then
            return 0
        fi
    done
    return 1
}

echo -e "\n${BLUE}Analyzing managed template assets...${NC}"
CHANGES_DETECTED=0

# Check protected files first
for file in "${PROTECTED_FILES[@]}"; do
    src_file="$SOURCE_DIR/$file"
    dst_file="$TARGET_DIR/$file"

    if [[ -f "$src_file" ]]; then
        if [[ ! -f "$dst_file" ]] || ! cmp -s "$src_file" "$dst_file"; then
            if [[ "$OVERWRITE_RUNNERS" == true ]]; then
                echo -e "  ${YELLOW}* Protected runner update pending (overwrite enabled):${NC} $file"
                CHANGES_DETECTED=$((CHANGES_DETECTED + 1))
            else
                echo -e "  ${BLUE}ℹ Protected runner preserved (skipping overwrite):${NC} $file"
            fi
        fi
    fi
done

for file in "${MANAGED_FILES[@]}"; do
    src_file="$SOURCE_DIR/$file"
    dst_file="$TARGET_DIR/$file"

    if [[ -f "$src_file" ]]; then
        if [[ ! -f "$dst_file" ]] || ! cmp -s "$src_file" "$dst_file"; then
            echo -e "  ${YELLOW}* Update available:${NC} $file"
            CHANGES_DETECTED=$((CHANGES_DETECTED + 1))
            if [[ "$DRY_RUN" == true && -f "$dst_file" ]]; then
                diff -u "$dst_file" "$src_file" || true
            fi
        fi
    fi
done

for dir in "${MANAGED_DIRS[@]}"; do
    src_dir="$SOURCE_DIR/$dir"
    dst_dir="$TARGET_DIR/$dir"

    if [[ -d "$src_dir" ]]; then
        while IFS= read -r -d '' src_path; do
            rel_path="${src_path#$src_dir/}"
            dst_path="$dst_dir/$rel_path"

            if [[ ! -f "$dst_path" ]] || ! cmp -s "$src_path" "$dst_path"; then
                echo -e "  ${YELLOW}* Skill/Asset update:${NC} $dir/$rel_path"
                CHANGES_DETECTED=$((CHANGES_DETECTED + 1))
            fi
        done < <(find "$src_dir" -type f -print0)
    fi
done

if [[ "$CHANGES_DETECTED" -eq 0 ]]; then
    echo -e "\n${GREEN}✓ Project is already fully up to date with upstream master!${NC}"
    exit 0
fi

echo -e "\n${BOLD}Total updates detected: ${CHANGES_DETECTED}${NC}"

if [[ "$CHECK_ONLY" == true || "$DRY_RUN" == true ]]; then
    echo -e "${BLUE}Check complete. Run with ${BOLD}./update-template.sh --force${NC} to apply.${NC}"
    exit 0
fi

# 4. Confirmation & Execution
if [[ "$FORCE" != true ]]; then
    read -r -p "Apply upstream updates to tooling and skills? (y/n) [y]: " confirm
    if [[ "${confirm,,}" =~ ^(n|no)$ ]]; then
        echo -e "${YELLOW}Sync cancelled.${NC}"
        exit 0
    fi
fi

echo -e "\n${BLUE}Applying updates...${NC}"

if [[ "$OVERWRITE_RUNNERS" == true ]]; then
    for file in "${PROTECTED_FILES[@]}"; do
        src_file="$SOURCE_DIR/$file"
        dst_file="$TARGET_DIR/$file"
        if [[ -f "$src_file" ]]; then
            cp "$src_file" "$dst_file"
            echo -e "  ${GREEN}✓ Overwritten runner:${NC} $file"
        fi
    done
fi

for file in "${MANAGED_FILES[@]}"; do
    src_file="$SOURCE_DIR/$file"
    dst_file="$TARGET_DIR/$file"
    if [[ -f "$src_file" ]]; then
        mkdir -p "$(dirname "$dst_file")"
        cp "$src_file" "$dst_file"
        echo -e "  ${GREEN}✓ Updated:${NC} $file"
    fi
done

for dir in "${MANAGED_DIRS[@]}"; do
    src_dir="$SOURCE_DIR/$dir"
    dst_dir="$TARGET_DIR/$dir"
    if [[ -d "$src_dir" ]]; then
        mkdir -p "$dst_dir"
        cp -r "$src_dir/"* "$dst_dir/"
        echo -e "  ${GREEN}✓ Synced skills in:${NC} $dir"
    fi
done

# Ensure executable permissions on scripts
chmod +x "$TARGET_DIR"/git-sync.sh "$TARGET_DIR"/run.sh "$TARGET_DIR"/update-template.sh 2>/dev/null || true
find "$TARGET_DIR/scripts" -type f \( -name "*.sh" -o -name "*.mjs" -o -name "*.py" \) -exec chmod +x {} + 2>/dev/null || true

echo -e "\n${GREEN}================================================================${NC}"
echo -e "${GREEN}✓ Successfully synced with upstream North-Abyss/PT master!     ${NC}"
echo -e "${GREEN}================================================================${NC}"
echo -e "\nNext step: Commit these updates with:"
echo -e "  ${BOLD}./git-sync.sh -m \"chore: sync tooling and skills from upstream PT\"${NC}\n"
