---
name: doc-governance
description: Enforces the "What & Why" function documentation standard and module provider manifest patterns for human and AI code comprehension.
---

# Doc Governance Skill (What & Why Enforcement)

Use this skill when writing new functions, reviewing code, or refactoring modules.
**Goal:** Ensure every exported symbol is self-documenting for both human reviewers and AI agents.

## The What & Why Rule
Every exported function, method, class, or hook must have:
1. **Summary (WHAT):** 1-sentence description of behavior.
2. **Rationale (WHY):** Why this function exists, what problem it solves, what breaks if removed.
3. **Contract:** `@param`, `@returns`, `@throws` with types and constraints.
4. **Example:** Minimal working usage snippet.

## Format Reference
- **TypeScript/JS:** Use TSDoc with `@remarks` for the WHY section.
- **Python:** Use Google-style docstrings with `[WHY]` heading.
- **Dart:** Use `///` doc comments with `[WHY]` heading.
- Full specification: [src/ARCHITECTURE.md §9](src/ARCHITECTURE.md).

## Module Provider Manifest
Files acting as providers (state stores, API clients, database repos, integrations) must have:
- `MODULE PROVIDER: <Name>` header
- `[PURPOSE]`, `[WHY THIS EXISTS]`, `[EXPORTS]`, `[DEPENDENCIES]`
- Optional: `[AI CONSTRAINTS]` for security-critical modules

## Quick Audit Checklist
- [ ] Does every new exported function have a What & Why docblock?
- [ ] Does every new provider file have a Module Manifest header?
- [ ] Are @param types documented (not just names)?
- [ ] Is the WHY section explaining rationale, not restating the function name?
- [ ] Are orphan comments from previous logic cleaned up?

## Automated Verification
Run the code rules auditor to scan for violations:
```bash
python3 scripts/dev/verify_code_rules.py --src src/
```
