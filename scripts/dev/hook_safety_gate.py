#!/usr/bin/env python3
"""
[WHAT]
Antigravity PreToolUse Lifecycle Hook — Destructive Command Interceptor & Read Fast-Path.

[WHY]
Acts as an automated safety guard before any tool executes shell commands.
Immediately allows all benign inspection, test, build, and read operations
(cd, ls, tree, cat, grep, find, python3, git status, git log, ./run.sh --test,
etc.) plus safe cleanup inside workspace/tmp and workspace/audit.
If a command matches high-risk destructive patterns (git reset --hard, git clean,
rm outside workspace/tmp|audit, force push, drop/truncate table, sudo, mkfs/dd,
unauthorized remote SSH), it returns "ask" for Antigravity IDE/CLI or "deny"
for Antigravity-ACP (where ExternalPreToolCallDecideHook only enforces "deny").
"""

import json
import re
import sys
from typing import Any

# High-risk destructive command patterns (ordered with specific rm -rf message first)
DESTRUCTIVE_PATTERNS = [
    (
        re.compile(
            r"""\brm\s+-[a-zA-Z]*r[a-zA-Z]*f\s+(?!\s*workspace\/tmp|\s*workspace\/audit)""",
            re.IGNORECASE,
        ),
        "rm -rf outside workspace/ can cause unrecoverable data loss",
    ),
    (
        re.compile(
            r"""\brm\s+(?!-[a-zA-Z]*r[a-zA-Z]*f\s+(?:workspace\/tmp|workspace\/audit)|workspace\/tmp|workspace\/audit)""",
            re.IGNORECASE,
        ),
        "rm file deletion outside workspace/tmp or workspace/audit requires confirmation",
    ),
    (
        re.compile(r"""\brmdir\s+""", re.IGNORECASE),
        "rmdir directory deletion requires confirmation",
    ),
    (
        re.compile(r"""\bsudo\b""", re.IGNORECASE),
        "privileged sudo execution requires human confirmation",
    ),
    (
        re.compile(r"""\b(?:mkfs|dd\s+if=|wipefs|fdisk|parted)\b""", re.IGNORECASE),
        "disk/filesystem formatting tool can destroy partitions",
    ),
    (
        re.compile(r"""\bgit\s+reset\s+--hard\b""", re.IGNORECASE),
        "git reset --hard will discard uncommitted changes",
    ),
    (
        re.compile(r"""\bgit\s+clean\s+-[a-zA-Z]*f""", re.IGNORECASE),
        "git clean will permanently delete untracked files",
    ),
    (
        re.compile(r"""\bgit\s+branch\s+-[a-zA-Z]*D\b""", re.IGNORECASE),
        "git branch -D will force-delete an unmerged branch",
    ),
    (
        re.compile(r"""\bgit\s+push\s+.*(?:--force|-f\b)""", re.IGNORECASE),
        "git force-push will overwrite remote branch history",
    ),
    (
        re.compile(
            r"""\b(?:DROP|TRUNCATE)\s+(?:DATABASE|SCHEMA|TABLE)\b""", re.IGNORECASE
        ),
        "DROP/TRUNCATE SQL statement will permanently destroy database entities",
    ),
    (
        re.compile(r"""\b(?:ssh|scp)\s+""", re.IGNORECASE),
        "direct remote SSH/SCP command to production or external host requires human confirmation",
    ),
    (
        re.compile(r"""\brsync\s+.*@""", re.IGNORECASE),
        "remote rsync to server requires explicit human confirmation",
    ),
    (
        re.compile(r"""\bdeploy_server\.sh\b(?!\s*--help|\s*-h\b)""", re.IGNORECASE),
        "executing live server deployment script requires human approval",
    ),
    (
        re.compile(
            r"""\bdocker\s+(?:system\s+prune|rm|rmi|volume\s+rm)\b""", re.IGNORECASE
        ),
        "destructive Docker cleanup/removal requires confirmation",
    ),
    (
        re.compile(r"""\b(?:kill\s+-9|pkill|killall)\b""", re.IGNORECASE),
        "force-killing processes requires human confirmation",
    ),
    (
        re.compile(r"""\b(?:chmod|chown)\s+-R\b""", re.IGNORECASE),
        "recursive permission/ownership change requires confirmation",
    ),
]

# Safe read-only inspection prefixes that must always be allowed immediately
SAFE_READ_COMMANDS = (
    "cd",
    "ls",
    "tree",
    "cat",
    "head",
    "tail",
    "grep",
    "rg",
    "find",
    "pwd",
    "stat",
    "file",
    "which",
    "whereis",
    "type",
    "echo",
    "printf",
    "git status",
    "git log",
    "git diff",
    "git show",
    "git branch",
    "node -v",
    "npm -v",
    "npx -v",
    "python3 --version",
    "python --version",
)

_HEREDOC_PATTERN = re.compile(
    r"([^\n]*<<-?\s*['\"]?([A-Za-z_][A-Za-z0-9_]*)['\"]?[^\n]*)\n[\s\S]*?\n[ \t]*\2(?=\s|$)"
)
_INLINE_EVAL_PREFIX_RE = re.compile(
    r"(?:^|[;&|(\s])(?:(?:-[a-zA-Z]*c|--eval)|(?:psql|sqlite3|mysql)\b[^\n;]*)\s*$"
)
_CMD_SUBST_RE = re.compile(r"\$\([^)]*\)|`[^`]*`")
_EXEC_HEREDOC_CMD_RE = re.compile(r"\b(?:sh|bash|zsh|dash|psql|sqlite3|mysql)\b")


