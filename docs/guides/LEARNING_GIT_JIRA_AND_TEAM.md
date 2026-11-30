# Git, Pull Requests, Jira & Software Team Handbook

> **Target Audience:** Solo developers moving into team environments, interns, junior engineers, and scaling teams.  
> **Companion CLI Guide:** [TEAM_WORKFLOW.md](TEAM_WORKFLOW.md) │ **Interactive Dashboard:** `./team.sh`

Software engineering teams rely on structured workflows (**Jira tickets, Git branches, Pull Requests, Code Reviews, CI checks, and Release merges**) so multiple engineers can ship changes simultaneously without breaking production or overwriting each other's work.

---

## 1. Core Concepts Explained Clearly (Standard IT Mental Model)

Think of your codebase like a live production building and your team as engineers working on blueprints before modifying live systems:

| Term | Real Tool / File | Plain-English Meaning | Why Teams Use It |
|---|---|---|---|
| **`main` branch** | Protected Git `main` | **Live Production Blueprint** | Always kept tested and deployable. Nobody commits untested experiments directly here. |
| **Feature Branch** | `feat/12-auth-guard` (`git checkout -b`) | **Isolated Working Copy** | Your dedicated workspace for one ticket. Bugs here stay isolated until tested and reviewed. |
| **Git Worktree** | `./team.sh issue claim 12 --worktree` | **Parallel Checked-Out Folder** | Lets two tasks (or parallel AI agents) run side-by-side without switching branches in the same folder. |
| **Git Commit** | `git commit -m "..."` | **Versioned Save Point** | Records a logical unit of change (`feat:`, `fix:`, `test:`) so you can inspect history or revert safely. |
| **Issue / Jira Ticket** | Jira Issue or `./team.sh issue open` | **Tracked Work Order** | Defines *what needs doing, why, bug severity (`Blocker`..`Polish`), acceptance criteria, and owner*. |
| **Pull Request (PR)** | GitHub PR (`./team.sh pr open`) | **Peer Review & Integration Gate** | Formal request to merge your branch into `main` after CI checks pass and code owners approve. |
| **CI Pipeline** | GitHub Actions / `./run.sh --test --audit` | **Automated Quality Inspector** | Runs unit tests, linters, and architecture rules automatically on every PR before humans review it. |
| **Squash Merge** | `./team.sh pr merge` (`--squash`) | **Clean Single-Commit Merge** | Combines noisy WIP commits into **one atomic commit** on `main` linked cleanly to `#issue`. |
| **Merge Conflict** | Git Conflict Marker | **Concurrent Edit Collision** | Happens when two teammates modify the same lines. Resolved locally by combining both edits and re-testing. |
| **Reopen / Regression** | `./team.sh issue reopen <id>` | **Escaped Defect / Rework** | Tracks fixes that broke again after release, surfacing fragile areas and rework metrics on the roster. |
| **Documentation** | `README.md`, `agent-memory.md`, Docblocks | **Operational Runbook** | Preserves architectural intent ("What & Why") so new hires and AI agents don't repeat mistakes. |

---

## 2. How Jira & Issue Trackers Organize Work

Modern issue trackers (**Jira, Linear, GitHub Projects**) break large software initiatives into a clean 4-tier hierarchy (like building a product release):

```mermaid
flowchart TD
    Epic["EPIC: Multi-Tenant Billing System\n(Multi-sprint phase across 2–6 weeks)"] --> Story["STORY: User downloads monthly PDF invoice\n(Deliverable user feature in 1 sprint)"]
    Epic --> Task["TASK: Provision S3 bucket & CI test secrets\n(Technical / infrastructure chore)"]
    Story --> Sub1["SUBTASK: Define Invoice DTO contract"]
    Story --> Sub2["SUBTASK: Implement PDF generator service"]
    Story --> Sub3["SUBTASK: Add unit + regression tests"]
```

