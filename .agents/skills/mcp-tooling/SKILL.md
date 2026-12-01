---
name: mcp-tooling
description: Explains how to utilize the 5 core MCP servers (Playwright, Chrome DevTools, Google Stitch, Memory, Fetch) plus extended profiles for token-efficient agentic development.
---

# MCP Tooling Skill

Select the lightest MCP server for the task and keep audit artifacts strictly confined.

## Core MCP Selection Router

| Need                         | Preferred MCP Tool                         | Why                                                                    |
| ---------------------------- | ------------------------------------------ | ---------------------------------------------------------------------- |
| **E2E UI & Web Actions**     | `playwright` (`browser_*`)                 | Native clicking, typing, navigation, form fills, responsive checks.    |
| **Deep Technical Debugging** | `chrome-devtools`                          | CSS inspection, network waterfalls, headers, performance profiling.    |
| **Generative UI Design**     | `stitch` (`stitch_*`)                      | Generative UI screens, variants, and design systems.                   |
| **Long-Term Fact Storage**   | `memory` (`create_entities`)               | Persists architecture facts across context resets.                     |
| **Clean Web Docs & Cloud**   | `fetch`, `context7`, `developer-knowledge` | Markdown doc extraction; Cloud docs via Google Cloud Developer Plugin. |

## Golden Rules (Token Efficiency & Artifact Confinement)

1. **Confine Audit Artifacts:** Save every screenshot, recording, and HAR dump strictly in `workspace/audit/` (never `src/` or root); clean via `./run.sh --clean`.
2. **Avoid Massive DOM Dumps:** Use targeted CSS/role selectors and compressed viewports (`1280x720` or `375x812`).
3. **Store Architecture Once:** Persist recurring patterns in `memory` MCP or `agent-memory.md`; never hallucinate stale SDK flags (use `context7`/`fetch_markdown`/`developer-knowledge`).
4. **Google Cloud Developer Plugin:** Install with `agy plugin install https://github.com/google/skills/plugins/cloud/google-cloud-developer` to enable `developer-knowledge` MCP.

## Verification & References

- Configure/validate MCP profiles: `./scripts/dev/setup_mcp.sh --dry-run`
- Extended profiles (`github`, `sqlite`, `context7`, `sequential-thinking`, `developer-knowledge`) & recipes: [references/extended_profiles.md](references/extended_profiles.md)
