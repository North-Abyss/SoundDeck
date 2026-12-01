# Deploy Orchestrator: Command Matrix & Checklist

## 1. Static Publishing (GitHub Pages)
```bash
./run.sh --deploy pages          # Builds and publishes to gh-pages branch
./scripts/deployment/deploy_gh_pages.sh --dry-run
```

## 2. Zero-Downtime Server Release (VPS / Linux Host)
```bash
./run.sh --deploy server         # Prompts safety gate and executes atomic rsync
./scripts/deployment/deploy_server.sh --host <ip> --user deploy --service <name> --dry-run
```
- **Atomic Release Pattern:** Upload compiled assets into `/var/www/<app>/releases/<timestamp>/`, link shared `.env`, and switch atomically via `ln -nfsT /var/www/<app>/releases/<timestamp> /var/www/<app>/current`.

## 3. Native Desktop Packaging (Tauri v2)
```bash
./run.sh --package desktop       # Bundles web assets and compiles native desktop binary
cd packaging/desktop && cargo tauri build
```
- Keep `packaging/desktop/` strictly decoupled from `src/frontend/`.

## 4. Containerized Stacks (Docker Compose)
```bash
docker compose -f config/docker/compose.dev.yml up     # Local dev with live-reload
docker compose -f config/docker/compose.prod.yml up -d # Production container stack
```
- Persist local database and runtime state in `./workspace/data` so binary DB files remain git-ignored.

## Deployment Verification Checklist
- [ ] `./run.sh --test` and `./run.sh --build` exit with code 0 before initiating deployment.
- [ ] Local build artifacts verified in `dist/`.
- [ ] Production `.env` present in remote host `shared/` directory.
- [ ] Release switched atomically without dropping active connections.
- [ ] Health check URL returns HTTP 200.
