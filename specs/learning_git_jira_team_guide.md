# Spec: Git, PR, Jira, Team Playbook & Learning Guide

> Target Length: <60 lines. Contract for beginner-friendly onboarding guide.

## 1. Scope & Target Files
- `docs/guides/LEARNING_GIT_JIRA_AND_TEAM.md` (NEW)
- `docs/guides/TEAM_WORKFLOW.md` (link added)
- `README.md` (link added)
- `scripts/dev/verify_template.py` & `update-template.sh` (register canonical guide)
- `tests/unit/test_team_cli.py` (test presence & core sections)

## 2. Content Contract
- Explains Git/PR/Jira/Severity/Sprint concepts via standard IT engineering analogies (live production blueprint vs isolated workspace, Kanban cards, release gatekeeper).
- Covers Atlassian Jira hierarchy (`Epic`, `Story`, `Task`, `Subtask`), workflow columns (`To Do -> In Progress -> In Review -> Done`), and **Severity vs Priority**.
- Provides a step-by-step multi-dev team workflow (Day-0 setup -> Ticket claim -> Branch/Worktree -> TDD -> PR & Review -> Squash Merge -> Rework).
- Provides a 4-week personal learning roadmap with safe hands-on drills + documentation ownership table.

## 3. Verification
```bash
./run.sh --test --only tests/unit/test_team_cli.py --quiet
./run.sh --audit
```
