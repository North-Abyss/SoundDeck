# Extended Engineering Standards — {{PROJECT_NAME}}

> **Canonical Operating Contract:** [AGENTS.md](AGENTS.md) (rules, safety, workflow, & authorship protocol)
> **Architecture:** [agent-memory.md](agent-memory.md) | [src/ARCHITECTURE.md](src/ARCHITECTURE.md)

This manual defines the **engineering & documentation conventions** enforced across source code and automation scripts. Operational rules (TDD, Quota Circuit Breaker, Git Sync, Destructive Gate) live in [AGENTS.md](AGENTS.md).

---

## 1. Global Theme Architecture (Zero Magic Values)
- Every color, font size, border radius, and spacing metric in UI code must reference tokens declared in `src/themes/`.
- **Zero Tolerance:** Inline hex codes (`#1a2b3c`) or hardcoded pixel spacing (`margin: 17px`) are strictly forbidden.
- Follow the 3-Tier Design Token System: **Primitive → Semantic → Component**.

---

## 2. Script Anything Repetitive (5-Point Convention)
- If you execute a multi-step command sequence more than once, place a helper in `scripts/dev/` or `scripts/deployment/`.
- Every script must satisfy:
  1. Clear header comment detailing purpose and usage example.
  2. Idempotent execution where possible.
  3. Support `-h` / `--help` showing usage.
  4. Executable permissions (`chmod +x`).
  5. Registered in [scripts/README.md](scripts/README.md) and referenced in [log.md](log.md).

---

## 3. Function & Provider Documentation ("What & Why")
- **Every Exported Symbol:** Must include a structured docblock documenting:
  - **WHAT:** 1-sentence plain-English summary of what the code executes.
  - **WHY:** Architectural context, business rule, or edge-case justification (`@remarks` for TS/JS, `[WHY]` for Python/Dart/Go).
  - **Contract:** `@param` / `Args`, `@returns` / `Returns`, `@throws` / `Raises`, `@example`.
- **Module Provider Manifest:** Every service provider, store, repository, or adapter must include a provider header:
  - `MODULE PROVIDER: <Name>`
  - `[PURPOSE]`, `[WHY THIS EXISTS]`, `[EXPORTS]`, `[DEPENDENCIES]`
  - Optional `[AI CONSTRAINTS]` block for high-risk modules.
- **No Phantom / Orphan Comments:** Never add exported utilities without What & Why docblocks, and keep docblocks synced with refactors.

---

## 4. Deployment & Packaging Hygiene
- **No On-Server Compilation:** Production hosts must never run heavy compilers or package managers (`npm install`, `cargo build`, `webpack`). Offload builds locally or in CI.
- **Atomic Symlink Deployments:** VPS updates must use timestamped releases (`releases/<timestamp>`) and atomic symlinks (`current -> releases/<timestamp>`).
- **Packaging Isolation:** Desktop packaging harnesses (Tauri v2) belong strictly in `packaging/desktop/` and must never cross-contaminate `src/frontend` or `src/backend`.
- **Environment Isolation:** Secrets reside in `.env` (`shared/.env` on hosts), mirrored with placeholder keys in `config/environments/.env.example` (`verify_env.py`), never bundled into static assets or tracked files.
- **Direct SSH Prohibition:** Agents must not run `ssh`, `scp`, or direct remote server shell mutations; deploy via CI/CD (`./git-sync.sh --deploy`) or scripted atomic releases.
