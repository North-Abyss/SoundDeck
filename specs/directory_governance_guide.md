# Spec: Directory Governance & Workspace Scratchpad Guide

## 1. Scope & Boundaries
- Target Files:
  - `specs/directory_governance_guide.md`
  - `workspace/README.md`
  - `docs/guides/directory_governance_guide.md`
  - `.gitignore` (safely preserve workspace directory scaffold & README while ignoring contents)
  - `init.sh` (scaffold workspace directories on initialization)
  - `agent-memory.md` (cross-link Section 3 to guide)
  - `README.md` (cross-link Section 📁 Repository Structure)
  - `log.md` (session record)
- Untouched Files:
  - `src/*`, `config/*`, `tests/*`, `run.sh`, `git-sync.sh`

## 2. Interface & Governance Contracts
- `workspace/` Structure:
  - `workspace/tmp/`: Scratch scripts, temporary test outputs, raw logs.
  - `workspace/repos/`: Cloned reference git repositories (never tracked).
  - `workspace/docs/`: Local uncommitted research, offline documentation, PDFs.
  - `workspace/archive/`: Deprecated code snippets, discarded experiments.
- Git Ignore Policy:
  - Ignore all files inside `workspace/*`.
  - Preserve `workspace/README.md` and `.gitkeep` files in `archive`, `docs`, `repos`, `tmp`.
- Master Guide (`docs/guides/directory_governance_guide.md`):
  - Exhaustive directory matrix for every folder and sub-folder across the template.
  - Clear "Put Here" vs "Never Put Here" rules for developers and AI agents.

## 3. Deterministic Test Assertions
1. `Assert Workspace Scaffold & README`: `workspace/README.md` and all 4 subdirectories (`archive`, `docs`, `repos`, `tmp`) exist.
2. `Assert Git Ignore Rules`: `git check-ignore workspace/tmp/test.py` exits 0 (ignored); `git check-ignore workspace/README.md` exits 1 (tracked).
3. `Assert Master Guide`: `docs/guides/directory_governance_guide.md` documents all top-level and subcategory directories.
4. `Assert Validation Runner`: `./run.sh --test` and `./run.sh --build` exit with code 0.

## 4. Verification Commands
```bash
./run.sh --test && ./run.sh --build
git check-ignore -v workspace/tmp/dummy.py
git status
```
