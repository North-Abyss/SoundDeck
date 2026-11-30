---
name: circuit-breaker
description: Hard quota and loop circuit breaker. Stops runaway token loops after two failed attempts and outputs a structured Stuck Brief.
---

# Circuit Breaker Skill (The Two-Strike Rule)

Use this skill whenever an agent attempts to fix a bug, build error, or failing test.
**Goal:** Prevent burning API quotas, hallucinating cyclical fixes, or corrupting working code.

## The Two-Strike Rule
If a build, linter, or test fails **TWO CONSECUTIVE TIMES** on the same issue:
1. **HALT IMMEDIATELY:** Do not make a 3rd blind code edit or rerun the test command.
2. **Revert or Stash Dangerous Changes:** If changes broke previously passing tests, use `git restore` on uncommitted files.
3. **Emit a Stuck Brief:** Output a brief in chat using this exact format:

```markdown
### 🛑 Circuit Breaker Triggered: Stuck Brief

1. **Attempts Made:**
   - Attempt 1: [What was changed and what broke]
   - Attempt 2: [What was changed and why it still failed]

2. **Exact Compiler / Test Output:**
   ```
   [Paste only the critical 5-10 lines of error output]
   ```

3. **Root-Cause Hypothesis:**
   - [Why the current approach is failing]

4. **Proposed Options:**
   - Option A: [Alternative architecture / fix]
   - Option B: [Request human clarification or API contract change]

**Awaiting user / architect decision before continuing.**
```

## Token Recovery After Halt
Once the root cause is clarified or fixed, consider starting a fresh session or running `/compact` with the Stuck Brief so dead failed hypotheses do not keep re-consuming context tokens on every turn.
