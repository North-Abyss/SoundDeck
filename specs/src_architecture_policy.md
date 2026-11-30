# Task Specification: Universal Source Code Architecture & Governance Policy

> Target Length: <80 lines. Contract-first specification for src/ architectural scaffolding and governance.

---

## 1. Scope & Boundaries
- **Target Files:**
  - `specs/src_architecture_policy.md` (this spec)
  - `src/ARCHITECTURE.md`
  - `src/frontend/.gitkeep`
  - `src/backend/.gitkeep`
  - `src/database/.gitkeep`
  - `src/integrations/.gitkeep`
  - `src/shared/.gitkeep`
  - `src/themes/.gitkeep`
  - `docs/architecture/codebase_architecture_policy.md`
  - `agent-memory.md` (update Section 3 & 4)
  - `log.md` (session record)
- **Untouched Files:**
  - `run.sh`, `git-sync.sh`, `update-template.sh`, existing `.agents/skills/*`

---

## 2. Architecture Contracts & Directory Mapping

| Directory | Layer / Purpose | Inbound Rules | Outbound Rules |
|---|---|---|---|
| `src/frontend/` | UI, Views, Components | Reads `src/themes/`, `src/shared/` | NEVER imports `src/backend/` or `src/database/` |
| `src/backend/` | API, Services, Controllers | Reads `src/database/`, `src/integrations/`, `src/shared/` | NEVER imports `src/frontend/` |
| `src/database/` | Schemas, Repositories, Migrations | Reads `src/shared/` | NEVER imports presentation or external services |
| `src/integrations/`| External 3rd Party Adapters (ACL) | Exposes clean domain interfaces | Strictly isolates external SDKs/APIs |
| `src/shared/` | Types, Contracts, Pure Helpers | Stateless & universal | ZERO dependencies on runtime DB or DOM |
| `src/themes/` | Global Theme Tokens & Styles | Variables, scales, tokens | Pure design system variables |

---

## 3. Deterministic Test Assertions
1. `Assert Directory Scaffolding`: All 6 `src/` architectural subdirectories exist with valid `.gitkeep` markers.
2. `Assert Architecture Guides`: Both `src/ARCHITECTURE.md` and `docs/architecture/codebase_architecture_policy.md` contain concrete separation rules and Mermaid boundary diagrams.
3. `Assert Agent Memory Governance`: `agent-memory.md` Section 3 reflects the granular sub-path directory mapping from terminal reference.
4. `Assert Validation Runner`: `./run.sh --test` and `./run.sh --build` exit with code 0.

---

## 4. Verification Commands
```bash
./run.sh --test
./run.sh --build
git status
```
