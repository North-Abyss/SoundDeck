---
name: security-auditor
description: Enforces secret leakage prevention, dependency CVE audits, OWASP web safety checks, and permission hardening.
---

# Security Auditor & Vulnerability Prevention Skill

Use this skill before merging features, before running deployment builds, or when introducing new external libraries.
**Goal:** Detect and eliminate security vulnerabilities, credential leaks, and insecure data flows before code enters version control.

## Security Governance Rules

### 1. Zero Credential Leakage Policy

- **Never Hardcode Secrets:** No API keys, JWT secrets, database connection passwords, or auth tokens in source files.
- **`.env` Exclusive:** All sensitive values must reside exclusively in `.env` (strictly git-ignored).
- **Template Parity:** Ensure every key has a non-sensitive placeholder in `config/environments/.env.example`.
- **Pre-Commit Scan:** Search diffs for high-entropy strings, tokens matching `sk-[a-zA-Z0-9]`, `ghp_[a-zA-Z0-9]`, `AIza[0-9A-Za-z-_]`, or `BEGIN PRIVATE KEY`.

### 2. Dependency Vulnerability Auditing

Run the stack-native security auditor as part of verification:

- **Node.js:** `npm audit` or `pnpm audit`
- **Python:** `pip-audit` or `safety check`
- **Go:** `govulncheck ./...`
- **Rust:** `cargo audit`
  Zero tolerance for critical or high-severity vulnerabilities in production dependencies.

### 3. OWASP Web Security Checklist

- **SQL / NoSQL Injection:** Always use parameterized queries or typed ORM builders. Never concatenate user input into raw SQL queries.
- **Cross-Site Scripting (XSS):** Never use `dangerouslySetInnerHTML`, `v-html`, or raw DOM injection without cryptographic sanitization (DOMPurify).
- **Cross-Origin Resource Sharing (CORS):** Never set `Access-Control-Allow-Origin: *` while enabling credentials (`Access-Control-Allow-Credentials: true`).
- **Authentication & Cookies:** Session cookies must specify `HttpOnly; Secure; SameSite=Lax` (or `Strict`).

### 4. File System & Script Permissions

- Shell and execution scripts in `scripts/` must be `chmod +x` (755).
- Configuration files containing sensitive staging/production environment configs must be `chmod 600` or excluded from public templates.

### 5. Sandbox & Prompt-Injection Containment

- Enforce **Policy G** in [codebase_architecture_policy.md](../../../docs/architecture/codebase_architecture_policy.md) for untrusted code execution and prompt-injection isolation (`--read-only` rootfs, zero `.env`/host token inheritance, default-deny egress, and blocking `169.254.169.254`).

## Security Audit Command

Run a quick security scan before marking tasks complete:

```bash
./run.sh --audit
```
