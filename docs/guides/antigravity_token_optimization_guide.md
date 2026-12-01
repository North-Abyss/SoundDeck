# ⚡ Antigravity Model Quota & Token Optimization Guide

> **Target Audience:** Developers operating **Google Antigravity IDE** & CLI workflows  
> **Master Reference:** [AGENTS.md](../../AGENTS.md) │ [model_benchmarks_and_routing.md](./model_benchmarks_and_routing.md) │ [.agents/skills/circuit-breaker/SKILL.md](../../.agents/skills/circuit-breaker/SKILL.md)

---

## 1. Gemini 4 Hydrogen Effort Economics & Prefix Caching

In modern agentic loops, token burn is driven less by single prompts than by **repeated multi-turn tool calls** (`view_file`, `run_command`, subagents) inflating context prefixes across 10–30 steps. Your two primary cost levers are **Gemini 4 Hydrogen thinking-effort selection** and **95% prefix cache hit hygiene**.

### 1.1 Gemini 4 Hydrogen Effort Tiers (1M Context / 65K Output)

| Thinking Effort | AA Intel Index v5.0.2 | Cost / Task | Primary Antigravity Role                                                                        |
| --------------- | --------------------- | ----------- | ----------------------------------------------------------------------------------------------- |
| `low`           | `27`                  | `$0.37`     | Routine ops: file inspection, git status/sync, doc formatting, simple one-line fixes            |
| `medium`        | `41`                  | `$0.80`     | **Default workhorse (80% of tasks):** standard coding, single-module TDD loops, unit test fixes |
| `high`          | `51`                  | `$1.87`     | Multi-file refactors, architecture planning (`/plan`), tricky cross-layer debugging             |
| `xhigh`         | `54`                  | `$3.16`     | Deep root-cause diagnosis, security hardening, or fallback to **Gemini 4 Neon** / **Carbon**    |

### 1.2 Achieving 95% Prefix Cache Hit Hygiene

Gemini 4 Hydrogen charges `$1.50 / 1M` uncached input tokens vs **`$0.075 / 1M` cached input tokens (a 95% input discount)**. To keep prefix cache hits near **95%** across long coding sessions:

- **Pin static context at the top:** Keep `AGENTS.md`, active `specs/*.md`, and architectural rules untouched at the start of the session prefix.
- **Never mutate earlier turns or reorder system instructions mid-thread:** Appending strictly to the tail preserves the cached KV prefix; editing earlier messages invalidates the entire prefix cache.
- **Consolidate tool outputs:** Avoid interleaving giant uncached file dumps early in a thread when a narrow line range suffices.

---

## 2. Immediate Tactical Controls in Antigravity

### Solution 1: Surgical Prompt Scoping (Zero Whole-File Dumps)

- **Do not paste whole files into chat:**
  - **Bad:** Pasting an entire 800-line schema or 500-line module directly into a prompt.
  - **Good:** Use targeted `@file` mentions with line bounds: `@src/ARCHITECTURE.md#L10-L40`.
- Let the agent call `view_file` with explicit `StartLine` and `EndLine` ranges instead of loading entire files at once.

### Solution 2: Leverage Planning Mode (`/plan`) & Enable AI Credit Overages

- Start non-trivial features with `/plan` so the agent aligns on exact target files and test contracts before executing modifying commands—eliminating trial-and-error token burn.
- In **Settings -> Models & Usage**, enable **AI Credit Overages** (if billing/credits are configured) so critical sprints are never hard-locked mid-build.

### Solution 3: Enforce the Two-Strike Circuit Breaker

- As codified in **[AGENTS.md](../../AGENTS.md)** (Section 2) and `.agents/skills/circuit-breaker`:
  > _If a test or build fails TWO CONSECUTIVE TIMES on the same root cause, the agent MUST STOP editing code and emit a Stuck Brief._
- Hard-stopping prevents runaway debug loops from multiplying context size exponentially.

---

## 3. OpenCode ZDR Free-Model Offloading

Offload read-only exploration, adversarial `git diff` review, and test-log triage to **Zero Data Retention (ZDR)** OpenCode Zen free models so you save **100%** of your Antigravity Gemini 4 quota for actual architecture and edits. See [model_benchmarks_and_routing.md](./model_benchmarks_and_routing.md) for all 11 model benchmarks, privacy matrices, and live PT empirical scores.

