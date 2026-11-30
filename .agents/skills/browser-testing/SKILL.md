---
name: browser-testing
description: Autonomous browser verification skill using headless Chromium/Playwright to test localhost web apps, inspect DOM, capture screenshots, and detect console errors.
---

# Autonomous Browser Testing Skill

Use this skill when verifying web applications, responsive layouts, or interactive UI flows.
**Goal:** Deterministically verify web pages without depending on proprietary IDE browser plugins.

## How It Works
1. Launch local dev server in background:
   ```bash
   ./run.sh --dev &
   ```
2. Run headless browser automated test script or Playwright MCP:
   ```bash
   ./scripts/dev/verify_web.sh http://localhost:8080
   ```
3. **Mandatory Storage:** All screenshots, recordings, and console error logs must be saved strictly to:
   ```text
   workspace/audit/<timestamp>_<view>.png
   workspace/audit/console_<timestamp>.log
   ```
4. Never output media files to root or tracked source directories.

## Structured Audit Report Protocol
When requested to perform a visual audit or diagnose UI bugs, structure the findings using this plan-like format:
```markdown
### 1. Audit Objective & Target URL
- URL: http://localhost:...
- Target Viewport: Desktop (1280x800) / Mobile (375x812)

### 2. Execution Trajectory
- Navigated to target, verified HTTP 200.
- Captured screenshot: `workspace/audit/<name>.png`
- Inspected console logs: 0 errors detected.

### 3. Visual & Functional Findings
- Layout integrity: Verified.
- Interactive states: Verified hover, focus, and clicks.

### 4. Remediation & Cleanup
- Fixes applied (if any).
- Cleanup: Run `./run.sh --clean` when audit artifacts are no longer needed.
```

## Verification Checklist
- [ ] HTTP 200 on initial page load.
- [ ] Zero unhandled JavaScript exceptions in browser console.
- [ ] Screenshots saved strictly inside `workspace/audit/`.
- [ ] Key UI elements present (headers, navigation, primary action buttons).
- [ ] Form submission / interaction completes with expected DOM mutation.
- [ ] Scratch artifacts cleanable via `./run.sh --clean`.
