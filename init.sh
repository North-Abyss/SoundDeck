#!/usr/bin/env bash

# ==============================================================================
# Universal Project Template Initializer (init.sh)
# Bootstraps a new repository from this template by substituting placeholders,
# setting up Git, and initializing AI agent memory.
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
cd "$SCRIPT_DIR"

DEFAULT_NAME="$(basename "$SCRIPT_DIR")"
DEFAULT_DATE="$(date +%Y-%m-%d)"
DEFAULT_AUTHOR="North-Abyss"

PROJECT_NAME=""
PROJECT_DESC=""
TECH_STACK=""
REPO_URL=""
AUTHOR_NAME=""
TARGET_PLATFORMS=""
LICENSE_TYPE=""

# Parse optional command line flags
while [[ "$#" -gt 0 ]]; do
    case "$1" in
        -n|--name) PROJECT_NAME="$2"; shift 2 ;;
        -d|--description) PROJECT_DESC="$2"; shift 2 ;;
        -s|--stack) TECH_STACK="$2"; shift 2 ;;
        -r|--repo) REPO_URL="$2"; shift 2 ;;
        -a|--author) AUTHOR_NAME="$2"; shift 2 ;;
        -p|--platforms) TARGET_PLATFORMS="$2"; shift 2 ;;
        -l|--license) LICENSE_TYPE="$2"; shift 2 ;;
        -h|--help)
            echo -e "${BOLD}Usage:${NC} ./init.sh [options]"
            echo ""
            echo "Options:"
            echo "  -n, --name <name>          Project Name"
            echo "  -d, --description <desc>   Short description"
            echo "  -s, --stack <stack>        Primary tech stack (e.g., Flutter, React/Vite, Python)"
            echo "  -r, --repo <url>           Git remote repository URL"
            echo "  -a, --author <author>      Author / Team name"
            echo "  -p, --platforms <target>   Target platforms (e.g., Web / Mobile / Desktop)"
            echo "  -l, --license <license>    License type (MIT, GPL-3.0, Apache-2.0, Proprietary)"
            echo "  -h, --help                 Show this help screen"
            exit 0
            ;;
        *)
            echo -e "${RED}Unknown argument: $1${NC}"
            exit 1
            ;;
    esac
done

echo -e "${BOLD}${BLUE}================================================================${NC}"
echo -e "${BOLD}${BLUE}    🚀 Universal Project Template Bootstrapper                  ${NC}"
echo -e "${BOLD}${BLUE}================================================================${NC}\n"

# Interactive Prompts if not provided via flags
if [[ -z "$PROJECT_NAME" ]]; then
    read -p "Project Name [$DEFAULT_NAME]: " input_name
    PROJECT_NAME="${input_name:-$DEFAULT_NAME}"
fi

if [[ -z "$PROJECT_DESC" ]]; then
    read -p "Project Description [A modern application]: " input_desc
    PROJECT_DESC="${input_desc:-A modern software application}"
fi

if [[ -z "$TECH_STACK" ]]; then
    read -p "Primary Tech Stack [e.g. Flutter / Node.js / React+Vite]: " input_stack
    TECH_STACK="${input_stack:-Multi-Stack}"
fi

if [[ -z "$AUTHOR_NAME" ]]; then
    read -p "Author / Team Name [$DEFAULT_AUTHOR]: " input_author
    AUTHOR_NAME="${input_author:-$DEFAULT_AUTHOR}"
fi

if [[ -z "$TARGET_PLATFORMS" ]]; then
    read -p "Target Platforms [Cross-Platform / Web / Mobile / Desktop]: " input_plat
    TARGET_PLATFORMS="${input_plat:-Cross-Platform}"
fi

if [[ -z "$REPO_URL" ]]; then
    read -p "Git Remote Repository URL (leave blank if none): " input_repo
    REPO_URL="${input_repo:-https://github.com/username/$PROJECT_NAME}"
fi

if [[ -z "$LICENSE_TYPE" ]]; then
    echo -e "\nChoose License:"
    echo "  1) MIT License"
    echo "  2) GNU General Public License v3.0 (GPL-3.0)"
    echo "  3) Apache License 2.0"
    echo "  4) Proprietary / Closed Source"
    read -p "Select license [1-4, default 1]: " lic_choice
    case "$lic_choice" in
        2) LICENSE_TYPE="GPL-3.0" ;;
        3) LICENSE_TYPE="Apache-2.0" ;;
        4) LICENSE_TYPE="Proprietary" ;;
        *) LICENSE_TYPE="MIT" ;;
    esac
fi

echo -e "\n${BLUE}Configuring project with:${NC}"
echo -e "  - Name:        ${BOLD}$PROJECT_NAME${NC}"
echo -e "  - Description: ${BOLD}$PROJECT_DESC${NC}"
echo -e "  - Stack:       ${BOLD}$TECH_STACK${NC}"
echo -e "  - Author:      ${BOLD}$AUTHOR_NAME${NC}"
echo -e "  - Platforms:   ${BOLD}$TARGET_PLATFORMS${NC}"
echo -e "  - Remote:      ${BOLD}$REPO_URL${NC}"
echo -e "  - License:     ${BOLD}$LICENSE_TYPE${NC}"
echo ""

