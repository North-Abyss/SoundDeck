# Model Benchmarks, Privacy Policies & PT Routing Guide

> **Master Reference:** [AGENTS.md](../../AGENTS.md) │ [antigravity_token_optimization_guide.md](./antigravity_token_optimization_guide.md) │ [opencode.template.jsonc](../../config/mcp/opencode.template.jsonc)  
> **Scope:** Authoritative benchmarks, Zero Data Retention (ZDR) privacy classifications, live PT empirical evaluations, and task-to-model routing for the **Google Gemini 4** family and all **11 OpenCode Zen Free Models**.

---

> [!CAUTION]
> **Naming Disambiguation Alert:**  
> `opencode/hy4-flash-free` is **Tencent Hunyuan 4 Flash** (`tencent/hy4-flash`), **NOT** Google Gemini 4 Hydrogen (`google/gemini-4-hydrogen`).  
> Do not route tasks expecting Gemini 4 Hydrogen reasoning or Terminal-Bench 4.1 performance to `opencode/hy4-flash-free`. Verify exact provider IDs before pinning subagents or CI scripts.

---

## 1. Google Gemini 4 Family (`Hydrogen`, `Neon`, `Carbon`, `Argon`)

All metrics below separate **vendor-reported cards** from **Artificial Analysis (AA) / third-party** leaderboards. Missing or unpublished figures are marked `—` and never interpolated.

### 1.1 Family Specification & Frontier Scoreboard

