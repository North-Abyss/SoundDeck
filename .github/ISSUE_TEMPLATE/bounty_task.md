---
name: Bounty / Tracked Team Task
about: Create a severity-graded, point-tracked issue or bounty ticket
title: "[TASK] "
labels: bounty, status:bounty-open, pts:25, sev:normal
assignees: ''
---

## Ticket Metadata
- **Bug Level (Pick 1 label):** `sev:blocker` (S0 App won't run) · `sev:critical` (S1 Core/Security) · `sev:high` (S2 Broken flow) · `sev:normal` (S3 Standard bug) · `sev:minor` (S4 Small fix) · `sev:polish` (S5 UI tweak e.g. circle→square)
- **Points / Bounty:** `pts:10` / `pts:25` / `pts:50` / `pts:100` (optional reward tier: `bounty:small|medium|large`)
- **Role Owner:** `role:frontend` / `role:backend` / `role:devops` / `role:docs`
- **Linked Spec:** `specs/<task>.md` (if non-trivial)

## Problem & Acceptance Criteria
- [ ] **Expected Outcome:** Clear verifiable condition when this ticket is done.
- [ ] **Test Case Added:** Failing test reproduces the bug or asserts the contract.
- [ ] **Verification:** Passes scoped `./run.sh --test --only <file> --quiet` and `./run.sh --audit`.

## Accountability Note
- Claim with `./team.sh issue claim <id>` (creates branch linked to this ticket).
- PR **must** include `Closes #<id>` and is merged atomically via `--squash --delete-branch`.
- If a fix causes a repeat failure, reopen via `./team.sh issue reopen <id> --blame @handle` to log rework metrics on the team roster.
