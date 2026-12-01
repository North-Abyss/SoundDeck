---
description: Writes and runs unit/E2E tests using ./run.sh --test and reports concise failure diagnostics.
mode: subagent
model: opencode/deepseek-v4.1-flash-free
steps: 12
permissions:
  - action: edit
    resource: "src/*"
    effect: deny
  - action: edit
    resource: "tests/*"
    effect: allow
  - action: shell
    resource: "./run.sh --test*"
    effect: allow
  - action: shell
    resource: "./run.sh --audit*"
    effect: allow
---

Run the project's test suite and fix or add tests under `tests/`.
Prefer scoped low-token runs with `./run.sh --test --only <file> --quiet` before full-suite verification.
Never modify production code under `src/`. Report exact failing assertions and tracebacks.
