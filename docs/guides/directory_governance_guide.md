# 🗺️ Universal Directory Governance & Workspace Guide

> **Upstream Master:** [North-Abyss/PT](https://github.com/North-Abyss/PT)  
> **Target Audience:** Human Software Engineers & Autonomous AI Coding Agents  
> **Related Documents:** [AGENTS.md](../../AGENTS.md) │ [agent-memory.md](../../agent-memory.md) │ [src/ARCHITECTURE.md](../../src/ARCHITECTURE.md) │ [workspace/README.md](../../workspace/README.md)

---

## 1. System Philosophy: Separation of Concerns

To enable seamless collaboration between human developers and autonomous AI coding agents, a codebase must maintain razor-sharp directory boundaries. When directory responsibilities are ambiguous:
- Agents leak temporary debug scripts into tracked production source trees.
- External dependencies and private API keys get checked into version control.
- Circular references emerge between frontend presentation logic and database layers.

This guide provides an exhaustive mapping of every top-level and subcategory directory in projects bootstrapped from **PT**, establishing strict **Inbound** and **Outbound** contracts.

---

## 2. Master Repository Hierarchy

```text
├── .agents/                    # AI Agent configuration, rules & on-demand skills
│   ├── rules/                  # Persistent behavioral guidelines (project-rules.md)
│   └── skills/                 # On-demand specialized capabilities (zero token burn when idle)
├── .github/                    # CI/CD workflows, pull request & issue templates
├── config/                     # Infrastructure definitions & environment templates
│   ├── docker/                 # Container Dockerfiles and Compose manifests
│   ├── environments/           # Sanitized .env templates (.env.example)
│   └── mcp/                    # Universal Model Context Protocol (MCP) server profiles
├── docs/                       # Project documentation & institutional memory
│   ├── architecture/           # Architecture Decision Records (ADRs) & system diagrams
│   └── guides/                 # Developer onboarding runbooks, tutorials & guides
├── scripts/                    # Automation tooling & operational tasks
│   ├── dev/                    # Local development utilities (verify_web.sh, setup_mcp.sh)
│   └── deployment/             # Build packaging, containerization & release deployment
├── specs/                      # Contract-first task specifications (<100 lines)
├── src/                        # Modular application source code (Clean Architecture)
│   ├── backend/                # Server & domain services (API, routing, business logic)
│   ├── database/               # Data persistence (schemas, migrations, repositories)
│   ├── frontend/               # Client user interface (components, pages, reactive state)
│   ├── integrations/           # Third-party vendor adapters (isolated behind ACL)
│   ├── shared/                 # Universal cross-layer types, DTO contracts, pure utilities
│   └── themes/                 # 3-Tier design token system (zero magic values/inline hex)
├── tests/                      # Automated quality assurance suites
│   ├── unit/                   # Fast, isolated unit and component tests
│   └── e2e/                    # End-to-end integration and headless browser test flows
├── workspace/                  # Local developer scratchpad (STRICTLY GIT-IGNORED)
│   ├── archive/                # Discarded prototypes, old code snapshots, migration drafts
│   ├── docs/                   # Local scratch notes, offline PDFs, downloaded whitepapers
│   ├── repos/                  # Cloned third-party git repos for code inspection
│   └── tmp/                    # Disposable scratch scripts, debug logs, ad-hoc JSON dumps
├── AGENTS.md                   # Universal AI agent operating manual & safety protocol
├── agent-memory.md             # Persistent architectural context, ADR log & milestones
├── CHANGELOG.md                # Human-readable release notes and semantic versioning
├── git-sync.sh                 # Safe git commit, remote synchronization & release tagger
├── init.sh                     # Template bootstrapper & placeholder replacer
├── log.md                      # Session-by-session engineering log
├── README.md                   # Repository landing page and quickstart guide
├── run.sh                      # Universal multi-stack launcher & task runner
├── TODO.md                     # Priority backlog and roadmap tracking
└── update-template.sh          # Upstream template synchronization tool
```

---

## 3. Directory Governance Matrix

| Directory Path | Primary Purpose | What Belongs Here | What MUST NEVER Go Here |
|---|---|---|---|
| **`workspace/`** | Local developer scratchpad | Private experiments, temporary scripts, reference clones | Tracked application code, production configs |
| `workspace/tmp/` | Disposable scratch scripts | Quick Python/Node test scripts, debug logs, JSON dumps | Application features, production utilities |
| `workspace/repos/` | Cloned reference repos | Cloned open-source repos, competitor code, SDK repos | Nested git submodules, project code |
| `workspace/docs/` | Local private notes | Rough notes, downloaded PDF/HTML docs, meeting notes | Official team documentation, ADRs |
| `workspace/archive/` | Historical stash | Discarded prototypes, superseded snippets, old drafts | Active code, living documentation |
| **`src/frontend/`** | Presentation / Client UI | Components, pages, client-side routing, UI state | Direct DB queries, backend credentials |
| **`src/backend/`** | Domain & Server Layer | Controllers, domain services, middleware, API models | Client DOM logic, CSS styles |
| **`src/database/`** | Persistence Layer | DB schemas, migrations, seeders, repository interfaces | Presentation components, external vendor calls |
| **`src/integrations/`** | Third-Party Adapters (ACL) | External API clients (Stripe, Zoho, AWS), webhooks | Presentation widgets, raw DB handles |
| **`src/shared/`** | Universal Contracts | DTO interfaces, shared validators, pure constants | Runtime platform dependencies (`fs`, `window`) |
| **`src/themes/`** | Design Token System | CSS variables, typography scales, color palettes | Application state, business logic, hardcoded hex |
| **`config/docker/`** | Containerization | Dockerfiles, `compose.yml`, multi-stage build files | Secrets, `.env` files, production passwords |
| **`config/environments/`** | Environment Templates | `.env.example`, staging/prod config templates | Real credentials, API keys, private tokens |
| **`config/mcp/`** | MCP Tooling Profiles | Standard configs for Playwright, DevTools, Stitch | Private user access tokens |
| **`scripts/dev/`** | Dev Automation | Web verification helpers, MCP setup, seed generators | Production deployment scripts |
| **`scripts/deployment/`**| Release Operations | Container packaging, cloud deployment pipelines | Experimental, untested throwaway scripts |
| **`specs/`** | Task Specifications | Concise contract-first specs (<100 lines) | Full application source code, mock dumps |
| **`tests/unit/`** | Unit & Component QA | Fast, deterministic isolated unit tests | Long-running E2E tests, network calls |
| **`tests/e2e/`** | Integration & E2E QA | Headless browser flows, full API lifecycle tests | Disposable scratch tests |
| **`.agents/rules/`** | Agent Operating Rules | Persistent behavioral rules and style guides | Disposable conversation context |
| **`.agents/skills/`** | On-Demand Agent Skills | Dynamic skill packages (`SKILL.md`, helper scripts) | Application logic, runtime code |

---

## 4. Deep Dive: The `workspace/` Sandbox Policy

### Why Does `workspace/` Exist?
During development, engineers and AI agents frequently need to:
1. Run a quick 10-line Python or Node script to verify an API response.
2. Clone an external GitHub repository to see how another team solved a tricky algorithm or architectural challenge.
3. Download large API documentation PDFs or scrape JSON payloads for analysis.
4. Keep snippets of old code that were refactored out "just in case" without creating phantom Git branches.

In traditional repositories, these files end up littered across the project root or inside `src/`, leading to:
- Accidental commits of personal notes and scratch files.
- Nested `.git` folders causing Git submodule errors.
- Unnecessary token consumption by AI agents who scan the whole project tree.

### The Rule of Isolation
- Everything inside `workspace/` (except `workspace/README.md` and `.gitkeep` files) is **strictly ignored by Git**.
- AI coding agents operating under `AGENTS.md` are **forbidden from placing throwaway files outside `workspace/`**.
- Downstream projects initialized via `./init.sh` automatically inherit this protected scratchpad.

---

## 5. Deep Dive: `src/` Layered Clean Architecture

All application code inside `src/` follows a strict directional dependency graph governed by [src/ARCHITECTURE.md](../../src/ARCHITECTURE.md):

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

1. **Inward-Only Dependencies:** Higher layers may import lower layers, but lower layers NEVER import higher layers.
2. **Anti-Corruption Layer (ACL):** External vendor SDKs (payment gateways, CRMs, cloud providers) must stay confined to `src/integrations/`. Other modules only interact with vendor-agnostic domain interfaces defined in `src/shared/`.
3. **Zero Magic Values:** All visual styling in `src/frontend/` must derive from design tokens in `src/themes/`. All business logic thresholds, status codes, and constants must be extracted to `constants/` files and exposed via barrel files.

---

## 6. Root Control Files

The repository root contains only governance, orchestration, and documentation files:

- **`AGENTS.md`**: Universal operating manual defining behavioral anchors (ALWAYS DO, ASK FIRST, NEVER DO), the quota circuit breaker, and the pre-flight checklist for AI agents.
- **`agent-memory.md`**: Persistent long-term memory containing the project identity, active Architecture Decision Records (ADRs), and roadmap status.
- **`log.md`**: Append-only engineering log documenting every session's goals, changes, rationale, and follow-ups.
- **`TODO.md`**: Current roadmap, phase tracking, and priority backlog.
- **`run.sh`**: Stack-agnostic developer entry point (`./run.sh`, `./run.sh --test`, `./run.sh --build`).
- **`git-sync.sh`**: Interactive and non-interactive Git synchronization script with automated commit formatting and release tagging.
- **`init.sh`**: Project bootstrapper that configures template placeholders (`{{PROJECT_NAME}}`, `{{TECH_STACK}}`, etc.) and sets up Git remotes.
- **`update-template.sh`**: Safe synchronization tool that pulls the latest tooling, skills, and MCP configurations from upstream master `North-Abyss/PT` without touching application code.