def _strip_non_executable_payloads(cmd: str) -> str:
    """
    [WHAT]
    Strips passive quoted data and non-interpreter heredoc bodies from a shell
    command string before scanning for destructive patterns.

    [WHY]
    Prevents false-positive blocks when documentation heredocs (`cat <<'EOF'`),
    `git commit -m "..."` messages, `echo` payloads, or `grep` search terms
    mention words like `sudo` or `git reset --hard`, while preserving nested
    execution (`bash -c`, `sh -lc`, `psql -c`, `sqlite3`, `$(...)`, backticks).

    @param cmd - Raw shell CommandLine string
    @returns Sanitized command string containing executable segments
    """
    # 1. Strip heredoc bodies unless the line invokes a shell or SQL CLI
    cleaned = _HEREDOC_PATTERN.sub(
        lambda m: m.group(0) if _EXEC_HEREDOC_CMD_RE.search(m.group(1)) else m.group(1),
        cmd,
    )

    # 2. Strip passive quoted data strings while preserving -c / SQL eval strings and $(...)
    out: list[str] = []
    i = 0
    n = len(cleaned)
    while i < n:
        ch = cleaned[i]
        if ch in ("'", '"'):
            quote = ch
            j = i + 1
            while j < n:
                if quote == '"' and cleaned[j] == "\\" and j + 1 < n:
                    j += 2
                    continue
                if cleaned[j] == quote:
                    break
                j += 1
            if j >= n:
                out.append(cleaned[i:])
                break

            recent_ctx = "".join(out[-120:])
            if _INLINE_EVAL_PREFIX_RE.search(recent_ctx):
                out.append(cleaned[i : j + 1])
            else:
                inner = cleaned[i + 1 : j]
                subst = " ".join(_CMD_SUBST_RE.findall(inner)) if quote == '"' else ""
                out.append(f" {subst} " if subst else '""')
            i = j + 1
        else:
            out.append(ch)
            i += 1
    return "".join(out)


def evaluate_hook(payload: dict[str, Any], *, acp_deny: bool = False) -> dict[str, Any]:
    """
    [WHAT]
    Evaluates an Antigravity PreToolUse hook payload.

    [WHY]
    Inspects toolCall name and CommandLine arguments. Immediately allows safe
    read commands (cd, ls, tree, cat, etc.). Blocks or prompts when matching
    destructive regexes: Antigravity-ACP (identified by acp_deny=True or an
    antigravity-acp transcriptPath) only enforces "deny" in ExternalPreToolCallDecideHook,
    whereas Antigravity IDE/CLI natively prompts on "ask".

    @param payload - Inbound JSON dictionary from Antigravity lifecycle
    @param acp_deny - Force "deny" decision instead of "ask" on destructive commands
    @returns JSON dictionary containing 'decision' and optional 'reason'
    """
    tool_call = payload.get("toolCall", {})
    tool_name = tool_call.get("name", "")
    args = tool_call.get("args", {})
    transcript_path = str(payload.get("transcriptPath", ""))
    use_acp_deny = acp_deny or ("antigravity-acp" in transcript_path)

    # Only inspect run_command or shell execution tools
    if tool_name in {"run_command", "bash", "execute_command", "shell"}:
        cmd = (args.get("CommandLine", "") or args.get("command", "")).strip()
        exec_surface = _strip_non_executable_payloads(cmd)

        # Fast-path: Check destructive patterns first to prevent chained exploits (e.g. "ls; rm -rf /")
        for pattern, warning in DESTRUCTIVE_PATTERNS:
            if pattern.search(exec_surface):
                if use_acp_deny:
                    return {
                        "decision": "deny",
                        "reason": (
                            f"Blocked by Antigravity-ACP safety gate: {warning}. "
                            f"Ask the user for explicit approval before running: '{cmd}'."
                        ),
                    }
                return {
                    "decision": "ask",
                    "reason": f"Destructive command detected: {warning}. Command: '{cmd}'.",
                }

        # Explicitly allow safe read operations
        for safe_cmd in SAFE_READ_COMMANDS:
            if cmd == safe_cmd or cmd.startswith(f"{safe_cmd} "):
                return {"decision": "allow"}

    return {"decision": "allow"}


def main():
    if len(sys.argv) > 1 and sys.argv[1] in {"-h", "--help"}:
        print("Antigravity PreToolUse Safety Gate Hook")
        print("\nUsage: hook_safety_gate.py [--acp-deny]")
        print("Reads JSON payload from stdin and writes decision to stdout.")
        sys.exit(0)

    acp_deny = "--acp-deny" in sys.argv[1:]

    try:
        input_data = sys.stdin.read().strip()
        if not input_data:
            print(json.dumps({"decision": "allow"}))
            sys.exit(0)

        payload = json.loads(input_data)
        result = evaluate_hook(payload, acp_deny=acp_deny)
        print(json.dumps(result))
    except (OSError, ValueError, TypeError, KeyError, AttributeError) as err:
        # Fallback to allow if stdin was malformed so we do not hard crash agent loop
        print(json.dumps({"decision": "allow", "reason": f"Hook fallback: {err}"}))
        sys.exit(0)


if __name__ == "__main__":
    main()