### Standard Kanban / Scrum Board Columns
Every ticket moves left → right across 4 clear workflow states:
1. **To Do (Backlog / Open):** Triaged and ready to pick up (`status:bounty-open`).
2. **In Progress (Claimed):** Assigned to an engineer with an active branch (`status:bounty-claimed`). *Best practice: limit active work-in-progress to 1–2 tickets per person.*
3. **In Review / QA (`PR Opened`):** Implementation and tests pass; awaiting peer/CODEOWNERS approval (`status:bounty-review`).
4. **Done (`Merged & Verified`):** Squashed cleanly into `main`, branch deleted, deployed (`status:bounty-paid`).

### Severity vs Priority (Standard IT Triage Matrix)
- **Severity** = *Technical impact on the system* (set by Engineering/QA; 6 plain-English levels in PT):
  - `S0 Blocker` (`sev:blocker`): Application fails to start/boot at all (Sev-0 Outage).
  - `S1 Critical` (`sev:critical`): Core workflow failure, security flaw, or data loss risk (Sev-1).
  - `S2 High` (`sev:high`): Primary feature broken without workaround (Sev-2).
  - `S3 Normal` (`sev:normal`): Standard functional defect (Sev-3).
  - `S4 Minor` (`sev:minor`): Edge-case or low-impact defect (Sev-4).
  - `S5 Polish` (`sev:polish`): Minor UI alignment/copy tweak (e.g. button radius or typo) (Sev-5).
- **Priority** = *Business urgency / release deadline* (`P0` drop-everything vs backlog). Example: a misspelling on the company landing page before a launch has **`S5 Polish` severity** but **`P0` business priority**.

---

## 3. How Git Pull Requests (PRs) & Code Reviews Work

### End-to-End PR Lifecycle
```mermaid
flowchart LR
    Ticket["1. Claim Ticket #42\n(./team.sh issue claim 42)"] --> Code["2. Branch + TDD Fix\n(Test First -> Minimal Code)"]
    Code --> Check["3. Automated Checks\n(./run.sh --test --audit)"]
    Check --> PR["4. Open Focused PR (<400 LOC)\n(./team.sh pr open --issue 42)"]
    PR --> Review["5. CODEOWNERS Review\n(Logic, Security, Tests)"]
    Review --> Merge["6. Atomic Squash Merge\n(./team.sh pr merge -> main)"]
```

### Code Review Guidelines (Author & Reviewer)
- **As the Author:**
  1. Keep PRs focused and small (**under ~400 lines changed**); separate refactors from feature PRs.
  2. Fill out the PR template clearly: *What changed, Why, How tested*, and `Closes #<id>`.
  3. **Self-review your GitHub diff first** ("Files changed") to remove debug prints, dead comments, or unintended file edits.
- **As a Reviewer (Including Junior Engineers):**
  1. Read the linked ticket first to understand the requirement before judging implementation details.
  2. Review in priority order: **(1) Correctness & Edge Cases** → **(2) Tests & Security** → **(3) Naming/Style** (prefix minor suggestions with `Nit:`).
  3. Ask constructive questions (*"What happens if this API returns empty?"*) rather than issuing blunt commands.

---

## 4. Step-by-Step Team Playbook (Day 0 Setup to Production)

### Phase A: Repository & Governance Setup (Team Lead — Once Per Project)
1. Bootstrap PT structure & git hooks (`./init.sh`), then copy `.github/CODEOWNERS.template` → `.github/CODEOWNERS` assigning domain reviewers.
2. Initialize repository labels (`./team.sh init-labels`) and enable [config/ci/bounty-pr-sync.yml](../../config/ci/bounty-pr-sync.yml) inside `.github/workflows/`.
3. Enable GitHub Branch Rulesets on `main`: **Require PR before merging**, **Require status checks to pass**, **Require Code Owner review**.

### Phase B: Daily Engineer Workflow (Every Ticket)
1. **Pull latest `main`:** `git checkout main && git pull --rebase origin main`.
2. **Claim a ticket:** Open `./team.sh` to view priorities, then run `./team.sh issue claim <id>` (add `--worktree` when running concurrent branches or parallel AI subagents).
3. **Read project context:** `AGENTS.md` → `agent-memory.md` → `log.md` → active `specs/`.
4. **Execute TDD + Low-Token Debug Loop:**
   - Draft a compact `<80`-line spec in `specs/<task>.md` for non-trivial changes.
   - Write a failing test first in `tests/unit/`, confirm **Red ❌** with `./run.sh --test --only tests/unit/test_x.py --quiet -x`.
   - Implement clean modular code matching `src/ARCHITECTURE.md` layers + What/Why docblocks, verify **Green ✅**.
