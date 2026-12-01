#!/usr/bin/env python3
"""
[WHAT]
Zero-dependency Python Directory Governance & Template Integrity Auditor.

[WHY]
Validates that the repository adheres to the Universal PT architecture:
checks required directory scaffolding, canonical governance files, on-demand skills
with YAML frontmatter, and prohibited anti-patterns. Provides a universal fallback
for developer environments where Node.js is not present.

[USAGE]
  python3 scripts/dev/verify_template.py [options]
  ./run.sh --audit
"""

import os
import re
import sys
from typing import Any, Callable, Dict, List

DEFAULT_ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "../.."))

GREEN = "\033[32m"
RED = "\033[31m"
YELLOW = "\033[33m"
BLUE = "\033[34m"
BOLD = "\033[1m"
RESET = "\033[0m"

REQUIRED_DIRECTORIES = [
    "src/frontend",
    "src/backend",
    "src/database",
    "src/integrations",
    "src/shared",
    "src/themes",
    "scripts/dev",
    "scripts/deployment",
    "packaging/desktop",
    "config/ci",
    "config/docker",
    ".githooks",
    "tests/unit",
    "tests/e2e",
    ".agents/skills",
    "config/mcp",
    "specs",
    "workspace/audit",
]

REQUIRED_FILES = [
    "AGENTS.md",
    "run.sh",
    "git-sync.sh",
    "update-template.sh",
    "agent-memory.md",
    "log.md",
    "agent-rules.md",
    "src/ARCHITECTURE.md",
    ".agents/hooks.json",
    ".cursorignore",
    ".agentignore",
    ".githooks/pre-commit",
    "scripts/deployment/deploy_gh_pages.sh",
    "scripts/deployment/deploy_server.sh",
    "scripts/dev/verify_env.py",
    "scripts/dev/team.sh",
    "scripts/dev/team_ui.py",
    "team.sh",
    ".github/CODEOWNERS.template",
    ".github/ISSUE_TEMPLATE/bounty_task.md",
    "packaging/desktop/README.md",
    "docs/APP_SPEC.md.template",
    "docs/guides/TEAM_WORKFLOW.md",
    "docs/guides/LEARNING_GIT_JIRA_AND_TEAM.md",
]

CANONICAL_SKILLS = [
    "spec-planner",
    "tdd-implementer",
    "circuit-breaker",
    "code-review",
    "browser-testing",
    "template-sync",
    "mcp-tooling",
    "doc-governance",
    "db-migrator",
    "security-auditor",
    "deploy-orchestrator",
    "agent-architect",
]

PROHIBITED_DIRECTORIES = ["apps", "packages", "pb_data"]


def _check_required_paths(
    root_dir: str,
    rel_paths: List[str],
    check_fn: Callable[[str], bool],
    label: str,
    errors: List[str],
) -> int:
    """Counts existing required directories or files and appends missing items to errors."""
    checked = 0
    for rel in rel_paths:
        if check_fn(os.path.join(root_dir, rel)):
            checked += 1
        else:
            errors.append(f"Missing {label}: {rel}")
    return checked


def _check_skills(root_dir: str, errors: List[str], warnings: List[str]) -> int:
    """Verifies canonical skills exist and contain valid YAML frontmatter."""
    checked = 0
    skills_base = os.path.join(root_dir, ".agents/skills")
    for skill_name in CANONICAL_SKILLS:
        skill_file = os.path.join(skills_base, skill_name, "SKILL.md")
        if not os.path.isfile(skill_file):
            errors.append(
                f"Missing canonical skill: .agents/skills/{skill_name}/SKILL.md"
            )
            continue
        try:
            with open(skill_file, "r", encoding="utf-8") as f:
                content = f.read()
            has_name = bool(re.search(r"name:\s*[a-zA-Z0-9_-]+", content))
            has_desc = bool(re.search(r"description:\s*.+", content))
            if has_name and has_desc:
                checked += 1
            else:
                warnings.append(
                    f"Skill .agents/skills/{skill_name}/SKILL.md missing valid YAML frontmatter"
                )
        except Exception as err:
            errors.append(f"Could not read skill file: {skill_name} ({err})")
    return checked


def _check_prohibited_dirs(root_dir: str, errors: List[str]) -> None:
    """Flags any prohibited legacy top-level directories if present."""
    for prohib_dir in PROHIBITED_DIRECTORIES:
        if os.path.isdir(os.path.join(root_dir, prohib_dir)):
            errors.append(
                f"Prohibited directory detected: {prohib_dir}/ (Violates single-source PT governance)"
            )


def run_audit(root_dir: str = DEFAULT_ROOT) -> Dict[str, Any]:
    """
    [WHAT]
    Executes comprehensive directory governance audit against the PT specification.

    [WHY]
    Ensures that structural drift does not accumulate silently across local dev and CI.
    """
    errors: List[str] = []
    warnings: List[str] = []
    checked_dirs = _check_required_paths(
        root_dir, REQUIRED_DIRECTORIES, os.path.isdir, "required directory", errors
    )
    checked_files = _check_required_paths(
        root_dir, REQUIRED_FILES, os.path.isfile, "canonical file", errors
    )
    checked_skills = _check_skills(root_dir, errors, warnings)
    _check_prohibited_dirs(root_dir, errors)

    return {
        "passed": len(errors) == 0,
        "errors": errors,
        "warnings": warnings,
        "stats": {
            "directories_checked": checked_dirs,
            "files_checked": checked_files,
            "skills_checked": checked_skills,
        },
    }


def _print_audit_list(title: str, items: List[str], color: str, icon: str) -> None:
    """Formats warning or error lists consistently."""
    if not items:
        return
    print(f"\n{color}{BOLD}{title} ({len(items)}):{RESET}")
    for item in items:
        print(f"  {color}{icon} {item}{RESET}")


def main() -> None:
    """CLI entrypoint for directory governance audit."""
    args = sys.argv[1:]
    if "-h" in args or "--help" in args:
        print(
            f"{BOLD}verify_template.py{RESET} - PT Directory Governance & Skill Auditor (Python)"
        )
        print("\nUsage: python3 scripts/dev/verify_template.py [options]")
        print("\nOptions:")
        print("  --root <path>   Override root directory to scan")
        print("  -h, --help      Show this help dialog\n")
        sys.exit(0)

    root_arg = DEFAULT_ROOT
    if "--root" in args:
        idx = args.index("--root")
        if idx + 1 < len(args):
            root_arg = os.path.abspath(args[idx + 1])

    print(f"{BOLD}{BLUE}=== Running PT Template Governance Audit (Python) ==={RESET}")
    print(f"Auditing target: {root_arg}\n")

    res = run_audit(root_arg)
    stats = res["stats"]
    print(
        f"{GREEN}✔ Directories verified:{RESET} {stats['directories_checked']}/{len(REQUIRED_DIRECTORIES)}"
    )
    print(
        f"{GREEN}✔ Canonical files verified:{RESET} {stats['files_checked']}/{len(REQUIRED_FILES)}"
    )
    print(
        f"{GREEN}✔ On-demand skills verified:{RESET} {stats['skills_checked']}/{len(CANONICAL_SKILLS)}"
    )

    _print_audit_list("Warnings", res["warnings"], YELLOW, "⚠️ ")
    if not res["passed"]:
        _print_audit_list("Audit Failures", res["errors"], RED, "✖")
        print(f"\n{RED}Template governance audit failed.{RESET}")
        sys.exit(1)

    print(
        f"\n{GREEN}{BOLD}✔ All directory governance & template checks passed successfully!{RESET}"
    )
    sys.exit(0)


if __name__ == "__main__":
    main()
