#!/usr/bin/env python3
"""
==============================================================================
verify_code_rules.py
Zero-dependency Python 3.8+ Code Rules, Docblock & Theme Token Auditor

[PURPOSE]
Audits source files for compliance with the "What & Why" documentation standard,
module provider headers, and design token anti-corruption rules (zero magic hex).

[USAGE]
  python3 scripts/dev/verify_code_rules.py [options]
  ./run.sh --audit

[OPTIONS]
  --src <path>     Directory to scan (default: src/)
  --strict         Exit with code 1 on any violation (default: soft warnings, exit 0)
  -h, --help       Show this help dialog
==============================================================================
"""

import argparse
import os
import re
import sys
from pathlib import Path
from typing import NamedTuple

# ANSI Output Colors
GREEN = "\033[0;32m"
BLUE = "\033[0;34m"
YELLOW = "\033[1;33m"
RED = "\033[0;31m"
BOLD = "\033[1m"
NC = "\033[0m"


class Violation(NamedTuple):
    rule_id: str
    file_path: str
    line_number: int
    message: str
    severity: str = "WARNING"


# Module-level compiled regex patterns
HEX_COLOR_PATTERN = re.compile(r"""(?:["']|\s|:)(#[0-9a-fA-F]{3,8})(?:["';,\s]|$)""")
EXPORT_JS_PATTERN = re.compile(
    r"""^\s*export\s+(?:async\s+)?(?:function\*?|class|const\s+([a-zA-Z0-9_]+)\s*=\s*(?:async\s*)?\([^)]*\)\s*=>)"""
)
PY_FUNC_PATTERN = re.compile(r"""^def\s+([a-zA-Z0-9_]+)\s*\([^)]*\)\s*(?:->\s*[^:]+)?\s*:""")
PY_CLASS_PATTERN = re.compile(r"""^class\s+([a-zA-Z0-9_]+)(?:\([^)]*\))?\s*:""")
DART_DECL_PATTERN = re.compile(r"""^\s*(?:void|[A-Z][a-zA-Z0-9<>_]*)\s+([a-zA-Z0-9_]+)\s*\([^)]*\)\s*\{""")

AUDIT_EXTENSIONS = {".ts", ".tsx", ".js", ".jsx", ".py", ".dart"}
THEME_EXEMPT_PATHS = {
    "themes",
    "theme",
    "presets",
    "tokens",
    "showcase.html",
    "styles",
    "pb_hooks",
    "SuperAdmin",
    "superadmin",
}
EXCLUDED_DIRECTORIES = {
    "node_modules",
    "dist",
    "dist-playbox",
    "pb_public",
    ".vite",
    "build",
    ".git",
    "__pycache__",
}


def is_exempt_from_hex_check(file_path: str) -> bool:
    """Checks whether a given file path is permitted to contain raw hex colors."""
    p = Path(file_path)
    parts = set(p.parts)
    if parts.intersection(THEME_EXEMPT_PATHS):
        return True
    return "constants" in parts or "tests" in parts or "spec" in p.name.lower() or "config" in p.name.lower()


def _audit_hex_colors(file_path: str, lines: list[str]) -> list[Violation]:
    """Detects raw hex color literals outside exempt theme directories."""
    if is_exempt_from_hex_check(file_path):
        return []
    violations: list[Violation] = []
    for idx, line in enumerate(lines, 1):
        if line.strip().startswith(("//", "/*", "*", "#")):
            continue
        for hex_code in HEX_COLOR_PATTERN.findall(line):
            violations.append(
                Violation(
                    rule_id="RULE-HEX_COLOR",
                    file_path=file_path,
                    line_number=idx,
                    message=f"Hardcoded hex color '{hex_code}' found. Use global theme tokens from src/themes/.",
                    severity="WARNING",
                )
            )
    return violations


