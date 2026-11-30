# Universal Source Architecture & Directory Governance

> **Upstream Master:** [North-Abyss/PT](https://github.com/North-Abyss/PT)
> **Target Audience:** Human Engineers & Autonomous AI Agents

This document defines the mandatory structural boundaries, layer separation policies, and import restrictions for all application logic in `src/`.

---

## 1. Directory Structure & Layer Mapping

```text
src/
├── frontend/        # Client-facing Presentation Layer (Web/Mobile/Desktop)
├── backend/         # Server-side Application & Domain Logic Layer
├── database/        # Persistence, Data Models & Migration Layer
├── integrations/    # External 3rd-Party Adapters & Gateways (Anti-Corruption Layer)
├── shared/          # Universal Types, DTOs & Pure Utility Functions
└── themes/          # Global Design Tokens, Typography & Style Constants
```

### Detailed Layer Responsibilities

| Subdirectory | Primary Purpose | Permitted Contents | Forbidden Contents |
|---|---|---|---|
| **`src/frontend/`** | Presentation & User Interface | UI components, pages, reactive hooks/state, client routing, view models | Direct DB connections, server secrets, private API keys |
| **`src/backend/`** | Application & Business Logic | API routes, controllers, domain services, middleware, validation | Client-side DOM logic, UI styling, raw React/Flutter components |
| **`src/database/`** | Persistence & Data Access | Schema definitions, migration files, ORM entities, repositories, seed scripts | Presentation logic, external HTTP calls |
| **`src/integrations/`** | 3rd-Party External Connectors | Payment gateways (Stripe, Razorpay), external ERPs (Zoho), SMS/Email APIs | Raw UI widgets, direct frontend usage |
| **`src/shared/`** | Universal Cross-Cutting Logic | Data Transfer Objects (DTOs), interface contracts, pure helper functions | State mutations, DB pool instances, browser-only window objects |
| **`src/themes/`** | Design System Tokens | CSS variables, typography scales, spacing tokens, color palettes | One-off page stylesheets, application state logic |

---

## 2. Dependency Flow & Architectural Boundaries

All source modules must obey the **Dependency Rule**: dependencies must only point inwards or toward pure shared abstractions.

```mermaid
graph TD
    subgraph Presentation
        UI[src/frontend]
    end

    subgraph Design System
        Theme[src/themes]
    end

    subgraph Core Logic
        API[src/backend]
    end

    subgraph Data & Adapters
        DB[src/database]
        Ext[src/integrations]
    end

    subgraph Universal
        Shared[src/shared]
    end

    UI --> Theme
    UI --> Shared
    UI -.->|HTTP / WebSocket / tRPC| API
    API --> DB
    API --> Ext
    API --> Shared
    DB --> Shared
    Ext --> Shared
```

---

## 3. Core Architectural Policies

### 🛡️ Policy 1: Boundary Isolation (No Illegal Cross-Layer Imports)
- **Frontend ↛ Backend/Database:** `src/frontend/` must never directly import database models, database connections, or backend server files. All communication must occur over explicit network contracts (REST, GraphQL, tRPC, WebSocket).
- **Backend ↛ Frontend:** `src/backend/` must never import UI components or presentation state.

### 🔌 Policy 2: Anti-Corruption Layer (ACL) for Integrations
- All interactions with external services (Zoho, Razorpay, Stripe, AWS, Twilio) must reside inside `src/integrations/`.
- External API response formats must be translated into clean, internal domain models before returning data to `src/backend/`.
- If an external vendor changes their API payload, only the integration adapter is updated—domain services remain untouched.

### 🎨 Policy 3: Global Theme Architecture (Zero Magic Values)
- Every color, font size, border radius, and spacing metric in `src/frontend/` must reference design tokens declared in `src/themes/`.
- **Zero Tolerance:** Inline hex codes (`#1a2b3c`) or hardcoded pixel spacing (`margin: 17px`) are strictly forbidden and will fail code review.
- See **Section 4** below for the full 3-Tier Design Token system.

### 🔢 Policy 4: Magic Numbers & Constants Consolidation
- Every numeric literal, string literal, timeout, limit, or configuration value used in logic must be extracted into a named constant file.
- **One file per domain**, not one god-file for the entire app. See **Section 5** below.
- Constants must be named by **intent**, not by value: `MAX_RETRY_ATTEMPTS = 3` not `THREE = 3`.

### 📦 Policy 5: Pure Shared Utilities
- `src/shared/` must remain pure, stateless, and runtime-agnostic.
- Do not import Node.js-only modules (`fs`, `net`) or browser-only APIs (`window`, `localStorage`) inside `src/shared/` unless specifically structured into platform-safe submodules.

### 💾 Policy 6: Data Access Isolation
- Raw SQL queries and database ORM transactions must only exist within `src/database/` or designated backend repository services.
- Never write ad-hoc database queries inside route controllers or business services.

### 📁 Policy 7: Barrel Files & Path Aliases
- Use barrel/index files to flatten imports within each layer. See **Section 6** below.
- Configure path aliases (`@shared/`, `@themes/`, etc.) in project config (`tsconfig.json`, `pubspec.yaml`, `go.mod`) to eliminate deep relative imports like `../../../shared/constants`.

---

## 4. Global Theme Architecture (3-Tier Design Token System)

All visual values must flow through a structured 3-tier pipeline. No component or page may reference raw values directly.

### Directory Structure

```text
src/themes/
├── tokens/
│   ├── colors.{ext}         # Tier 1: Raw palette (hex, hsl, rgb values)
│   ├── spacing.{ext}        # Tier 1: 4px grid scale (4, 8, 12, 16, 24, 32, 48, 64)
│   ├── typography.{ext}     # Tier 1: Font families, weights, line heights
│   ├── elevation.{ext}      # Tier 1: Box shadows, z-index layers
│   └── borders.{ext}        # Tier 1: Border widths, radii
├── semantic/
│   ├── light.{ext}          # Tier 2: Semantic mappings for light theme
│   └── dark.{ext}           # Tier 2: Semantic mappings for dark theme
├── components/
│   └── button.{ext}         # Tier 3: Component-specific token overrides
└── index.{ext}              # Barrel file: re-exports all tokens for easy import
```

> **`{ext}`** = Use your stack's native format: `.css` (CSS Custom Properties), `.ts` (TypeScript), `.dart` (Flutter), `.py` (Python), `.go` (Go).

### The 3 Tiers Explained

```mermaid
graph LR
    T1["Tier 1: Primitives<br/>(Raw Values)"] --> T2["Tier 2: Semantic<br/>(Purpose/Intent)"]
    T2 --> T3["Tier 3: Component<br/>(Scoped Overrides)"]
    T3 --> UI["UI Components"]
```

| Tier | Name | Example | Rule |
|---|---|---|---|
| **Tier 1** | Primitives / Palette | `blue-500: #3B82F6`, `spacing-4: 16px` | Raw values only. No context. Never reference directly in components. |
| **Tier 2** | Semantic / Alias | `color-primary: var(--blue-500)`, `color-text-error: var(--red-600)` | Maps primitives to purpose. Theme-switchable (light ↔ dark). |
| **Tier 3** | Component | `button-bg: var(--color-primary)`, `card-padding: var(--spacing-4)` | Scoped to a specific component. References Tier 2. |

### Example: CSS Custom Properties (Web)

```css
/* src/themes/tokens/colors.css — Tier 1 */
:root {
  --blue-500: #3B82F6;
  --blue-700: #1D4ED8;
  --neutral-0: #FFFFFF;
  --neutral-50: #F9FAFB;
  --neutral-900: #111827;
  --red-600: #DC2626;
}

/* src/themes/semantic/light.css — Tier 2 */
:root, [data-theme="light"] {
  --color-bg-surface: var(--neutral-0);
  --color-bg-muted: var(--neutral-50);
  --color-text-primary: var(--neutral-900);
  --color-primary: var(--blue-500);
  --color-primary-hover: var(--blue-700);
  --color-text-error: var(--red-600);
  --spacing-sm: 8px;
  --spacing-md: 16px;
  --spacing-lg: 24px;
  --radius-base: 6px;
}

/* src/themes/semantic/dark.css — Tier 2 */
[data-theme="dark"] {
  --color-bg-surface: var(--neutral-900);
  --color-text-primary: var(--neutral-0);
  --color-primary: var(--blue-500);
}
```

### Example: TypeScript Constants (React / Node)

```typescript
// src/themes/tokens/colors.ts — Tier 1
export const palette = {
  blue500: '#3B82F6',
  blue700: '#1D4ED8',
  neutral0: '#FFFFFF',
  neutral900: '#111827',
} as const;

// src/themes/semantic/light.ts — Tier 2
import { palette } from '../tokens/colors';
export const lightTheme = {
  colorBgSurface: palette.neutral0,
  colorTextPrimary: palette.neutral900,
  colorPrimary: palette.blue500,
} as const;
```

### Example: Flutter/Dart Constants

```dart
// src/themes/tokens/colors.dart — Tier 1
import 'package:flutter/material.dart';
class AppPalette {
  static const blue500 = Color(0xFF3B82F6);
  static const neutral0 = Color(0xFFFFFFFF);
  static const neutral900 = Color(0xFF111827);
}

// src/themes/semantic/light.dart — Tier 2
import '../tokens/colors.dart';
class LightTheme {
  static final colorPrimary = AppPalette.blue500;
  static final colorBgSurface = AppPalette.neutral0;
}
```

---

## 5. Magic Numbers & Constants File Convention

### The Rule
> **Every hardcoded literal in logic = a named constant in a constants file.**

### File Naming Convention

Constants files live **beside their domain**, not in a single god-file:

```text
src/
├── shared/
│   └── constants/
│       ├── http.{ext}           # HTTP status codes, methods, headers
│       ├── regex.{ext}          # Validation patterns (email, phone, URL)
│       └── limits.{ext}         # Global limits (MAX_FILE_SIZE, MAX_RETRIES)
├── backend/
│   └── constants/
│       ├── auth.{ext}           # JWT_EXPIRY_SECONDS, BCRYPT_ROUNDS
│       └── api.{ext}            # API_VERSION, RATE_LIMIT_PER_MINUTE
├── frontend/
│   └── constants/
│       ├── routes.{ext}         # Route paths ('/dashboard', '/login')
│       ├── breakpoints.{ext}    # Responsive breakpoints (SM, MD, LG, XL)
│       └── animation.{ext}     # Duration, easing, delay values
└── database/
    └── constants/
        └── tables.{ext}         # Table names, column constraints
```

### Naming Rules

| ❌ Bad | ✅ Good | Why |
|---|---|---|
| `const N = 3;` | `const MAX_RETRY_ATTEMPTS = 3;` | Intent over value |
| `timeout: 30000` | `const SESSION_TIMEOUT_MS = 30 * 1000;` | Self-documenting units |
| `if (status === 404)` | `if (status === HTTP_NOT_FOUND)` | Semantic constant name |
| `color: '#3B82F6'` | `color: var(--color-primary)` | Theme token reference |
| `padding: '17px'` | `padding: var(--spacing-md)` | Design system token |

### Example: TypeScript

```typescript
// src/shared/constants/limits.ts
export const MAX_RETRY_ATTEMPTS = 3;
export const MAX_FILE_UPLOAD_BYTES = 10 * 1024 * 1024; // 10 MB
export const DEBOUNCE_DELAY_MS = 300;
export const PAGINATION_DEFAULT_LIMIT = 25;

// src/backend/constants/auth.ts
export const JWT_EXPIRY_SECONDS = 60 * 60 * 24; // 24 hours
export const BCRYPT_SALT_ROUNDS = 12;
export const PASSWORD_MIN_LENGTH = 8;
export const MAX_LOGIN_ATTEMPTS = 5;
```

### Example: Python

```python
# src/shared/constants/limits.py
MAX_RETRY_ATTEMPTS = 3
MAX_FILE_UPLOAD_BYTES = 10 * 1024 * 1024  # 10 MB
DEBOUNCE_DELAY_MS = 300
PAGINATION_DEFAULT_LIMIT = 25

# src/backend/constants/auth.py
JWT_EXPIRY_SECONDS = 60 * 60 * 24  # 24 hours
BCRYPT_SALT_ROUNDS = 12
PASSWORD_MIN_LENGTH = 8
```

### Example: Dart/Flutter

```dart
// src/shared/constants/limits.dart
class AppLimits {
  static const maxRetryAttempts = 3;
  static const maxFileUploadBytes = 10 * 1024 * 1024;
  static const debounceDelayMs = 300;
  static const paginationDefaultLimit = 25;
}
```

### Example: Go

```go
// src/shared/constants/limits.go
package constants

const (
    MaxRetryAttempts     = 3
    MaxFileUploadBytes   = 10 * 1024 * 1024
    DebounceDelayMs      = 300
    PaginationDefaultLimit = 25
)
```

---

## 6. Barrel Files & Path Aliases (Import Simplification)

### Purpose
Eliminate deeply nested relative imports (`../../../shared/constants/limits`) by using barrel files (index re-exports) and path aliases.

### Barrel File Convention Per Stack

| Stack | Barrel File Name | Example |
|---|---|---|
| **TypeScript / JS** | `index.ts` | `export * from './limits';` |
| **Python** | `__init__.py` | `from .limits import *` |
| **Dart / Flutter** | `shared.dart` | `export 'constants/limits.dart';` |
| **Go** | N/A (use package path) | `import "module/src/shared/constants"` |

### Example: TypeScript Barrel + Path Alias

```typescript
// src/shared/index.ts (barrel)
export * from './constants/limits';
export * from './constants/http';
export * from './constants/regex';

// tsconfig.json (path alias)
{
  "compilerOptions": {
    "baseUrl": "./src",
    "paths": {
      "@shared/*": ["shared/*"],
      "@themes/*": ["themes/*"],
      "@backend/*": ["backend/*"]
    }
  }
}

// Usage anywhere in the project:
import { MAX_RETRY_ATTEMPTS, HTTP_NOT_FOUND } from '@shared';
import { lightTheme } from '@themes/semantic/light';
```

### Example: Python Barrel

```python
# src/shared/__init__.py
from .constants.limits import *
from .constants.http import *

# Usage:
from shared import MAX_RETRY_ATTEMPTS, HTTP_NOT_FOUND
```

### Example: Flutter Package Import

```dart
// src/shared/shared.dart
library shared;
export 'constants/limits.dart';
export 'constants/http.dart';

// Usage:
import 'package:my_app/src/shared/shared.dart';
```

---

## 7. Naming Conventions (Stack-Agnostic)

| Element | Convention | Example |
|---|---|---|
| **Files** | `kebab-case` or `snake_case` (match stack idiom) | `auth-service.ts`, `auth_service.py` |
| **Directories** | `kebab-case` | `src/frontend/`, `src/shared/` |
| **Constants** | `SCREAMING_SNAKE_CASE` (JS/TS/Python/Go) | `MAX_RETRY_ATTEMPTS` |
| **Classes / Types** | `PascalCase` | `UserProfile`, `PaymentGateway` |
| **Functions / Methods** | `camelCase` (JS/TS/Dart) or `snake_case` (Python/Go) | `getUserById()`, `get_user_by_id()` |
| **CSS Variables** | `--kebab-case` with category prefix | `--color-primary`, `--spacing-md` |
| **Theme Tokens** | `[category]-[context]-[modifier]` | `color-bg-surface`, `spacing-layout-lg` |
| **Test Files** | `*.test.{ext}` or `*_test.{ext}` | `auth.test.ts`, `auth_test.go` |

---

## 8. Architectural Checklist for Pull Requests & AI Agents

Before marking any task complete:
- [ ] Are files placed strictly in their designated `src/` subdirectories?
- [ ] Does any frontend file directly import database or server runtime code? (Must be NO)
- [ ] Are all UI styles using variables from `src/themes/`? (Zero inline hex codes or pixel values)
- [ ] Are third-party API clients encapsulated in `src/integrations/`?
- [ ] Are all magic numbers extracted into named constants in `constants/` files?
- [ ] Are barrel files updated when new public exports are added?
- [ ] Do constants follow `SCREAMING_SNAKE_CASE` and describe **intent not value**?
- [ ] Are theme tokens following the 3-tier hierarchy (Primitive → Semantic → Component)?
- [ ] Do all new/modified exported functions have What & Why docblocks?
- [ ] Do new provider/service files have a Module Provider Manifest header?
- [ ] Are `[AI CONSTRAINTS]` blocks present for security-critical modules?
- [ ] Did tests pass cleanly (`./run.sh --test`)?

---

## 9. Function & Provider Documentation ("The What & Why Standard")

### The Problem
- Code syntax shows **HOW** logic executes.
- Traditional comments show **WHAT** it does (often redundant with readable function names).
- Humans and AI agents need **WHY** — the architectural rationale, business context, and edge-case justification.
- Without WHY, AI agents frequently delete necessary guards during refactoring, believing they are "dead code".

### Rule: Every Exported Symbol Gets a What & Why Docblock

| Section | Required Content | Example |
|---|---|---|
| **Summary (WHAT)** | 1-sentence plain English description | "Calculates the net room tariff including GST tiers." |
| **Rationale (WHY)** | Architectural context, business rule, or edge-case reason | "GST regulations require calculation on post-discounted values." |
| **@param / Args** | Each parameter with type and constraint | `@param baseRate - Base room rate in INR (must be ≥ 0)` |
| **@returns / Returns** | Return type and semantic meaning | `@returns TariffBreakdown with net, CGST, SGST, total` |
| **@throws / Raises** | Expected error conditions | `@throws ValidationError if baseRate < 0` |
| **@example** | Minimal usage example | `calculateTariff({ baseRate: 1400 })` |

### Format by Stack

**TypeScript / JavaScript (TSDoc):**
```typescript
/**
 * Calculates the net room tariff including occupancy surcharges and GST tiers.
 *
 * @remarks
 * State hospitality regulations require GST to be calculated on the post-discounted
 * transaction value rather than the base rack rate. Calculating this at booking
 * creation prevents tax discrepancy audits during monthly fiscal filings.
 *
 * @param baseRate - Base room rate per night in INR (must be non-negative)
 * @param extraGuests - Additional occupants exceeding standard capacity (max 2)
 * @returns Comprehensive tariff breakdown with net, CGST, SGST, and total
 * @throws {ValidationError} If baseRate < 0 or discountPercent outside [0, 100]
 *
 * @example
 * const tariff = calculateTariff({ baseRate: 1400, extraGuests: 1 });
 */
export function calculateTariff({ baseRate, extraGuests = 0 }: TariffParams): TariffBreakdown {
  // ...
}
```

**Python (Google-style docstring):**
```python
def sync_tenant_records(tenant_id: str, batch_size: int = 100) -> SyncResult:
    """Synchronizes local records with upstream ERP inventory in chunked batches.

    [WHY]
    Direct single-payload updates trigger 504 timeouts on high-volume catalog
    re-indexes (>5,000 SKUs). Chunking into 100-record batches ensures sub-second
    worker latency and prevents memory leaks during cloud background execution.

    Args:
        tenant_id: Unique client tenant slug or UUID.
        batch_size: Maximum records per batch (default 100, clamped to 500).

    Returns:
        SyncResult detailing success count, failed SKUs, and elapsed duration.

    Raises:
        TenantNotFoundError: If tenant_id does not exist in master registry.
    """
    # ...
```

**Dart / Flutter:**
```dart
/// Smoothly transitions the camera to the target room vector.
///
/// [WHY]
/// Direct instantaneous matrix snaps cause visual disorientation on mobile
/// touch screens. Cubic bezier damping matches UX expectations from the
/// 3D floor plan design specification.
///
/// Throws [StateError] if scene controller is unmounted during animation.
void animateToTarget({required Vector3 target, Duration duration = const Duration(milliseconds: 600)}) {
  // ...
}
```

### Module Provider Manifest Header

Files that act as **providers** (API clients, database repositories, state stores, auth services, context providers, integration adapters) must feature a structured header:

```text
/**
 * ================================================================
 * MODULE PROVIDER: RoomInventoryProvider
 * ================================================================
 *
 * [PURPOSE]
 * Central state and persistence provider for hotel room tariffs,
 * maintenance status, and real-time occupancy tracking.
 *
 * [WHY THIS EXISTS]
 * Multiple concurrent UI screens require consistent, cache-invalidated
 * room states without duplicate network requests.
 *
 * [EXPORTS]
 * - useRoomInventory(): Hook exposing room list and category groupings
 * - updateRoomStatus(roomId, status): Mutates room occupancy state
 *
 * [DEPENDENCIES]
 * - src/database/pb_client
 * - src/shared/constants/rooms
 *
 * [AI CONSTRAINTS]
 * - DO NOT bypass the cache layer for direct PocketBase queries.
 * - Always use optimistic updates; never block UI on network.
 * ================================================================
 */
```

The `[AI CONSTRAINTS]` block is optional but highly recommended for modules where AI agents commonly make mistakes (e.g., security-critical auth, payment gateways, database migrations).

---

## 10. Deployment & Packaging Architecture

### 10.1 Lean Server Deployment ("Code-Only Host")

Production application hosts must run only compiled runtime code and lightweight dependencies. The server never compiles source code, never runs dev tooling, and never retains gigabytes of build artifacts.

#### The Directory Model:
```text
/var/www/<project>/
├── current -> releases/<timestamp>/    # Atomic symlink to live release
├── releases/                           # Timestamped immutable releases (kept last 5)
│   ├── 20261030120000/
│   └── 20261030140000/
└── shared/                             # Persistent runtime state (never overwritten)
    ├── .env                            # Production secrets
    └── storage/                        # Persistent media / database files
```

#### Principles:
1. **Offloaded Builds:** All bundling (`npm run build`, `cargo build`, `go build`) occurs locally or within GitHub Actions CI.
2. **Atomic Symlink Switching:** The active deployment switches in microseconds via `ln -nfsT /path/to/releases/<timestamp> /path/to/current`.
3. **Graceful Supervised Draining:** Services run under systemd (`TimeoutStopSec=10`, `KillMode=mixed`) or Docker with zero dropped socket connections.
4. **Additive Migrations First:** Database migrations execute before switching the live symlink, adhering to additive schema standards.

### 10.2 Static Hosting & GitHub Pages

For static showcases, UI documentation, and web SPAs:
- **CI Workflow:** Managed via GitHub Actions (`config/ci/pages.yml`) utilizing `actions/upload-pages-artifact@v3` and `actions/deploy-pages@v4`.
- **Zero-Dependency CLI:** Deployments can be triggered or previewed via `scripts/deployment/deploy_gh_pages.sh`.
- **Least-Privilege OIDC:** Workflow tokens are strictly scoped (`contents: read`, `pages: write`, `id-token: write`).

### 10.3 Desktop Application Packaging (Tauri v2)

Native standalone desktop and local apps compile from web frontends using **Tauri v2**:

```text
packaging/desktop/
├── README.md                      # Compilation guide and system prerequisites
├── tauri.conf.json.template       # Desktop windowing and build configuration
├── capabilities/                  # Tauri v2 granular security permissions
│   └── default.json.template
└── src-tauri/                     # Rust desktop shell harness
    ├── Cargo.toml.template
    └── src/
        ├── lib.rs.template        # Unified cross-platform entry point
        └── main.rs.template       # Desktop application launcher
```

#### Packaging Rules:
1. **Strict Layer Isolation:** Web UI remains in `src/frontend/`. Native shell code lives strictly in `packaging/desktop/`.
2. **Frontend Dist Binding:** Tauri bundles the output generated by `./run.sh --build` from `dist/` or `src/frontend/dist/`.
3. **Security Capabilities:** Permissions must be explicitly declared in `capabilities/default.json` rather than granting root access.
4. **Multi-Platform Matrix:** Multi-platform packaging (.deb, .AppImage, .msi, .dmg) is managed via `config/ci/desktop-release.yml` using `tauri-apps/tauri-action@v2`.



