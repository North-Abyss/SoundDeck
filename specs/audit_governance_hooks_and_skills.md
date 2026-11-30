# Task Specification: Audit Governance, Antigravity Hooks & Advanced Skills

> Target Length: <100 lines. Focus on types, interfaces, and test assertions.

---

## 1. Scope & Boundaries
- **Target Files:**
  - `specs/audit_governance_hooks_and_skills.md`
  - `.gitignore` (add `workspace/audit/` tracking)
  - `workspace/audit/.gitkeep` (NEW)
  - `workspace/README.md`
  - `.agents/skills/browser-testing/SKILL.md`
  - `.agents/skills/mcp-tooling/SKILL.md`
  - `.agents/skills/db-migrator/SKILL.md` (NEW)
  - `.agents/skills/security-auditor/SKILL.md` (NEW)
  - `scripts/dev/hook_safety_gate.py` (NEW)
  - `.agents/hooks.json` (NEW)
  - `config/mcp/mcp_config.template.json`
  - `scripts/dev/setup_mcp.sh`
  - `run.sh`
  - `scripts/dev/verify_template.mjs`
  - `update-template.sh`
  - `scripts/README.md`
  - `AGENTS.md`
  - `agent-memory.md`
  - `log.md`
  - `tests/unit/test_hook_safety_gate.py` (NEW)
- **Untouched Files:**
  - `src/themes/presets/*`, `src/themes/showcase.html`

---

## 2. Interface Contracts

### Safety Gate Hook Contract (`scripts/dev/hook_safety_gate.py`)
- **Input:** JSON payload on `stdin` containing `toolCall.name` and `toolCall.args.CommandLine`.
- **Output:** JSON object on `stdout`:
  - `{"decision": "ask", "reason": "..."}` if command matches destructive patterns:
    `git reset --hard`, `git clean`, `rm -rf`, `DROP DATABASE`, `push.*--force`.
  - `{"decision": "allow"}` for non-destructive commands.
- **Exit Code:** Always 0 (protocol requirement).

### Antigravity Hooks Spec (`.agents/hooks.json`)
- Declares `safety-gate` with `PreToolUse` hook running `python3 scripts/dev/hook_safety_gate.py`.

### Runner Clean Mode (`run.sh --clean`)
- Frees dev ports (3000, 5173, 8080, 8091).
- Purges non-gitkeep files in `workspace/audit/` and `workspace/tmp/`.

---

## 3. Test Assertions (Deterministic Criteria)
1. `Assert 1 (Safety Gate Blocks Destructive)`:
   - `git reset --hard HEAD~1` returns `{"decision": "ask"}`.
   - `rm -rf src/` returns `{"decision": "ask"}`.
   - `git push origin main --force` returns `{"decision": "ask"}`.
2. `Assert 2 (Safety Gate Allows Safe)`:
   - `npm test` returns `{"decision": "allow"}`.
   - `git status` returns `{"decision": "allow"}`.
   - `python3 scripts/dev/verify_code_rules.py` returns `{"decision": "allow"}`.
3. `Assert 3 (Template Integrity Audit)`:
   - `verify_template.mjs` verifies all 10 canonical skills, `.agents/hooks.json`, and `workspace/audit/`.
4. `Assert 4 (Runner Clean)`:
   - `./run.sh --clean` succeeds and preserves `.gitkeep` files.

---

## 4. Verification Commands
```bash
python3 -m unittest discover -s tests/unit -p "test_*.py"
node --test tests/unit/*.test.mjs
node scripts/dev/verify_template.mjs
python3 scripts/dev/verify_code_rules.py --src src/
./run.sh --clean
./run.sh --test
./run.sh --audit
```
