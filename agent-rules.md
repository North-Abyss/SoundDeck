# Extended Engineering Standards — SoundDeck

> **Canonical Operating Contract:** [AGENTS.md](AGENTS.md) (rules, safety, workflow, & authorship protocol)
> **Architecture:** [agent-memory.md](agent-memory.md) | [src/ARCHITECTURE.md](src/ARCHITECTURE.md)

This manual defines the **engineering & documentation conventions** enforced across C11 source code, web docs, and automation scripts. Operational rules (TDD, Quota Circuit Breaker, Git Sync, Destructive Gate) live in [AGENTS.md](AGENTS.md).

---

## 1. Global Theme Architecture (Zero Magic Values)

- Every color, font size, border radius, and spacing metric in UI code must reference tokens declared in `src/themes/` (`src/themes/tokens/gtk_semantic.css` for GTK3, or CSS custom properties in `docs/site/styles.css`).
- **Zero Tolerance:** Inline hex codes (`#1a2b3c`) or hardcoded pixel margins inside C/UI logic are strictly forbidden.
- Follow the 3-Tier Design Token System: **Primitive → Semantic → Component**.

---

## 2. Script Anything Repetitive (5-Point Convention)

- Place reusable automation helpers in `scripts/dev/`, `scripts/deployment/`, or `packaging/linux/`.
- Every script must satisfy:
  1. Clear header comment detailing purpose, `[WHAT]`/`[WHY]`, and usage example.
  2. Idempotent execution where possible (and `--dry-run` support for system installers/deployers).
  3. Support `-h` / `--help` showing usage.
  4. Executable permissions (`chmod +x`).
  5. Registered in [scripts/README.md](scripts/README.md) and referenced in [log.md](log.md).

---

## 3. Function & Provider Documentation ("What & Why")

- **Every Exported Symbol:** Must include a structured docblock documenting:
  - **WHAT:** 1-sentence plain-English summary of what the code executes.
  - **WHY:** Architectural context, business rule, or edge-case justification (`@remarks` for TS/JS/C headers, `[WHY]` for Python/Dart/Go/Bash).
  - **Contract:** `@param` / `Args`, `@returns` / `Returns`, `@throws` / `Raises`.
- **Module Provider Manifest:** Every service provider, store, or PipeWire ACL adapter header should document purpose, rationale, exports, and dependencies.
- **No Phantom / Orphan Comments:** Never add exported utilities without What & Why docblocks, and keep docblocks synced with refactors.

---

## 4. Deployment & Packaging Hygiene

- **No On-Server Compilation:** Production hosts must never run heavy compilers; package `.deb`, `.rpm`, and `.tar.gz` via CMake/CPack locally or in GitHub Actions CI.
- **Lean `gh-pages` Isolation:** The `gh-pages` branch must contain ONLY static web assets (`index.html`, `styles.css`, `app.js`, `assets/`, `.nojekyll`) and `install.sh` — never C source, `build/`, or binary packages.
- **Packaging Isolation:** Keep `packaging/linux/` and `packaging/desktop/` decoupled from `src/frontend/` and `src/backend/`.
- **Environment Isolation:** Secrets reside in `.env`, mirrored with placeholder keys in `config/environments/.env.example` (`verify_env.py`), never bundled into static assets or tracked files.
- **Direct SSH Prohibition:** Agents must not run `ssh`, `scp`, or direct remote server shell mutations; deploy via CI/CD (`./git-sync.sh --deploy`) or scripted atomic releases.
