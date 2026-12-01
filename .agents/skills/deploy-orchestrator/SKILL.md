---
name: deploy-orchestrator
description: Governs lean server deployment, GitHub Pages static publishing, Docker Compose staging, and Tauri v2 desktop compilation.
---

# Deployment & Packaging Orchestration Skill

Guarantee zero-downtime, offloaded builds, and reproducible cross-platform packaging with zero server build bloat.

## Target Router

| Target                    | Entry Command                                        | Reference                                         |
| ------------------------- | ---------------------------------------------------- | ------------------------------------------------- |
| GitHub Pages (Static)     | `./run.sh --deploy pages`                            | [command_matrix.md](references/command_matrix.md) |
| Lean Linux VPS (Atomic)   | `./run.sh --deploy server`                           | [command_matrix.md](references/command_matrix.md) |
| Desktop Binary (Tauri v2) | `./run.sh --package desktop`                         | [command_matrix.md](references/command_matrix.md) |
| Container Stack (Docker)  | `docker compose -f config/docker/compose.dev.yml up` | [command_matrix.md](references/command_matrix.md) |

## Universal Deployment Golden Rules

- **ALWAYS DO:** Offload all builds (`npm run build`, `cargo build`, `go build`) to local/CI; deploy atomically via `/var/www/<app>/releases/<timestamp>/` -> `ln -nfsT ... current`; persist Docker local state in `./workspace/data`; run HTTP 200 smoke-test after deploy.
- **ASK FIRST:** Never run `ssh`, `scp`, or `deploy_server.sh` against live production hosts without explicit developer confirmation; verify additive DB migration safety & dry-runs before service reloads.
- **NEVER DO:** Never run compilers/`npm install` on production servers; never `rsync`/overwrite directly into an active running dir; keep `packaging/desktop/` strictly decoupled from `src/frontend/`.

## Verification Gate & References

```bash
./run.sh --test && ./run.sh --build
```

- Verify `dist/` artifacts, remote `shared/.env`, atomic symlink switch, and HTTP 200 health check.
- Full CLI flags, dry-run commands, and Compose workflows: [references/command_matrix.md](references/command_matrix.md)