```bash
# Read-only codebase exploration (opencode/hy4-flash-free — Tencent Hunyuan 4 Flash, 4.76s avg, ZDR)
opencode run --archived --auto --agent explorer "Map auth middleware entry points under src/"

# Adversarial spec & Too-Clever diff review (opencode/deepseek-v4.1-flash-free — ZDR, stagger parallel bursts)
opencode run --archived --auto --agent reviewer "Review staged git diff against specs/active.md"

# Targeted test execution & failure triage (opencode/deepseek-v4.1-flash-free — ZDR)
opencode run --archived --auto --agent tester "Run ./run.sh --test --only tests/unit/test_gear_upgrade.py --quiet"
```

> [!WARNING]
> **Privacy & Naming Guardrails:**
>
> - `opencode/hy4-flash-free` is **Tencent Hunyuan 4 Flash** (`tencent/hy4-flash`), NOT Gemini 4 Hydrogen.
> - Use **only ZDR / No Training** models (`opencode/deepseek-v4.1-flash-free`, `opencode/hy4-flash-free`, `opencode/beam-free`) on private/client code. Never pass proprietary code to non-ZDR stealth/trial models (`big-pickle`, `iceman-free`, `flint-40b-free`, `nemotron-*`, `mimo-*`).

---

## 4. Three Memory Patterns Without Context Bloat

Following the **AI Agent Clinic** context-budget architecture, PT eliminates quadratic transcript bloat using three tiered memory patterns:

| Pattern                                 | Mechanism in PT                                                                                                                                      | Measured Token Savings                             | Operational Rule                                                                                                                                                                                                              |
| --------------------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------- | -------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **1. Rolling Window + Condensed Turns** | Condense prior assistant turns to a **40-word** summary of actions, files touched, and outcome while keeping only the latest active turns verbatim.  | **`-86%` tokens** vs raw unpruned tool transcripts | Never replay full raw tool outputs from 5+ turns ago; keep a 40-word turn digest.                                                                                                                                             |
| **2. Rolling Summary Compaction**       | Run `/compact` when threads grow stale, and keep **`log.md` capped at ~5 recent active sessions**, archiving older sessions to `docs/archive/`.      | **`200 -> 92` tokens** per compacted session block | Archive stale `log.md` entries during wrap-up rather than letting session history grow unbounded.                                                                                                                             |
| **3. Distilled Cross-Session Facts**    | Store durable Architectural Decision Records (ADRs) & invariants in **`agent-memory.md`** and the **`memory` MCP** graph rather than narrative logs. | **`1,400 -> 24` tokens** per recalled fact         | Distill decisions into crisp 1-line invariants; verify changes with boolean pass/fail CUJ assertions (see [model_benchmarks_and_routing.md §6](./model_benchmarks_and_routing.md#6-cuj-boolean-evaluation-agent-eval-notes)). |

---

## 5. Low-Token Testing & Debugging Protocol

During bug fixing, running full test suites and pasting noisy stack traces multiplies context size across turns. Follow these rules:

| Waste Source                               | Low-Token Fix                                        | Command / Rule                                                                  |
| ------------------------------------------ | ---------------------------------------------------- | ------------------------------------------------------------------------------- |
| Re-running entire test suite per typo      | Scope to 1 test file/target until final verification | `./run.sh --test --only tests/unit/test_auth.py --quiet -x`                     |
| Reading verbose passing test output        | Suppress banners & passing dots                      | `-q` / `--quiet`, `pytest --tb=short -q`, Jest `--silent`                       |
| Re-running failed command to re-read trace | Inspect compact saved failure tail cleanly           | `tail -n 35 workspace/tmp/last_test_failure.log`                                |
| Playwright/DOM console spam                | Cap stdout errors to top 5 unique errors             | `./scripts/dev/verify_web.sh <url>` (logs to `workspace/audit/web_console.log`) |
| 3+ failed debug loops bloating history     | Trigger Two-Strike Circuit Breaker → reset/compact   | Write Stuck Brief, run `/compact` or fresh thread                               |
