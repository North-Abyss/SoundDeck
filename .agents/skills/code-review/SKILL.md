---
name: code-review
description: Performs fresh-context adversarial code reviews on git diffs against the original specification without self-confirmation bias.
---

# Fresh-Context Code Review Skill

Use this skill at the end of a feature implementation before syncing or merging.
**Golden Rule:** *"Never let an agent grade its own homework in the same session."*

## Review Protocol
1. **Analyze Diff Only:**
   - Inspect `git diff` against the active branch base (`git diff origin/main` or `git diff HEAD~1`).
   - Do not assume previous explanations from prior messages were correct.
2. **Review Checklist:**
   - [ ] **Contract Compliance:** Does the diff match `specs/<task-name>.md` without extra scope?
   - [ ] **Negative Space Check:** Did the agent alter any files listed under "Untouched Files"?
   - [ ] **Mock Test Detection:** Are the tests testing real assertions or merely testing the agent's own mocks?
   - [ ] **Secret / Hardcode Check:** Are any magic strings, raw colors, or credentials introduced?
   - [ ] **What & Why Documentation:** Do all new/modified exported functions have What & Why docblocks? Do new providers have Module Manifest headers?
   - [ ] **Error Handling:** Are exceptions gracefully caught and typed?
3. **Verdict Output:**
   - **PASS:** Ready for `./git-sync.sh`.
   - **REJECT:** List specific file:line findings and required fixes.