5. **Run Full Gate Once:**
   - `./run.sh --test && ./run.sh --build && ./run.sh --audit`.
   - Append a concise `<10`-line session note to `log.md`.
6. **Open & Merge PR:**
   - Run `./team.sh pr open --issue <id>`.
   - After CI passes and reviewers approve, merge atomically via `./team.sh pr merge` (`--squash --delete-branch`).
7. **Track Regressions Honestly:** If a merged fix fails in QA/production, reopen with `./team.sh issue reopen <id> --blame @handle` so the team roster tracks escaped defects transparently.

---

## 5. Documentation Rules: Where Each Update Belongs

| Change Made | Update Target | Team Rule |
|---|---|---|
| New/changed exported function, class, or complex logic | **Inline Docblock (`@remarks` / `[WHY]`)** | Update docblocks in the **same PR** (zero stale orphan comments). |
| Architecture decision, dependency, or DB trade-off | **[agent-memory.md](../../agent-memory.md) (ADR section)** | Record **Decision + Context + Trade-offs** concisely. |
| Session completion summary | **[log.md](../../log.md)** | Append **<10 lines** at bottom; archive old quarters to `docs/archive/`. |
| Multi-file feature or bug contract | **`specs/<task>.md`** | Write **before coding** (<100 lines: scope, interfaces, assertions). |
| Setup instructions, CLI flags, or team workflow | **[README.md](../../README.md)** / **`docs/guides/`** | Verify commands work against the actual repo before committing. |
| Version bump / release milestone | **[VERSION](../../VERSION) + [CHANGELOG.md](../../CHANGELOG.md)** | Keep SemVer synchronized (`test_version_matches_changelog`). |

---

## 6. 4-Week Learning Roadmap (Self-Study & Practical Drills)

- **Week 1 — Git Fundamentals & Clean History:**
  - Master `git status`, `git diff`, `git log --oneline -10`, `git switch -c`, interactive staging, and resolving simple merge conflicts.
  - Interactive sandbox: [Learn Git Branching](https://learngitbranching.js.org/).
  - **PT Drill:** Run `./team.sh --dry-run issue open --title "Fix validation check" --sev normal --pts 25` to inspect the generated `gh` commands safely.
- **Week 2 — Jira Thinking, Ticket Scoping & Triage:**
  - Read [Atlassian User Stories & Epics](https://www.atlassian.com/agile/project-management/user-stories).
  - Practice splitting an Epic into **Stories + Technical Tasks + Subtasks** using `specs/template.md`, separating **Severity** from **Priority**.
  - **PT Drill:** Launch `./team.sh`, press **`[?]`** for Help, **`[t]`** to cycle themes, and **`[w]`** to adjust the Color Wheel.
- **Week 3 — Pull Requests & Constructive Code Review:**
  - Read [GitHub Flow Official Guide](https://docs.github.com/en/get-started/using-github/github-flow).
  - Practice reviewing your own diffs on GitHub ("Files changed") and optionally try `lazygit` / `gh-dash`.
  - **PT Drill:** Open a PR with `./team.sh pr open`, verify all checks on `.github/PULL_REQUEST_TEMPLATE.md`, and practice an atomic squash merge.
- **Week 4 — Production Hygiene, Scoped Testing & Leadership:**
  - Use `./run.sh --test --only <file> --quiet -x` for low-token TDD debugging and `./run.sh --audit` for architecture & docblock checks.
  - Author one ADR in `agent-memory.md` and review a teammate's PR using `CODEOWNERS` criteria.

---

## Recommended Official References
- **GitHub Flow:** https://docs.github.com/en/get-started/using-github/github-flow
- **Learn Git Branching (Interactive):** https://learngitbranching.js.org/
- **Atlassian Agile & Jira Guides:** https://www.atlassian.com/agile
- **Conventional Commits Standard:** https://www.conventionalcommits.org/
