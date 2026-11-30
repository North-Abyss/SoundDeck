---
name: db-migrator
description: Governs database migrations, schema evolution, zero-downtime additive changes, rollback tests, and seeder protocols.
---

# Database Migration & Schema Governance Skill

Use this skill when designing or altering database tables, creating migration files, seeding initial datasets, or refactoring persistence schemas.
**Goal:** Ensure 100% backward-compatible, zero-data-loss database evolution.

## Universal Migration Golden Rules

### 🟢 ALWAYS DO (Deterministic Rules)
1. **Additive Migrations First:** Always add new columns or tables before modifying or deprecating existing ones. Provide default values for non-nullable columns.
2. **Contract & Test First:** Write a migration test verifying both `up` (apply) and `down` (rollback) paths execute cleanly without data corruption.
3. **Index High-Cardinality Foreign Keys:** Every foreign key column must feature an explicit index to prevent table scans on joins.
4. **Isolated Seed Scripts:** Place baseline test fixtures in `src/database/seeds/`—never embed raw mock records in production migration files.

### 🟡 ASK FIRST (Confirmation Required)
1. **Dropping Columns or Tables:** Never drop an active column or table in the same release as feature code. Deprecate first; drop in a subsequent release after verifying zero references.
2. **Renaming Columns:** Renaming locks tables in relational databases. Add new column -> dual-write -> backfill -> cut over -> drop old column.
3. **Changing Primary Key Types:** Altering IDs requires explicit human confirmation.

### 🔴 NEVER DO (Negative Space Constraints)
1. **No `DROP DATABASE` or `CASCADE`:** Never execute or script cascade drops in automated migrations.
2. **No Data Loss on Rollback:** Migrations must preserve data integrity during rollbacks.

## Multi-Engine Migration Reference

### 1. SQLite & PocketBase
- Place migration scripts in `src/database/migrations/`.
- Ensure PRAGMA foreign_keys = ON;
- Run `./run.sh --test` to verify in-memory database tests pass.

### 2. PostgreSQL & Prisma / Drizzle
- Use explicit migration CLI commands: `npx prisma migrate dev` or `drizzle-kit generate`.
- Review generated SQL diff before applying.

### 3. Python (Alembic / SQLAlchemy)
- Generate revision: `alembic revision --autogenerate -m "<desc>"`.
- Inspect `upgrade()` and `downgrade()` functions.

## Migration Verification Checklist
- [ ] Migration applied cleanly with exit code 0 (`./run.sh --test`).
- [ ] Rollback executed and restored schema state cleanly.
- [ ] All new foreign keys have explicit indexes.
- [ ] Default values specified for non-null columns.
- [ ] Seeds updated in `src/database/seeds/` if required.
