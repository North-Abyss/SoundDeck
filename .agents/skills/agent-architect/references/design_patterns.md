# Agent Architect: Design Patterns & Argon Optimization Rules

## 1. Annie Wang's 3 Agent Architectures

### (a) Single Flexible Agent (Default)
- **Use when:** Requirements are exploratory, debugging spans unknown files, or changes affect <=3 tightly coupled files.
- **Why:** Avoids handoff serialization overhead, context duplication, and premature task decomposition.
- **Protocol:** Investigate -> Write failing test -> Implement -> Verify -> Code review in a fresh session.

### (b) Specialized Subagent Team
- **Use when:** Work partitions cleanly across **disjoint layer ownership** with zero overlapping file edits:
  - *Frontend (`src/frontend/`, `src/themes/`)*: UI components, state, theme tokens.
  - *Backend & Data (`src/backend/`, `src/database/`, `src/integrations/`)*: APIs, schemas, auth/tenant isolation.
  - *DevOps (`config/`, `scripts/`, `packaging/`)*: CI/CD, Docker, env parity, packaging.
- **Why:** Prevents merge conflicts, keeps each subagent's context window lean, and pairs cheap/fast models for exploration with stronger models for integration.
- **Protocol:** Assign explicit `Target Files` and `Untouched Files` to every subagent; merge only after independent verification passes.

### (c) Deterministic Graph Workflow (`run_workflow`)
- **Use when:** Executing fixed, repeatable multi-stage pipelines (CI checks, release trains, schema migration + backup + smoke-test chains, nightly audits).
- **Why:** Transitions are typed, ordered, and deterministic—eliminating LLM routing drift on well-defined state machines.
- **Protocol:** Model stages as explicit nodes with typed inputs/outputs, hard pre/postconditions, and automated rollback hooks.

---

## 2. Argon 200k-Line Optimization Rules
1. **Bounded `/goal` Loops:**
   - Every iterative `/goal` or self-healing loop must declare an explicit step ceiling and stop immediately on the Two-Strike Circuit Breaker (`circuit-breaker` skill).
   - Never run unbounded retry loops hoping tests pass by chance.
2. **Independent Holdout Verification:**
   - Never treat an agent's self-authored smoke check as sufficient proof.
   - Gate merges on independent holdout checks (`./run.sh --test`, `./run.sh --build`, `./run.sh --audit`) plus fresh-context adversarial `/code-review`.
3. **"Agent explores, Maintainer subtracts":**
   - Agents naturally explore broad solution spaces and emit extra wrappers, speculative abstractions, and verbose helpers.
   - Maintainers and reviewers must actively **subtract** unnecessary layers, dead branches, and clever one-liners so the final diff is minimal and obvious.

## 3. Topology Anti-Patterns to Reject
- Spawning parallel subagents for single-file or tightly coupled edits.
- Allowing two parallel subagents to write to the same file or shared config.
- Using free-form agent loops where a deterministic script or `run_workflow` graph belongs.
