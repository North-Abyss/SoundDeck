---
name: db-migrator
description: Governs database migrations, schema evolution, zero-downtime additive changes, rollback tests, and seeder protocols.
---

# Database Migration & Schema Governance Skill

Ensure 100% backward-compatible, zero-data-loss database evolution across SQLite, PostgreSQL, and Python engines.

## Engine Router

| Stack                         | Location / CLI                                           | Reference                                           |
| ----------------------------- | -------------------------------------------------------- | --------------------------------------------------- |
| SQLite / PocketBase           | `src/database/migrations/` (`PRAGMA foreign_keys = ON;`) | [engine_commands.md](references/engine_commands.md) |
| PostgreSQL (Prisma / Drizzle) | `npx prisma migrate dev` / `drizzle-kit generate`        | [engine_commands.md](references/engine_commands.md) |
| Python (Alembic / SQLAlchemy) | `alembic revision --autogenerate -m "<desc>"`            | [engine_commands.md](references/engine_commands.md) |

## Universal Migration Golden Rules

- **ALWAYS DO:** Use additive migrations first (defaults for non-nullable columns); write contract tests verifying both `up` (apply) and `down` (rollback); index high-cardinality foreign keys; isolate seed fixtures in `src/database/seeds/`.
- **ASK FIRST:** Never drop active columns/tables in the same release as feature code (deprecate first, drop later); never rename columns in-place (add -> dual-write -> backfill -> cut over -> drop); confirm primary key type changes.
- **NEVER DO:** Never execute `DROP DATABASE` or `CASCADE` drops in automated migrations; never allow data loss on rollback.

## Verification Gate & References

```bash
./run.sh --test
```

- Verify `up` + `down` rollback cleanliness, foreign-key indexes, non-null defaults, and `src/database/seeds/`.
- Engine-specific commands & full checklist: [references/engine_commands.md](references/engine_commands.md)
