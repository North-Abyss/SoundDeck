#!/usr/bin/env python3
"""
[WHAT]
Zero-dependency environment variable parity auditor (verify_env.py).

[WHY]
In multi-developer and AI-agent workflows, adding keys to .env without updating
.env.example leads to silent runtime crashes, broken cloud builds, and failed
Docker container boots. Verifies key parity between local environment configurations
and canonical template definitions.

[USAGE]
  python3 scripts/dev/verify_env.py [options]
  ./run.sh --audit
"""

import os
import re
import sys

DEFAULT_ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "../.."))

GREEN = "\033[32m"
RED = "\033[31m"
YELLOW = "\033[33m"
BLUE = "\033[34m"
BOLD = "\033[1m"
RESET = "\033[0m"


def parse_env_keys(filepath: str) -> set[str]:
    """
    [WHAT]
    Extracts all variable key names from an environment file.

    [WHY]
    Ignores comments (#) and blank lines cleanly.
    """
    keys: set[str] = set()
    if not os.path.isfile(filepath):
        return keys

    with open(filepath, encoding="utf-8") as f:
        for raw_line in f:
            line = raw_line.strip()
            if not line or line.startswith("#"):
                continue
            match = re.match(r"^(?:export\s+)?([A-Za-z_][A-Za-z0-9_]*)\s*=", line)
            if match:
                keys.add(match.group(1))
    return keys


def _resolve_example_file(root_dir: str, example_file: str | None) -> str:
    """Resolves the canonical .env.example template file path."""
    if example_file is not None:
        return example_file
    primary = os.path.join(root_dir, "config/environments/.env.example")
    fallback = os.path.join(root_dir, ".env.example")
    return fallback if not os.path.isfile(primary) and os.path.isfile(fallback) else primary


def run_env_audit(
    root_dir: str = DEFAULT_ROOT,
    env_file: str | None = None,
    example_file: str | None = None,
    strict: bool = False,
) -> tuple[bool, list[str], list[str]]:
    """
    [WHAT]
    Compares keys defined in the active .env against the template .env.example.

    [WHY]
    Ensures undocumented keys do not leak into dev without a template counterpart.
    """
    resolved_env = env_file or os.path.join(root_dir, ".env")
    resolved_example = _resolve_example_file(root_dir, example_file)
    errors: list[str] = []
    warnings: list[str] = []

    if not os.path.isfile(resolved_example):
        return False, [f"Example environment template missing: {resolved_example}"], warnings
    if not os.path.isfile(resolved_env):
        return (
            True,
            errors,
            [
                f"No active environment file found at {resolved_env} (Run ./run.sh to initialize from template)"
            ],
        )

    example_keys = parse_env_keys(resolved_example)
    actual_keys = parse_env_keys(resolved_env)
    missing_keys = example_keys - actual_keys
    undeclared_keys = actual_keys - example_keys

    if missing_keys:
        msg = f"Missing required environment key(s) in {os.path.basename(resolved_env)}: {', '.join(sorted(missing_keys))}"
        (errors if strict else warnings).append(msg)
    if undeclared_keys:
        warnings.append(
            f"Undeclared key(s) in {os.path.basename(resolved_env)} not documented in template: {', '.join(sorted(undeclared_keys))}"
        )

    return len(errors) == 0, errors, warnings


def _extract_flag_value(args: list[str], flag: str) -> str | None:
    """Reads an optional --flag <path> argument from CLI argv."""
    if flag in args:
        idx = args.index(flag)
        if idx + 1 < len(args):
            return os.path.abspath(args[idx + 1])
    return None


def main() -> None:
    """CLI entrypoint for environment variable parity auditor."""
    args = sys.argv[1:]
    if "-h" in args or "--help" in args:
        print(f"{BOLD}verify_env.py{RESET} - Environment Variable Parity Auditor")
        print("\nUsage: python3 scripts/dev/verify_env.py [options]")
        print(
            "\nOptions:\n  --env <file>       Override active .env file path\n  --example <file>   Override .env.example file path\n  --strict           Treat missing keys as fatal errors (exit code 1)\n  -h, --help         Show this help dialog\n"
        )
        sys.exit(0)

    env_path = _extract_flag_value(args, "--env")
    example_path = _extract_flag_value(args, "--example")
    strict = "--strict" in args

    print(f"{BOLD}{BLUE}=== Running Environment Variable Parity Audit ==={RESET}\n")
    passed, errors, warnings = run_env_audit(env_file=env_path, example_file=example_path, strict=strict)

    for w in warnings:
        print(f"  {YELLOW}⚠️  {w}{RESET}")
    for e in errors:
        print(f"  {RED}✖ {e}{RESET}")

    if not passed:
        print(f"\n{RED}Environment variable parity audit failed.{RESET}")
        sys.exit(1)
    if not warnings:
        print(f"{GREEN}✔ Environment keys in .env match template definition perfectly.{RESET}")


if __name__ == "__main__":
    main()