def audit_file_content(file_path: str, content: str) -> list[Violation]:
    """
    Audits the text content of a single source file.

    @remarks
    Analyzes docblock presence, @remarks / [WHY] sections, and hardcoded
    hex values. Pure and stateless to allow rapid in-memory unit testing.

    @param file_path - Relative or absolute path of the file
    @param content - Full string contents of the file
    @returns List of Violation objects detected in the file
    """
    lines = content.splitlines()
    ext = Path(file_path).suffix.lower()
    violations = _audit_hex_colors(file_path, lines)

    if ext in {".ts", ".tsx", ".js", ".jsx"}:
        violations.extend(_audit_js_ts_docblocks(file_path, lines))
    elif ext == ".py":
        violations.extend(_audit_python_docstrings(file_path, lines))
    elif ext == ".dart":
        violations.extend(_audit_dart_docblocks(file_path, lines))
    return violations


def _validate_doc_text(
    file_path: str,
    line_num: int,
    doc: str | None,
    missing_msg: str,
    why_msg: str,
    markers: tuple[str, ...],
) -> Violation | None:
    """Evaluates extracted docblock text for presence and rationale marker."""
    if not doc:
        return Violation("RULE-MISSING_DOCBLOCK", file_path, line_num, missing_msg, "WARNING")
    lower = doc.lower()
    if not any(m in lower for m in markers):
        return Violation("RULE-MISSING_WHY", file_path, line_num, why_msg, "WARNING")
    return None


def _audit_js_ts_docblocks(file_path: str, lines: list[str]) -> list[Violation]:
    """Audits JS/TS exported functions and classes for JSDoc + @remarks."""
    violations: list[Violation] = []
    for idx, line in enumerate(lines):
        if EXPORT_JS_PATTERN.search(line):
            doc = _extract_preceding_jsdoc(lines, idx - 1)
            v = _validate_doc_text(
                file_path,
                idx + 1,
                doc,
                "Exported function/class lacks a What & Why docblock (JSDoc).",
                "Docblock lacks an '@remarks' (or [WHY]) section explaining architectural rationale.",
                ("@remarks", "[why]"),
            )
            if v:
                violations.append(v)
    return violations


def _extract_preceding_jsdoc(lines: list[str], end_idx: int) -> str | None:
    """Finds immediately preceding /** ... */ block above a statement."""
    curr = end_idx
    while curr >= 0 and (lines[curr].strip() == "" or lines[curr].strip().startswith("@")):
        curr -= 1
    if curr < 0 or not lines[curr].strip().endswith("*/"):
        return None
    block: list[str] = []
    while curr >= 0:
        block.insert(0, lines[curr])
        if "/**" in lines[curr]:
            return "\n".join(block)
        curr -= 1
    return None


def _match_public_py_symbol(line: str) -> str | None:
    """Returns public Python function or class name on line, or None."""
    match = PY_FUNC_PATTERN.match(line) or PY_CLASS_PATTERN.match(line)
    if match and not match.group(1).startswith("_"):
        return match.group(1)
    return None


def _audit_python_docstrings(file_path: str, lines: list[str]) -> list[Violation]:
    """Audits top-level public Python functions and classes for [WHY] docstrings."""
    violations: list[Violation] = []
    for idx, line in enumerate(lines):
        target_name = _match_public_py_symbol(line)
        if not target_name:
            continue
        doc = _extract_following_py_docstring(lines, idx + 1)
        v = _validate_doc_text(
            file_path,
            idx + 1,
            doc,
            f"Public function/class '{target_name}' lacks a What & Why docstring.",
            f"Docstring for '{target_name}' lacks a '[WHY]' section explaining rationale.",
            ("[why]", "why:"),
        )
        if v:
            violations.append(v)
    return violations


