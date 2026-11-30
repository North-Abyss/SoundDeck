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
