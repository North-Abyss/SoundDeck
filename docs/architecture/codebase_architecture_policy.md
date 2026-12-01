# Codebase Architecture & Modular Governance Policy

> **Upstream Master:** [North-Abyss/PT](https://github.com/North-Abyss/PT)
> **Reference Model:** Layered Clean Architecture & Hexagonal Ports & Adapters

This document establishes the overarching architecture policy for repositories initialized from or updated by **PT**.

---

## 1. System Philosophy: Modularity & Independence

Modern software development requires strict boundaries to allow autonomous AI agents and human engineers to collaborate without accidental regressions or circular dependencies.

```text
┌─────────────────────────────────────────────────────────────┐
│                    src/frontend/ (UI/Client)                │
└──────────────┬───────────────────────────────┬──────────────┘
               │                               │
               ▼ (Design Tokens)               ▼ (Contracts / API)
┌──────────────────────────────┐ ┌─────────────────────────────┐
│        src/themes/           │ │        src/shared/          │
│  Global Visual Variables     │ │   Types, DTOs, Pure Logic   │
└──────────────────────────────┘ └─────────────▲───────────────┘
                                               │
┌──────────────────────────────────────────────┴──────────────┐
│                    src/backend/ (Server/API)                 │
└──────────────┬───────────────────────────────┬──────────────┘
               │                               │
               ▼ (Persistence)                 ▼ (Adapters)
┌──────────────────────────────┐ ┌─────────────────────────────┐
│        src/database/         │ │     src/integrations/       │
│  Schemas, Repos, Migrations  │ │  Third-Party Vendors (ACL)  │
└──────────────────────────────┘ └─────────────────────────────┘
```

---

## 2. Directory Mapping & Boundary Contract

| Directory Path      | Architectural Layer                | Permitted References                                | Prohibited References                       |
| ------------------- | ---------------------------------- | --------------------------------------------------- | ------------------------------------------- |
| `src/frontend/`     | Presentation Layer                 | `src/themes/`, `src/shared/`                        | `src/backend/`, `src/database/`             |
| `src/backend/`      | Application & Domain Layer         | `src/database/`, `src/integrations/`, `src/shared/` | `src/frontend/`                             |
| `src/database/`     | Persistence Layer                  | `src/shared/`                                       | `src/frontend/`, `src/backend/` controllers |
| `src/integrations/` | External Gateway Adapters          | `src/shared/`                                       | `src/frontend/`                             |
| `src/shared/`       | Universal Domain Types & Utilities | None (Pure / Self-Contained)                        | Any platform runtime (`fs`, `document`)     |
| `src/themes/`       | Global Theme Tokens                | None (Pure CSS / Tokens)                            | Application state, business logic           |

---

## 3. Mandatory Architectural Policies

### Policy A: Single Responsibility & Layered Isolation

1. **Frontend Isolation:** Client components must never possess direct database handles or private credentials. All state synchronizations must pass through API contracts.
2. **Backend Modularity:** Business logic must be organized into decoupled domain services. Route controllers must only handle request validation, service delegation, and response status mapping.

### Policy B: Anti-Corruption Layer (ACL)

Third-party vendor APIs (Payment providers, ERPs, CRM systems, Auth providers) frequently change schemas or introduce breaking changes:

- Wrap all external APIs in internal adapter classes/interfaces in `src/integrations/`.
- Never expose raw third-party response objects directly to frontend clients or database models. Always map to an internal domain entity defined in `src/shared/`.

### Policy C: Global Theme Architecture (Design Tokens)

To ensure cohesive, accessible, and themeable interfaces across web, desktop, or mobile applications:

- All colors, font families, line heights, elevation shadows, and spacing increments must be defined as semantic tokens in `src/themes/`.
- Hardcoding magic values (e.g. `color: #3b82f6`, `padding: 13px`) is treated as a build violation.
- Follow the 3-Tier Design Token System documented in `src/ARCHITECTURE.md` Section 4 (Primitive → Semantic → Component).

### Policy D: Magic Numbers & Constants Consolidation

- Every hardcoded literal (numbers, strings, timeouts, limits) must be extracted into a named constant inside a domain-specific `constants/` file.
- Constants must be named by **intent** (`MAX_RETRY_ATTEMPTS`) not by **value** (`THREE`).
- Place constants close to their domain: `src/shared/constants/`, `src/backend/constants/`, `src/frontend/constants/`.
- See `src/ARCHITECTURE.md` Section 5 for full examples across TypeScript, Python, Dart, and Go.

### Policy E: Import Simplification (Barrel Files & Path Aliases)

- Use barrel/index files to flatten imports within each layer.
- Configure path aliases (`@shared/`, `@themes/`) in project config to eliminate deep relative imports.
- See `src/ARCHITECTURE.md` Section 6 for stack-specific barrel file conventions.

### Policy F: Contract-First Development (TDD)

Before writing or refactoring any code in `src/`:

1. Define the task specification in `specs/`.
2. Write unit tests in `tests/unit/` or integration tests in `tests/e2e/`.
3. Verify test failure (Red ❌).
4. Implement minimal code in `src/` to satisfy tests (Green 🟢).
5. Verify clean build (`./run.sh --build`).

### Policy G: Sandbox & Prompt-Injection Least-Privilege Boundaries

To contain prompt-injection payloads and untrusted agentic code execution:

1. **Cloud & Container Sandboxes:** Run untrusted code execution inside isolated container/VM sandboxes that explicitly block the GCP/cloud metadata server (`169.254.169.254`) and link-local ranges (`169.254.0.0/16`).
2. **Zero Host Environment Inheritance:** Never inherit host `.env` files, cloud credentials, or orchestrator API tokens into executor sandboxes; pass only explicitly scoped, non-secret inputs.
3. **Read-Only Root Filesystem & Default-Deny Egress:** Mount sandbox root filesystems read-only (`--read-only`) with bounded `tmpfs` scratch space, and enforce default-deny outbound network egress unless explicitly allowlisted.
4. **Trusted Orchestrator vs. Untrusted Executor Split:** Separate the **Trusted Orchestrator** (holding repository write authority, secrets, and user approvals) from the **Untrusted Executor** (evaluating untrusted files, external inputs, or generated code) across a strict capability boundary.

---

## 4. Cross-Project Compatibility

This architecture is stack-agnostic and applies cleanly to:

- **TypeScript / Node / React**: Vite/Next.js client in `src/frontend/`, Express/Fastify in `src/backend/`.
- **Python**: FastAPI/Django in `src/backend/`, Jinja/React in `src/frontend/`, SQLAlchemy/Alembic in `src/database/`.
- **Flutter**: Presentation widgets in `src/frontend/`, state/bloc in `src/shared/` or `src/backend/`.
- **Go / Rust**: HTTP handlers in `src/backend/`, migrations in `src/database/`.
