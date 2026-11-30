# Team Collaboration, Severity Roster, Issue/PR CLI & Low-Token Debugging Guide

> **Upstream Master:** [North-Abyss/PT](https://github.com/North-Abyss/PT)  
> **Quick Launch:** `./team.sh` (`btop`-style TrueColor Team TUI) | `./team.sh help-guide` (Help)  
> **Beginner Playbook:** [LEARNING_GIT_JIRA_AND_TEAM.md](LEARNING_GIT_JIRA_AND_TEAM.md) (Git PRs, Jira, Code Review, Learning Roadmap & Team SOP)

This guide gives small teams (1–2 developers) and growing organizations a simple, zero-setup workflow for **roles**, **workspaces**, **6-level severity tracking**, **accountability points & rework monitoring**, **GitHub issues/PRs**, and **token-efficient AI debugging**.

---

## 1. Quick Start (`./team.sh`)

```bash
# Open the interactive btop-style Team Dashboard (Issues, Bounties, Points Graph, PRs):
./team.sh

# Print non-interactive roster leaderboard + bar graph:
./team.sh roster

# One-time setup: create 6-level severity, points, role & rework labels on GitHub:
./team.sh init-labels

# Open the Help & Workflow Glossary (`?` inside TUI):
./team.sh help-guide

# Launch optional open-source companion TUIs (if installed):
./team.sh dash   # gh-dash (PR & Issue triage dashboard)
./team.sh git    # lazygit (visual terminal Git staging, diffs, rebase & branches)
```

> **What is `lazygit`?** `lazygit` is a popular open-source terminal Git UI where you stage files/lines, view diffs, squash commits, and switch branches with single keys (`space`, `c`, `P`) instead of long git commands. Inside `./team.sh`, press **`[t]`** to switch 6 distinct `btop`-style color themes or **`[w]` / `[` / `]`** to spin the 360° HSL Color Wheel!

> [!TIP]
> Power users who already run external CLI tools can also pair `./team.sh` with [`gh-dash`](https://github.com/dlvhdr/gh-dash) for multi-repo PR triage and `lazygit` for local git rebasing. `./team.sh` works immediately out of the box with zero extra dependencies (`bash` + `python3` stdlib + `gh`).

---

## 2. Team Roles & `.github/CODEOWNERS`

Copy [.github/CODEOWNERS.template](../../.github/CODEOWNERS.template) to `.github/CODEOWNERS` and assign `@handles` (or GitHub Teams) so Pull Requests automatically request review from the right domain owner:

| Role | Scope | Owned Paths |
|---|---|---|
| **Lead / Maintainer** | Architecture, merges, governance, releases | `AGENTS.md`, `.agents/`, `.github/`, fallback `*` |
| **Frontend / UI** | UI components, state, tokens, visual QA | `src/frontend/`, `src/themes/` |
| **Backend / Data** | APIs, schemas, migrations, 3rd-party ACLs | `src/backend/`, `src/database/`, `src/integrations/`, `src/shared/` |
| **DevOps / QA** | CI/CD workflows, Docker, desktop builds, scripts | `config/`, `scripts/`, `packaging/` |
| **Docs / Contributor** | Guides, specs, bounded bounty issues | `docs/`, claimed issue branches |

Enable **Require review from Code Owners** in GitHub Repository Rulesets on `main` to enforce clean reviews as the team grows.

---

## 3. 6-Level Severity Spectrum & Roster Accountability ("Who Did What & Rework")

Even in a 1–2 person team, tracking **severity**, **points**, **timestamps**, and **reopened regressions** builds discipline and shows objectively who shipped critical fixes vs. who introduced repeat bugs:

| Code | Label | Meaning | Suggested Points | Enterprise / IT Equivalent |
|---|---|---|---|---|
| **S0** | `sev:blocker` | **Blocker:** App cannot boot or run at all | `pts:100` | P0 / Sev-0 Outage |
| **S1** | `sev:critical` | **Critical:** Core break, data loss, or security flaw | `pts:50–100` | P1 / Sev-1 Incident |
| **S2** | `sev:high` | **High:** Primary feature broken / major blocker | `pts:50` | P2 / High-Priority Bug |
| **S3** | `sev:normal` | **Normal:** Standard everyday bug | `pts:25` | P3 / Standard Jira Ticket |
| **S4** | `sev:minor` | **Minor:** Small edge case or minor defect | `pts:10` | P4 / Minor Bug |
| **S5** | `sev:polish` | **Polish:** Tiny UI tweak (e.g. circle → square) | `pts:10` | P5 / Cosmetic UI Polish |

### Rework / "Messed Up Again" Tracking
- If a closed ticket breaks again, reopen it with:
  ```bash
  ./team.sh issue reopen 42 --blame @dev-handle --reason "Regression on checkout edge case"
  ```
- This applies `regression` + `status:reopened` + `rework:<handle>`.
- The **Contributor Roster** (`./team.sh roster`) deducts a **50% rework penalty** from net points and displays the `Reopen` count right beside `Pts` and `Sev(C/H)` solved.

---

## 4. Simple 1-Command Issue, Bounty & PR Playbook

1. **Create an issue / bounty ticket:**
   ```bash
   ./team.sh issue open --title "Fix startup config fail" --sev blocker --pts 100 --role backend --bounty
   # Or run interactively with no flags:
   ./team.sh issue open
   ```
2. **Claim an issue & start an isolated branch (or worktree):**
   ```bash
   ./team.sh issue claim 42              # Assigns @me, marks claimed, checks out linked branch
   ./team.sh issue claim 42 --worktree   # Creates isolated workspace/repos/wt-42 for parallel work
   ```
3. **Open a Pull Request when verified:**
   ```bash
   ./team.sh pr open --issue 42          # Runs ./run.sh --audit, injects 'Closes #42', opens PR
   ```
4. **Atomic Merge (Default: Squash & Delete Branch) or Close:**
   ```bash
   ./team.sh pr merge 19                 # Runs 'gh pr merge 19 --squash --delete-branch'
   ./team.sh pr merge 19 --merge         # Override to preserve multi-commit history if needed
   ./team.sh pr close 19 --comment "Superseded by #20"
   ```
   > **Why `--squash --delete-branch` by default?** Each PR becomes 1 atomic commit on `main`, making team rollbacks (`git revert <sha>`) trivial and preventing stale branches. You can also copy [config/ci/bounty-pr-sync.yml](../../config/ci/bounty-pr-sync.yml) to `.github/workflows/` so Web UI merges auto-transition `status:bounty-paid` and `regression` labels.

---

## 5. Multi-Developer Workspace Rules

- **Per-Developer Scratch Folder:** Put personal debug scripts in `workspace/tmp/<your-handle>/`.
- **Parallel Work via Worktrees:** Never let two teammates or AI subagents edit the same working tree concurrently—use `./team.sh issue claim <id> --worktree`.
- **Conflict-Free `log.md`:** Append `<10`-line entries at the bottom on task completion; keep both chronological entries if a PR merge shows a tail conflict.

---

## 6. Low-Token AI Testing & Debugging Protocol

Never let AI agents burn 50k+ tokens dumping full test runs or browser logs during bug fixes:

1. **Scope Tests While Fixing:** Run only the relevant file silently:
   ```bash
   ./run.sh --test --only tests/unit/test_team_cli.py --quiet -x
   ```
2. **Read Error Slices, Never Re-Run Blindly:** Failures write full traces to `workspace/tmp/last_test_failure.log` and show only the last 35 lines. Grep specific failures (`rg -n "FAIL|Error" workspace/tmp/last_test_failure.log`).
3. **Slim Browser Checks:** `./scripts/dev/verify_web.sh <url>` stores screenshots and full console traces inside `workspace/audit/` and prints only the top 5 unique errors.
4. **Obey Two-Strike Circuit Breaker:** After 2 failed attempts on the same error, emit a Stuck Brief and use `/compact` or a fresh thread before continuing.
5. **Final Gate Once:** Run `./run.sh --test && ./run.sh --build && ./run.sh --audit` once after all fixes are done.