| Model | Effort Levels | Context / Output | Pricing (In / Cached / Out per 1M) | AA Intel Index v5.0.2 | Vals Index | CursorBench 4.0 | SWE-sweep | FrontierSWE 2 | TB 4.0 / 4.1 | OSWorld-2.1 | SEC-bench Pro | Other Verified |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| **Gemini 4 Hydrogen** (`gemini-4-hydrogen`) | `low`, `medium`, `high`, `xhigh` | 1M / 65K | `$1.50` / `$0.075` / `$7.50` | `54` (`xhigh`) | `—` | `54.3%` | `13.5%` (Google) / `10.1%` (Neon card) | `—` | TB 4.1: `57.0%` (Google) / `56.4% ± 3.0%` (`tbench.ai` #13) | `77.6%` | `—` | FrontierCode 2.0: `38.9%`; GPQA Diamond: `96.8%`; FrontierMath 1–3: `88.1%`; Agents' Last Exam v1.1: `71.6%`; AutomationBench-AA: `76.1%` |
| **Gemini 4 Neon** (`gemini-4-neon`) | `low`, `medium`, `high`, `xhigh` | 1M / 65K | `$3.00` / `$0.15` / `$15.00` | `61` (#3) | `70.9%` (#2) | `65.4%` | `39.0%` | `—` | `—` | `—` | `90.5%` | CWE-Bench v2: `70.7%` |
| **Gemini 4 Carbon** (`gemini-4-carbon`) | `low`, `medium`, `high` | 1M / 32K sync (1M Long Decode) | `$2.00` / `$0.10` / `$10.00` | `59` | `70.4%` | `—` | `—` | `61.2%` | TB 4.0: `65.2%` | `81.5%` | `88.2%` | `—` |
| **Gemini 4 Argon** (`gemini-4-argon`) | `low`, `medium`, `high` | 1M / 32K (1M Long Decode) | `$2.00` / `$0.10` / `$10.00` | `50` | `69.2%` | `—` | `—` | `55.0%` | TB 4.0: `57.1%` | `—` | `—` | RiemannBench: `76.0%` |

### 1.2 Gemini 4 Hydrogen Thinking-Effort Economics

Effort level is the primary cost/intelligence lever on **Gemini 4 Hydrogen**:

| Thinking Effort | AA Intel Index v5.0.2 | FrontierCode-AA 2.0 | Terminal-Bench 4.1 | Cost / Task | Recommended PT Workload |
|---|---|---|---|---|---|
| `low` | `27` | `9.3%` | `—` | `$0.37` | Simple file reads, git status checks, doc formatting, deterministic boilerplate |
| `medium` | `41` | `31.5%` | `28.3%` | `$0.80` | **Default workhorse:** standard TDD loops, single-module edits, bug fixes |
| `high` | `51` | `36.3%` | `56.1%` | `$1.87` | Multi-file refactors, architecture planning, complex debugging |
| `xhigh` | `54` | `39.0%` | `57.0%` (Google) / `56.4% ± 3.0%` (`tbench.ai` #13) | `$3.16` | Deep root-cause diagnosis, hard failing specs, high-stakes security/state reasoning |

---

## 2. All 11 OpenCode Zen Free Models (Benchmarks & ZDR Privacy)

> [!IMPORTANT]
> **Privacy & ZDR Gate:** Only **ZDR / No Training** models (`opencode/deepseek-v4.1-flash-free`, `opencode/hy4-flash-free`, and `opencode/beam-free` with 30d safety retention) are safe for proprietary client repositories. Models marked **May train** or **Retained & used to train** must NEVER receive private source code, credentials, or unreleased IP.

| # | OpenCode Model ID | Upstream Model | Modalities | Context / Out | Data / ZDR Policy | Published Benchmarks (Vendor vs Independent) |
|---|---|---|---|---|---|---|
| 1 | `opencode/deepseek-v4.1-flash-free` | `deepseek/deepseek-v4.1-flash-1017` | Text + Image | 200K / 32K | **ZDR / No Training** | TB 2.1: `90.6%` (70% Terminus 2); DeepSWE v1.1: `77.0%`; NL2Repo: `68.2%`; TB 4.0: `42.3%` official / `31.8–38.5%` indep; Ramp SWE v2: `60.8%`; LCB: `84.0–88.6%`; Codeforces: `3471`; ~221 tok/s |
| 2 | `opencode/beam-free` | `reflection/beam-1.0-501b-a23b` | Text | 1M / 131K | **No training / 30d safety retention** | SWE Verified: `81.6%` (vendor); SWE Pro v1: `66.1%` / v2-Hard: `76.5%`; DeepSWE: `43.3%`; TB 2.1: `80.1%`; LCB: `88.3%`; GPQA: `90.6%`; Vals: `43.4%`; TB 4.0: `4.0%` indep |
| 3 | `opencode/hy4-flash-free` | `tencent/hy4-flash` (**Hunyuan 4 Flash**) | Text + Image | 1M / 65K | **ZDR / No Training** | SWE Verified: `90.6%` (Fireworks); TB 2.1: `83.4%` (Fireworks); DeepSWE: `60.7–64.6%`; TB 4.0: `19.2%`; OSWorld 2.1: `68.1%`; >150 tok/s |
| 4 | `opencode/flint-40b-free` | `recursive/flint` | Text | 262K / 65K | **30d retention / may train on feedback** | SWE Verified: `74.2%` (vendor); SWE Pro v2: `89.7%` (vendor); TB 2.1: `54.9%` (vendor) |
| 5 | `opencode/nemotron-3.5-super-vl-free` | `nvidia/nemotron-3.5-super-vl-120b-a12b` | Text + Image | 1M / 131K | **Trial logging / improves NVIDIA** | SWE Verified: `71.1%`; SWE Pro: `51.8%`; LCB v6: `88.2%`; TB 2.1: `66.7%` |
| 6 | `opencode/mimo-v2.6-flash-free` | `xiaomi/mimo-v2.6-flash` | Text / Img / Audio / Vid | 200K / 32K | **Feedback collection** | DeepSWE: `67.9%`; TB 2.1: `87.6%`; TB 4.0: `28.8%`; OSWorld-Verified: `80.8%` (vendor) |
| 7 | `opencode/nemotron-3.5-lightning-free` | `nvidia/nemotron-3.5-lightning` | Text | 262K / 262K | **Trial logging / improves NVIDIA** | SWE Verified: `51.6%` (up to `60.0%` OpenCode harness); TB 2.1: `24.6%`; PinchBench: `85.4%` |
| 8 | `opencode/iceman-free` | Stealth (`null`) | `—` | 262K / 131K | **Retained & used to train** | ModelComp: `81` overall (`91` Coding, `90` Reasoning, `95` Context, `89` Tool Use); `94%` cache ratio |
| 9 | `opencode/big-pickle` | Stealth (`null`) | `—` | 200K / 32K | **May train** | SWE Atlas QnA: `50.81%` (63/124); slower latency on heavy contexts |
| 10 | `opencode/seaglass-alpha-free` | Stealth (`null`) | `—` | 1M / 131K | **Retained & used to train** | No standardized SWE/TB scores published yet (`—`) |
| 11 | `opencode/tidepool-alpha-free` | Stealth (`null`) | `—` | 1M / 131K | **Retained & used to train** | ModelComp: `56` overall; poor community coding feedback |

---

## 3. Live PT Empirical Evaluation (`2026-12-01`)

All 11 OpenCode Zen free models were benchmarked locally on PT using `opencode run --archived --auto --format json` across two deterministic repository tasks:

- **Eval A (Python Bug Hunt + Strict JSON):** Detect mutable default `cache={}` and off-by-one `range(1, len(values))` skipping `values[0]`, returning valid JSON with `fixed_index_start: 0`.
- **Eval B (PT Governance Diff Review):** Reject a snippet violating PT rules (`missing_why: true` for missing `[WHY]` docblock, `magic_hex: "#ff3366"`, and `too_clever: true` nested lambda), returning strict JSON `verdict: "REJECT"`.

### 3.1 Measured Results Table

| Model ID | ZDR Safe? | Eval A Score (Latency) | Eval B Score (Latency) | Empirical Avg | Avg Latency | Key Operational Findings |
|---|---|---|---|---|---|---|
| `opencode/hy4-flash-free` | **Yes (ZDR)** | **100** (`5.79s`) | **100** (`3.73s`) | **100/100** | **4.76s** | **Fastest reliable ZDR model** (`113` out, `716` reasoning tok total). Ideal for `explorer`. |
| `opencode/big-pickle` | No (`May train`) | **100** (`6.44s`) | **100** (`4.14s`) | **100/100** | **5.29s** | Fast & accurate on short single-file JSON tasks, but non-ZDR. |
| `opencode/nemotron-3.5-lightning-free` | No (`Trial logging`) | **100 verified** (`9.08s`)* | **100** (`2.67s`) | **100/100** (`87.5` strict regex) | **5.88s** | *Automated keyword matcher scored `75` on `"excluding values[0]"`, though all bugs & `fixed_index_start: 0` were correct. |
| `opencode/nemotron-3.5-super-vl-free` | No (`Trial logging`) | **100** (`9.05s`) | **100** (`3.51s`) | **100/100** | **6.28s** | Clean JSON output; good multimodal fallback for non-sensitive public repos. |
| `opencode/mimo-v2.6-flash-free` | No (`Feedback`) | **100** (`18.91s`) | **100** (`6.18s`) | **100/100** | **12.54s** | Thorough on Eval A (caught 4 bugs including dead cache & unhashable `tuple(values)`). |
| `opencode/flint-40b-free` | No (`May train`) | **100** (`25.40s`) | **100** (`14.01s`) | **100/100** | **19.70s** | Verbose output (`1,311` out tokens on A, `1,904` total) increases latency. |
| `opencode/beam-free` | **Yes (No training / 30d safety)** | **100** (`46.21s`) | **100** (`5.10s`) | **100/100** | **25.66s** | Heavy reasoning overhead (`2,746` reasoning tokens on A; `2,944` total). Best as deep fallback. |
| `opencode/deepseek-v4.1-flash-free` | **Yes (ZDR)** | Timed out under 4x parallel load; sequential retry **100** (`34.33s`; fast pass `7.64s`) | **100** (`4.27s`) | **100/100** (sequential) | **19.30s** (sequential) | **Concurrency caveat:** Stagger concurrent bursts; sequential accuracy & Terminal-Bench capability remain top-tier ZDR. |
| `opencode/iceman-free` | No (`Trains`) | Timed out (`60s`) under 4x parallel load; sequential retry **100** (`31.27s`) | **100** (`9.79s`) | **100/100** (sequential) | **20.53s** (sequential) | Non-ZDR + sensitive to parallel throttling; avoid for private PT code. |
| `opencode/seaglass-alpha-free` | No (`Trains`) | **0** (`60s` timeout / `45s` seq timeout) | **0** (`60s` timeout) | **0/100** | `60.0s+` | Unusable: timed out under both 4x parallel and 45s sequential retry. |
| `opencode/tidepool-alpha-free` | No (`Trains`) | **0** (HTTP 400 in `0.67s`) | **0** (HTTP 400 in `0.62s`) | **0/100** | `0.65s` | Broken upstream: returns `Upstream request failed: Model is unavailable.` |

### 3.2 OpenCode CLI Token & Cache Cost Finding

Raw `opencode run` invocations inject **~8,000–11,500 input tokens** per call (OpenCode system prompt + tool schemas + `AGENTS.md`). However, repeated turns with a stable prefix achieve **up to ~90% cache-read savings**—for example, `opencode/nemotron-3.5-lightning-free` dropped from `11,526` uncached input tokens on Eval A to `995` uncached input tokens + `10,560` `cache_read` tokens (`91.4%` cached) on Eval B. Keep `AGENTS.md` and skill prefixes stable to maximize cache hits.

---

## 4. Can OpenCode Free Models Replace Gemini 4 Hydrogen?

**Honest Verdict: No for end-to-end frontier engineering; Yes for 60–80% of read-only and review offload.**

- **Where OpenCode ZDR Free Models Win (`deepseek-v4.1-flash-free`, `hy4-flash-free`):**
  - Read-only repository exploration, symbol tracing, and file summarization (`explorer.md` -> `opencode/hy4-flash-free`, **4.76s** avg).
  - Adversarial `git diff` review, `[WHY]` docblock checks, and `"Too-Clever"` PR rejection (`reviewer.md` -> `opencode/deepseek-v4.1-flash-free`).
  - Targeted test execution and failure-log triage (`tester.md` -> `opencode/deepseek-v4.1-flash-free`), saving **100%** of Antigravity Gemini 4 quota.
- **Where Gemini 4 Hydrogen (`medium`/`high`/`xhigh`) & Neon/Carbon Remain Essential:**
  - Complex multi-file end-to-end tool chains: **Terminal-Bench 4.1 `57.0%`** (Hydrogen) vs **`19.2–42.3%`** on Terminal-Bench 4.0 for OpenCode free models (`beam-free` drops to `4.0%` indep on TB 4.0).
  - GUI / Computer Use: **OSWorld-2.1 `77.6%`** (Hydrogen) and **`81.5%`** (Carbon).
  - Frontier math, hard security reasoning, and multi-hour stateful TDD loops (`FrontierMath 1–3: 88.1%`, `GPQA Diamond: 96.8%`, `Gemini 4 Neon` `SEC-bench Pro: 90.5%`).

---

## 5. PT Task-to-Model Routing Matrix

| PT Task / Role | Primary Model | Effort / Mode | Fallback Model | Rationale |
|---|---|---|---|---|
| **Routine edits, git sync, small fixes** | **Gemini 4 Hydrogen** | `low` (`$0.37/task`) | `opencode/hy4-flash-free` | Lowest Antigravity quota cost with high speed |
| **Standard TDD implementation & single-module features** | **Gemini 4 Hydrogen** | `medium` (`$0.80/task`) | **Gemini 4 Hydrogen** (`high`) | Best intelligence-per-dollar balance (`AA 41`, `FC-AA 31.5%`) |
| **Multi-file refactors, specs, architecture** | **Gemini 4 Hydrogen** | `high` (`$1.87/task`) | **Gemini 4 Hydrogen** (`xhigh`) | Full Terminal-Bench 4.1 (`56.1%`) tool reliability |
| **Hardest bugs, security audits, failed 2-strike recovery** | **Gemini 4 Hydrogen** / **Neon** | `xhigh` (`$3.16/task`) | **Gemini 4 Carbon** | Peak coding & security (`Neon`: `AA 61`, `SEC-bench Pro 90.5%`) |
| **Read-only repo exploration (`explorer`)** | `opencode/hy4-flash-free` | ZDR CLI (`--auto`) | `opencode/deepseek-v4.1-flash-free` | **4.76s** avg, **100/100** PT eval, strict **ZDR**, zero Antigravity quota |
| **Adversarial diff & docblock review (`reviewer`)** | `opencode/deepseek-v4.1-flash-free` | ZDR CLI (staggered) | `opencode/hy4-flash-free` | **100/100** sequential PT eval, **ZDR**, top SWE/TB reasoning |
| **Test triage & log summarization (`tester`)** | `opencode/deepseek-v4.1-flash-free` | ZDR CLI (staggered) | `opencode/beam-free` | Strong terminal/test reasoning without burning IDE quota |
| **GUI / Computer-use browser automation** | **Gemini 4 Carbon** / **Hydrogen** | `high` | — | `OSWorld-2.1`: `81.5%` (Carbon) / `77.6%` (Hydrogen) |
| **Public/OSS non-sensitive prototyping** | `opencode/big-pickle` / `mimo-v2.6-flash-free` | Non-ZDR CLI | `opencode/nemotron-3.5-super-vl-free` | **Never use on private/client IP** (training/logging policies apply) |

---

## 6. CUJ Boolean Evaluation (`agent-eval`) Notes

When evaluating agents, subagents, or prompt changes in PT (Critical User Journeys / `agent-eval`), **avoid fuzzy 1–10 Likert scales**—which drift across judges and hide regressions behind averages. Instead, score every CUJ run with **strict boolean pass/fail assertions** (`true` / `false`):

1. **Contract Pass:** Did the output satisfy the exact schema/JSON/test contract without hallucinated fields? (`true`/`false`)
2. **Governance Pass:** Are `[WHY]` docblocks present, zero magic hex codes used, and zero scratch files leaked outside `workspace/`? (`true`/`false`)
3. **Simplicity Pass:** Does the diff avoid `"Too-Clever"` over-abstractions or unrequested refactors? (`true`/`false`)
4. **Budget Pass:** Did the run stay within latency/token limits without triggering a 2-strike loop? (`true`/`false`)

A CUJ succeeds **only if all boolean gates evaluate `true`**. Keep deterministic harnesses in `tests/` or `workspace/tmp/` so model swaps (e.g., Hydrogen `medium` vs OpenCode ZDR) are validated empirically rather than guessed.