def _extract_following_py_docstring(lines: list[str], start_idx: int) -> str | None:
    """Finds the docstring immediately following a python def/class."""
    curr = start_idx
    while curr < len(lines) and lines[curr].strip() == "":
        curr += 1
    if curr >= len(lines):
        return None
    first = lines[curr].strip()
    quotes = '"""' if first.startswith('"""') else ("'''" if first.startswith("'''") else None)
    if not quotes:
        return None
    if first.count(quotes) >= 2 and len(first) > len(quotes) * 2:
        return first
    block = [first]
    for line in lines[curr + 1 :]:
        block.append(line)
        if quotes in line:
            break
    return "\n".join(block)


def _extract_preceding_dart_comments(lines: list[str], end_idx: int) -> str | None:
    """Collects contiguous /// Dart doc lines immediately above a declaration."""
    curr = end_idx
    comments: list[str] = []
    while curr >= 0 and lines[curr].strip().startswith("///"):
        comments.insert(0, lines[curr])
        curr -= 1
    return "\n".join(comments) if comments else None


def _audit_dart_docblocks(file_path: str, lines: list[str]) -> list[Violation]:
    """Audits public Dart functions for /// doc comments containing [WHY]."""
    violations: list[Violation] = []
    for idx, line in enumerate(lines):
        match = DART_DECL_PATTERN.match(line)
        if not match or match.group(1).startswith("_"):
            continue
        doc = _extract_preceding_dart_comments(lines, idx - 1)
        v = _validate_doc_text(
            file_path,
            idx + 1,
            doc,
            "Public Dart function lacks '///' documentation comments.",
            "Dart doc comments lack a '[WHY]' rationale section.",
            ("[why]", "why:"),
        )
        if v:
            violations.append(v)
    return violations


def audit_directory(src_dir: str) -> list[Violation]:
    """Recursively audits all supported source files in the given directory."""
    all_violations: list[Violation] = []
    if not Path(src_dir).exists():
        return all_violations

    for root, dirs, files in os.walk(src_dir):
        dirs[:] = [d for d in dirs if d not in EXCLUDED_DIRECTORIES]
        for f in sorted(files):
            ext = Path(f).suffix.lower()
            if ext not in AUDIT_EXTENSIONS and ext not in {".css", ".html"}:
                continue
            full_path = os.path.join(root, f)
            try:
                with open(full_path, encoding="utf-8", errors="replace") as fh:
                    all_violations.extend(audit_file_content(full_path, fh.read()))
            except OSError as err:
                all_violations.append(
                    Violation("RULE-READ-ERROR", full_path, 1, f"Failed to read file: {err}", "ERROR")
                )
    return all_violations


def main() -> None:
    """CLI entrypoint for PT code rules and docblock audit."""
    parser = argparse.ArgumentParser(
        description="Verify code structure, What & Why docblocks, and design token rules."
    )
    parser.add_argument("--src", default="src/", help="Source directory to audit (default: src/)")
    parser.add_argument(
        "--strict",
        action="store_true",
        help="Exit with code 1 if any violation is found (default: soft warnings, exit 0)",
    )
    args = parser.parse_args()

    print(f"{BOLD}{BLUE}=== Running PT Code Rules & Documentation Audit ==={NC}")
    print(f"Scanning target directory: {args.src}\n")
    violations = audit_directory(args.src)

    if not violations:
        print(
            f"{GREEN}{BOLD}✔ 0 violations detected! Code adheres to What & Why standard and theme rules.{NC}"
        )
        sys.exit(0)

    print(f"{YELLOW}Audit findings ({len(violations)} notice(s)):{NC}")
    for v in violations:
        color = RED if v.severity == "ERROR" else YELLOW
        print(f"  {color}[{v.rule_id}]{NC} {v.file_path}:{v.line_number} — {v.message}")

    if args.strict:
        print(f"\n{RED}{BOLD}✖ Audit failed in strict mode ({len(violations)} violation(s)).{NC}")
        sys.exit(1)
    print(f"\n{GREEN}✔ Audit completed (soft warnings reported; build unblocked).{NC}")
    sys.exit(0)


if __name__ == "__main__":
    main()
