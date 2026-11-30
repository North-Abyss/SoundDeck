---
name: deploy-orchestrator
description: Governs lean server deployment, GitHub Pages static publishing, Docker Compose staging, and Tauri v2 desktop compilation.
---

# Deployment & Packaging Orchestration Skill

Use this skill when deploying web apps, preparing production server releases, packaging native desktop binaries, or managing containerized development stacks.
**Goal:** Guarantee zero-downtime, offloaded builds, and reproducible cross-platform packaging with zero server build bloat.

## Universal Deployment Golden Rules

### 🟢 ALWAYS DO (Deterministic Rules)
1. **Offloaded Builds Only:** All compilation (`npm run build`, `cargo build`, `go build`) must occur locally or in GitHub Actions CI. The target production server must only run pre-compiled code.
2. **Atomic Symlink Switching:** Deploy server updates into `/var/www/<app>/releases/<timestamp>/` and swap the live symlink atomically via `ln -nfsT ... /var/www/<app>/current`.
3. **Persist State in `workspace/`:** In local Docker Compose environments, mount databases and runtime files into `./workspace/data` to ensure binary databases are permanently git-ignored.
4. **Smoke-Test After Deploy:** Always execute an automated health curl check against the service endpoint before marking a deployment successful.

### 🟡 ASK FIRST (Confirmation Required)
1. **Direct SSH to Production:** Never run `ssh`, `scp`, or `deploy_server.sh` against live production hosts without explicit developer confirmation.
2. **Database Migrations on Live Hosts:** Always verify additive schema safety and run migration dry-runs before triggering service reloads.

### 🔴 NEVER DO (Negative Space Constraints)
1. **No On-Server Compilers:** Never invoke package managers (`npm install`) or compilers on production servers.
2. **No Direct Overwrite:** Never rsync or copy files directly into an active, running application directory.
3. **No Packaging Contamination:** Keep desktop packaging harnesses (`packaging/desktop/`) strictly decoupled from `src/frontend/`.

## Command Reference

### 1. Static Publishing (GitHub Pages)
```bash
./run.sh --deploy pages          # Builds and publishes to gh-pages branch
./scripts/deployment/deploy_gh_pages.sh --dry-run
```

### 2. Zero-Downtime Server Release (VPS / Linux Host)
```bash
./run.sh --deploy server         # Prompts safety gate and executes atomic rsync
./scripts/deployment/deploy_server.sh --host <ip> --user deploy --service <name> --dry-run
```

### 3. Native Desktop Packaging (Tauri v2)
```bash
./run.sh --package desktop       # Bundles web assets and compiles native desktop binary
cd packaging/desktop && cargo tauri build
```

### 4. Containerized Stacks (Docker Compose)
```bash
docker compose -f config/docker/compose.dev.yml up     # Local dev with live-reload
docker compose -f config/docker/compose.prod.yml up -d # Production container stack
```

## Deployment Verification Checklist
- [ ] `./run.sh --test` and `./run.sh --build` exit with code 0 before initiating deployment.
- [ ] Local build artifacts verified in `dist/`.
- [ ] Production `.env` present in remote host `shared/` directory.
- [ ] Release switched atomically without dropping active connections.
- [ ] Health check URL returns HTTP 200.
