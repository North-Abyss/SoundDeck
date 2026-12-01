---
name: code-review
description: Performs fresh-context adversarial code reviews on git diffs against the original specification without self-confirmation bias.
---

# Fresh-Context Code Review Skill

Use this skill at the end of a feature implementation before syncing or merging.
**Golden Rule:** _"Never let an agent grade its own homework in the same session."_

## Review Protocol

1. **Analyze Diff Only:**
   - Inspect `git diff` against the active branch base (`git diff origin/main` or `git diff HEAD~1`).
   - Do not assume previous explanations from prior messages were correct.
2. **Boolean Pass/Fail Rubrics (Deterministic Grading):**
   - Avoid subjective 1–5 scores; grade every gate strictly as **PASS / FAIL** with regression deltas against `specs/` & Critical User Journeys (CUJs).
   - [ ] **Contract Compliance:** Matches `specs/<task-name>.md` without extra scope.
   - [ ] **Negative Space Check:** Zero edits to files listed under "Untouched Files".
   - [ ] **Too-Clever PR Check:** Reject unnecessary abstractions, premature indirection, or clever one-liners (_"Agent explores, Maintainer subtracts"_).
   - [ ] **Mock Test Detection:** Tests assert real behavioral outcomes, not merely the agent's own mocks.
   - [ ] **Secret / Hardcode Check:** Zero magic strings, raw inline hex colors, or credentials introduced.
   - [ ] **What & Why Documentation:** New/modified exported symbols include What & Why docblocks (`@remarks` / `[WHY]`).
   - [ ] **Error Handling & Regressions:** Exceptions caught/typed cleanly; zero CUJ or test suite regressions.
3. **Verdict Output:**
   - **PASS:** All boolean gates satisfied; ready for `./git-sync.sh`.
   - **REJECT:** List failed boolean gates with exact `file:line` findings and required subtractions/fixes.
