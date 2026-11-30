# ⚡ Antigravity Model Quota & Token Optimization Guide

> **Target Audience:** Developers operating on **Google AI Pro** plans in Google Antigravity IDE & 2.0  
> **Master Reference:** [AGENTS.md](../../AGENTS.md) │ [.agents/skills/circuit-breaker/SKILL.md](../../.agents/skills/circuit-breaker/SKILL.md)

---

## 1. Understanding Your Quota Windows (Diagnosis of Google AI Pro)

In Antigravity (`Settings -> Models & Usage`), your quota is partitioned into two distinct model engines with fundamentally different rate limits:

```text
┌─────────────────────────────────────────────────────────────┐
│  Claude & GPT Models (Anthropic / OpenAI Engine)            │
│  - Weekly Limit: Strict token bucket (~10-25 heavy turns).  │
│  - 0% Remaining: Hard locked until weekly reset (2-3 days). │
└─────────────────────────────────────────────────────────────┘

┌─────────────────────────────────────────────────────────────┐
│  Gemini Models (Google Core Engine)                         │
│  - 5-Hour Rolling Limit: Fast replenishing pool (e.g. 82%). │
│  - Weekly Limit: High-capacity reservoir (e.g. resets in 1h)│
│  - 1M - 2M Token Context Window.                            │
└─────────────────────────────────────────────────────────────┘
```

### Why Claude "Destroys Quota in One Message & 3 Minutes"
When operating an agent in multi-file projects, a single message can ingest:
- 15,000+ tokens of system prompt, user rules, and active file context.
- Multiple consecutive tool calls (`view_file`, `list_dir`, `run_command`, subagents).
- In a single turn, the total input/output token count can easily surge to **50,000–100,000 tokens**.
- Because Claude Opus 4.6 (Thinking) has tight rate limits on Google AI Pro, **one or two heavy conversations can completely exhaust the entire weekly Claude quota in minutes**.

---

## 2. Immediate Tactical Solutions in Antigravity

### Solution 1: Model Routing (Gemini Flash as Primary Workhorse)
- **Use Gemini 3.8 Flash (High) for 90% of Daily Work:**
  - File viewing, directory searches, editing code, running test commands, writing documentation, and Git synchronization.
  - Gemini Flash consumes approximately **1/10th the quota** of Pro/Opus, allowing you to work for hours without hitting limits.
- **Reserve Claude Opus or Gemini Pro strictly for:**
  - Complex architectural trade-off decisions or refactoring legacy algorithms after your weekly quota resets.

### Solution 2: Toggle "Enable AI Credit Overages"
- In **Settings -> Models & Usage**, toggle **Enable AI Credit Overages** ON.
- If you have Google AI credits or billing enabled, Antigravity IDE will seamlessly use AI credits to fulfill requests once your base quota is exhausted, preventing hard lockouts during critical sprints.

### Solution 3: Surgical Prompt Scoping (Zero Whole-File Dumps)
- **Do not paste whole files into chat:**
  - **Bad:** Pasting an entire 800-line JSON schema or 500-line source file directly into the prompt.
  - **Good:** Use targeted `@file` mentions with line numbers: `@src/ARCHITECTURE.md#L10-L40`.
- Let the agent use `view_file` with precise `StartLine` and `EndLine` ranges rather than reading full files at once.

### Solution 4: Leverage Planning Mode (`/plan`)
- When starting any non-trivial feature or refactor, type `/plan`.
- In planning mode, the agent creates an implementation plan artifact first. This forces alignment on exact target files and contracts before running modifying commands, preventing wasted tokens on trial-and-error edits.

### Solution 5: Enforce the Two-Strike Circuit Breaker
- As codified in **[AGENTS.md](../../AGENTS.md)** (Section 2) and guided by `.agents/skills/circuit-breaker`:
  > *If a test or build fails TWO CONSECUTIVE TIMES on the same root cause, the agent MUST STOP editing code and emit a Stuck Brief.*
- This hard stop prevents runaway token loops where agents repeatedly edit code without making progress.

---

## 3. Parallel Alternatives & External Fallback Solutions

When your IDE quota is depleted and you cannot wait for the reset window, use these tested parallel options:

### 1. Google AI Studio (Free-Tier Gemini API)
- Visit `https://aistudio.google.com/` and generate a free API key.
- Google AI Studio provides a **generous free tier** (up to 15 RPM / 1M TPM) for Gemini 1.5 Flash and Gemini 2.0 Flash.
- You can query it via curl, Python scripts, or terminal CLI tools when IDE quota is throttled.

### 2. OpenRouter / DeepSeek Fallbacks
- **DeepSeek V3 / R1 via OpenRouter (`openrouter.ai`)**:
  - Provides state-of-the-art reasoning at **$0.14 per 1M input tokens** (less than 1% the price of Claude Opus).
  - A $5 deposit can easily fund weeks of heavy coding queries.

### 3. Antigravity CLI (`agy`) for Headless Automation
- You can run tasks directly in your terminal via the Antigravity CLI:
  ```bash
  # Check agy CLI settings
  agy --help
  ```
- Run targeted headless verification rather than full interactive conversational turns.

---

## 4. Low-Token Testing & Debugging Protocol

During bug fixing, running full test suites and pasting noisy stack traces multiplies context size exponentially across turns. Follow these rules:

| Waste Source | Low-Token Fix | Command / Rule |
|---|---|---|
| Re-running entire test suite per typo | Scope to 1 test file/target until final verification | `./run.sh --test --only tests/unit/test_auth.py --quiet -x` |
| Reading verbose passing test output | Suppress banners & passing dots | `-q` / `--quiet`, `pytest --tb=short -q`, Jest `--silent` |
| Re-running failed command to re-read trace | Inspect compact saved failure tail cleanly | `tail -n 35 workspace/tmp/last_test_failure.log` |
| Playwright/DOM console spam | Cap stdout errors to top 5 unique errors | `./scripts/dev/verify_web.sh <url>` (logs to `workspace/audit/web_console.log`) |
| 3+ failed debug loops bloating history | Trigger Two-Strike Circuit Breaker → reset/compact | Write Stuck Brief, run `/compact` or fresh thread |