read -p "Proceed with initialization? (y/n) [y]: " confirm
if [[ "${confirm,,}" =~ ^(n|no)$ ]]; then
    echo -e "${YELLOW}Initialization cancelled.${NC}"
    exit 0
fi

# Function to replace template placeholders
replace_placeholder() {
    local file="$1"
    if [[ -f "$file" ]]; then
        # Use python for safe, delimiter-independent replacement
        python3 - <<EOF
import sys

replacements = {
    "{{PROJECT_NAME}}": """$PROJECT_NAME""",
    "{{PROJECT_DESCRIPTION}}": """$PROJECT_DESC""",
    "{{TECH_STACK}}": """$TECH_STACK""",
    "{{REPO_URL}}": """$REPO_URL""",
    "{{AUTHOR_NAME}}": """$AUTHOR_NAME""",
    "{{TARGET_PLATFORMS}}": """$TARGET_PLATFORMS""",
    "{{INITIAL_DATE}}": """$DEFAULT_DATE""",
    "{{LICENSE_TYPE}}": """$LICENSE_TYPE""",
}

with open("$file", "r", encoding="utf-8") as f:
    content = f.read()

for key, val in replacements.items():
    content = content.replace(key, val)

with open("$file", "w", encoding="utf-8") as f:
    f.write(content)
EOF
    fi
}

echo -e "${BLUE}Updating template placeholders...${NC}"
export -f replace_placeholder

# Find all markdown, txt, json, yml, and yaml files and substitute
find . -type f \( -name "*.md" -o -name "*.txt" -o -name "*.json" -o -name "*.yml" -o -name "*.yaml" \) \
    ! -path "./.git/*" \
    ! -path "./workspace/*" \
    -exec bash -c 'replace_placeholder "$0"' {} \;

# Update LICENSE header
if [[ "$LICENSE_TYPE" == "Proprietary" ]]; then
    cat <<EOF > LICENSE
Copyright (c) $(date +%Y) $AUTHOR_NAME. All rights reserved.

PROPRIETARY AND CONFIDENTIAL
Unauthorized copying of this software or its source files, via any medium,
is strictly prohibited without the express written permission of $AUTHOR_NAME.
EOF
elif [[ "$LICENSE_TYPE" == "MIT" ]]; then
    cat <<EOF > LICENSE
MIT License

Copyright (c) $(date +%Y) $AUTHOR_NAME

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
EOF
fi

# Ensure workspace and scaffolding directories exist
mkdir -p workspace/archive workspace/docs workspace/repos workspace/tmp workspace/audit

# Configure zero-dependency native git quality hooks
if [[ -d ".githooks" ]]; then
    chmod +x .githooks/* 2>/dev/null || true
    git config core.hooksPath .githooks 2>/dev/null || true
fi

# Ensure scripts are executable
echo -e "${BLUE}Granting execution permissions to scripts...${NC}"
chmod +x git-sync.sh init.sh run.sh update-template.sh
find scripts -type f -name "*.sh" -exec chmod +x {} + 2>/dev/null || true

# Initialize Git if not already initialized
if ! git rev-parse --is-inside-work-tree >/dev/null 2>&1; then
    echo -e "${BLUE}Initializing Git repository...${NC}"
    git init -b main
fi

# Configure remote origin if provided and not set
if [[ -n "$REPO_URL" && "$REPO_URL" != "https://github.com/username/$PROJECT_NAME" ]]; then
    if ! git remote get-url origin >/dev/null 2>&1; then
        echo -e "${BLUE}Setting remote origin to $REPO_URL...${NC}"
        git remote add origin "$REPO_URL" || true
    fi
fi

# Append initial entry to log.md
cat <<EOF >> log.md

## [$DEFAULT_DATE $(date +%H:%M)] Project Initialized from Universal Template
- **Goal:** Initialize project workspace and establish architecture governance.
- **Changes:** Configured template metadata for $PROJECT_NAME ($TECH_STACK).
- **Why:** Establish consistent AI agent operating boundaries, memory, and sync tooling.
- **Scripts added/used:** ./init.sh, ./git-sync.sh
- **Follow-ups / open questions:** Scaffold core dependencies inside src/ and begin MVP development.
EOF

echo -e "\n${GREEN}================================================================${NC}"
echo -e "${GREEN}✓ Project '$PROJECT_NAME' successfully initialized!${NC}"
echo -e "${GREEN}================================================================${NC}"
echo -e "\nNext steps:"
echo -e "  1. Open the project in your editor / AI agent (Antigravity, Cursor, etc.)."
echo -e "  2. The agent will read ${BOLD}AGENTS.md${NC} and ${BOLD}agent-memory.md${NC} automatically."
echo -e "  3. Commit initial state using: ${BOLD}./git-sync.sh -m \"chore: initialize $PROJECT_NAME from template\"${NC}"
echo ""
