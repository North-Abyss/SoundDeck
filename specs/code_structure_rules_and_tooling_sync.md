# Task Specification: Code Structure Rules & Template Sync

> Target Length: <100 lines. Focus on types, interfaces, and test assertions.

---

## 1. Scope & Boundaries
- **Target Files:**
  - `specs/code_structure_rules_and_tooling_sync.md`
  - `tests/unit/test_verify_code_rules.py`
  - `tests/unit/test_verify_template.test.mjs`
  - `AGENTS.md` (and symlinks `CLAUDE.md`, `GEMINI.md`)
  - `src/ARCHITECTURE.md`
  - `agent-rules.md` (NEW)
  - `.agents/skills/doc-governance/SKILL.md` (NEW)
  - `scripts/README.md` (NEW)
  - `scripts/dev/verify_template.mjs` (NEW)
  - `scripts/dev/verify_code_rules.py` (NEW)
  - `run.sh`
  - `git-sync.sh`
  - `update-template.sh`
  - `.agents/skills/code-review/SKILL.md`
  - `agent-memory.md`
  - `log.md`
- **Untouched Files:**
  - `src/themes/presets/*`, `src/themes/showcase.html`
  - Config files not part of managed assets

---

## 2. Interface Contracts

### Code Rules Auditor Contract (`verify_code_rules.py`)
- **CLI Flags:** `--src <dir>` (default: `src/`), `--strict` (exit 1 on warnings), `-h/--help`.
- **Soft Rule (Option A):** In default non-strict mode, returns exit code 0 even if warnings are found. In `--strict` mode, returns 1 if missing docblocks or missing `@remarks` / `[WHY]` are detected.
- **Scan Rules:**
  - Functions/classes in `.js`, `.ts`, `.jsx`, `.tsx`, `.py`, `.dart`:
    - Checks for docblock presence (JSDoc `/** ... */`, Python `"""..."""`, Dart `///`).
    - Checks for rationale presence (`@remarks` for TS/JS, `[WHY]` or `WHY` for Python/Dart).
  - Flags raw hex colors (`#[0-9a-fA-F]{3,8}`) in non-token source files.
  - Flags raw magic numbers in non-constants source files.

### Template Governance Contract (`verify_template.mjs`)
- **CLI Flags:** `-h/--help`.
- **Checks:**
  - Required directories: `src/frontend`, `src/backend`, `src/database`, `src/integrations`, `src/shared`, `src/themes`, `scripts/dev`, `scripts/deployment`, `tests/unit`, `tests/e2e`, `.agents/skills`.
  - Canonical files: `AGENTS.md`, `run.sh`, `git-sync.sh`, `agent-memory.md`, `log.md`.
  - Validates all 8 skills in `.agents/skills/` have valid `SKILL.md` with `name:` and `description:`.
  - Exit code: 0 on success, 1 on missing directory/file/skill.

### Runner Upgrades (`run.sh`)
- `--audit`: Runs `verify_template.mjs` and `verify_code_rules.py` with graceful skip if runtimes are absent.
- `--clean`: Frees stale dev ports (3000, 5173, 8080, 8091).
- `--test`: Runs Python/Node tests if discovered in `tests/`.

---

## 3. Test Assertions (Deterministic Criteria)
1. `Assert 1 (Docblock Auditor)`:
   - Valid TS function with `@remarks` passes audit without warnings.
   - Function missing docblock or missing rationale emits warning (and causes exit code 1 in `--strict` mode).
2. `Assert 2 (Theme & Magic Value Auditor)`:
   - File with hardcoded hex outside `tokens/` emits warning.
3. `Assert 3 (Template Governance)`:
   - Missing required directory or missing `SKILL.md` causes `verify_template.mjs` to exit with code 1.
   - When all required directories, files, and 8 skills exist, exits with code 0.
4. `Assert 4 (Runner & CLI Flags)`:
   - `./run.sh --audit` exits with code 0.
   - `./run.sh --clean` executes without crashing.
   - `./git-sync.sh --help` shows `--skip-ci` and `--watch`.

---

## 4. Verification Commands
```bash
./run.sh --test
./run.sh --audit
./run.sh --build
node scripts/dev/verify_template.mjs
python3 scripts/dev/verify_code_rules.py --src src/
```
