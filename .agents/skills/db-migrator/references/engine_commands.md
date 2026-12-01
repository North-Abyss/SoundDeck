# DB Migrator: Multi-Engine Command Reference & Checklist

## 1. SQLite & PocketBase
- Place migration scripts in `src/database/migrations/`.
- Enforce relational integrity:
  ```sql
  PRAGMA foreign_keys = ON;
  ```
- Place baseline test fixtures in `src/database/seeds/`.
- Run `./run.sh --test` to verify in-memory database tests pass (`up` + `down` rollback).

## 2. PostgreSQL & Prisma / Drizzle
- Generate and review migrations before applying:
  ```bash
  npx prisma migrate dev
  # or
  drizzle-kit generate
  ```
- Always inspect generated SQL diffs to verify additive safety, explicit foreign-key indexes, and non-null defaults.

## 3. Python (Alembic / SQLAlchemy)
- Generate revision:
  ```bash
  alembic revision --autogenerate -m "<desc>"
  ```
- Inspect both `upgrade()` and `downgrade()` functions before committing.

## Migration Verification Checklist
- [ ] Migration applied cleanly with exit code 0 (`./run.sh --test`).
- [ ] Rollback executed and restored schema state cleanly with zero data loss.
- [ ] All new high-cardinality foreign keys have explicit indexes.
- [ ] Default values specified for non-null columns.
- [ ] No `DROP DATABASE` or `CASCADE` drops in automated migrations.
- [ ] Seeds updated in `src/database/seeds/` if required.
