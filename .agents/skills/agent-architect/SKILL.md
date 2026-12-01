---
name: agent-architect
description: Routes tasks across Single-Agent, Subagent-Team, or Deterministic-Graph (run_workflow) architectures using Argon optimization rules.
---

# Agent Architect Skill

Select the lightest viable execution topology before spawning agents or writing orchestration code.

## Architecture Router (Annie Wang's 3 Patterns)
| Task Profile | Architecture | When to Use |
|---|---|---|
| Exploratory / ad-hoc edits | **Single Flexible Agent** (Default) | Unclear scope, fast iterative edits, single-layer fixes. |
| Parallel disjoint work | **Specialized Subagent Team** | Multi-module tasks with disjoint layer ownership (`src/frontend` vs `src/backend`). |
| Fixed multi-stage pipeline | **Deterministic Graph Workflow (`run_workflow`)** | Repeatable CI/release gates, strict ordered verification stages. |

## Argon 200k-Line Optimization Golden Rules
1. **Bounded `/goal` Loops:** Cap autonomous retry/goal loops (`max_steps`, circuit-breaker after 2 consecutive identical failures).
2. **Independent Holdout Verification:** Validate final outputs with independent holdout tests/checks never seen during generation.
3. **"Agent explores, Maintainer subtracts":** Favor minimal, readable diffs; reject speculative abstractions or over-engineered wrappers.
4. **Disjoint Layer Ownership:** Never let parallel subagents edit overlapping files or shared state.

## Verification & References
- Audit skill & topology compliance: `python3 scripts/dev/verify_template.py`
- Full routing decision matrix, workflow patterns, and Argon postmortem rules: [references/design_patterns.md](references/design_patterns.md)
