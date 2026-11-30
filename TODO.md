# Project Task Tracker — SoundDeck

> Use this file to track high-level features, bug fixes, and technical debt across development cycles.

---

## 🎯 Active Sprint / In Progress
- [ ] Initialize project dependencies inside `src/`
- [ ] Set up local development environment (`.env`)
- [ ] Verify local build and test execution

---

## 📋 Next Up / High Priority
- [ ] Implement core application entrypoint
- [ ] Configure automated linting and formatting rules
- [ ] Add foundational unit tests in `tests/unit/`

---

## 💡 Backlog / Feature Ideas
- [ ] Containerize application with `config/docker/Dockerfile`
- [ ] Set up CI/CD pipeline in `.github/workflows/`
- [ ] Write API documentation in `docs/architecture/`

---

## ✅ Completed
- [x] Initialized universal template structure, runners (`run.sh`, `git-sync.sh` v0.6.0, `update-template.sh`), and `.githooks`
- [x] Configured AI agent memory, 11 on-demand skills, `.agentignore`/`.cursorignore`, and `PreToolUse` safety hooks
- [x] Offloaded UI themes to `North-Abyss/ui-themes` Markdown pointers and added Zed/OpenCode ACP templates
- [x] Hardened Python auditors (`verify_template.py`, `verify_code_rules.py`, `verify_env.py`) and Docker `.dockerignore.template` (v1.4.0)
