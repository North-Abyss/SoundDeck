---
name: mcp-tooling
description: Explains how to utilize the 5 core MCP servers (Playwright, Chrome DevTools, Google Stitch, Memory, Fetch) for token-efficient agentic development.
---

# MCP Tooling Skill

Use this skill when interacting with external MCP tools (browser automation, diagnostics, UI generation, and memory).

## Tool Selection Matrix

| Need | Preferred MCP Tool | Why |
|---|---|---|
| **E2E UI & Web Actions** | `playwright` (`browser_*`) | Native clicking, typing, page navigation, form fills, and responsive device testing. |
| **In-Depth Technical Debugging** | `chrome-devtools` | Deep CSS inspection, network waterfalls, request header debugging, performance profiling. |
| **Generative UI / Vibe Design** | `stitch` (`stitch_*`) | Google's UI generative design engine for screens, variants, and design systems. |
| **Long-Term Fact Storage** | `memory` (`create_entities`) | Persists key architecture facts across conversation context resets. |
| **Clean Web Docs & Research** | `fetch` (`fetch_markdown`, `fetch_readable`) | Converts URLs into token-efficient Markdown without scraping noise. |

## Token Efficiency & Artifact Confinement Guidelines
- **Confine All Audit Artifacts:** Every screenshot, video recording, or HAR dump generated via Playwright or Chrome DevTools must be saved strictly to `workspace/audit/` (never in `src/` or repository root).
- **Periodic Cleanup:** Run `./run.sh --clean` to safely purge accumulated audit media and free disk space.
- **Avoid Massive DOM Dumps:** Use targeted CSS/role selectors rather than dumping entire page trees into the context window.
- **Compress Viewports:** Default to 1280x720 or 375x812 to reduce multimodal token consumption.
- **Store Architecture Once:** Put recurring patterns into `memory` MCP or `agent-memory.md` rather than repeating them across prompts.

## Extended Community MCP Profiles (`config/mcp/`)
In addition to the 5 core servers, the template provides modular profiles in `config/mcp/mcp_config.template.json`:
- **`github`**: Query repository issues, draft PR reviews, inspect diffs.
- **`sqlite`**: Inspect local database schemas, run queries, verify migrations.
- **`context7`**: Fetch live, version-accurate documentation for fast-moving frameworks.
- **`sequential-thinking`**: Cognitive structured scratchpad for complex multi-file refactoring.
Run `./scripts/dev/setup_mcp.sh` to configure and activate.

## Live Documentation Recipe
Prefer `context7` (`resolve-library-id` → `query-docs`) for SDKs/APIs, or `fetch_markdown` / `fetch_readable` for raw documentation URLs (strips navigation chrome and cuts ~80% noise tokens). Never hallucinate API flags from stale memory.
