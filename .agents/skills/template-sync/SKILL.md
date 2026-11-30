---
name: template-sync
description: Safely updates project tooling, on-demand skills, runner scripts, and MCP templates from the upstream master repository North-Abyss/PT.
---

# Upstream Template Sync Skill

Use this skill when checking for or upgrading repository tooling, skills, or runner scripts to the latest standard from `North-Abyss/PT`.

## Core Directives
1. **Never Touch Core Application Code:**
   - `./update-template.sh` strictly manages: `git-sync.sh`, `run.sh`, `update-template.sh`, `.agents/skills/*`, `scripts/dev/verify_web.sh`, `config/mcp/*`, and `specs/template.md`.
   - Never allow any script to overwrite `src/`, `.env`, `log.md`, `agent-memory.md`, or custom documentation.
2. **Always Check Before Forcing:**
   - Run preview check first:
     ```bash
     ./update-template.sh --check
     ```
3. **Execute Upgrade:**
   - To apply verified updates:
     ```bash
     ./update-template.sh --force
     ```
4. **Stage and Commit:**
   - Commit changes cleanly:
     ```bash
     ./git-sync.sh --sync -m "chore: sync tooling and skills from upstream PT"
     ```
