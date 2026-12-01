# MCP Tooling: Extended Profiles, Cloud Plugin & Documentation Recipes

## Extended Community MCP Profiles (`config/mcp/mcp_config.template.json`)
In addition to the 5 core servers (`playwright`, `chrome-devtools`, `stitch`, `memory`, `fetch`), PT supports modular profiles:
- **`github`**: Query repository issues, draft PR reviews, inspect diffs.
- **`sqlite`**: Inspect local database schemas, run queries, verify migrations.
- **`context7`**: Fetch live, version-accurate documentation for fast-moving frameworks.
- **`sequential-thinking`**: Cognitive structured scratchpad for complex multi-file refactoring.
- **`developer-knowledge`**: Official Google Cloud & developer documentation retrieval.

## Google Cloud Developer Plugin
Install the official Google Cloud Developer Plugin for Antigravity when working with GCP services or `developer-knowledge`:
```bash
agy plugin install https://github.com/google/skills/plugins/cloud/google-cloud-developer
```

## Setup & Verification
```bash
./scripts/dev/setup_mcp.sh --dry-run
./scripts/dev/setup_mcp.sh
```

## Live Documentation Recipe
- **SDKs & Frameworks:** Prefer `context7` (`resolve-library-id` -> `query-docs`) over stale memory.
- **Google Cloud / Platform APIs:** Use `developer-knowledge` MCP via the Google Cloud Developer Plugin.
- **Raw Web Docs:** Use `fetch_markdown` or `fetch_readable` (strips navigation chrome and cuts ~80% noise tokens).
- **Token Hygiene:** Confine screenshots/HAR dumps to `workspace/audit/`, use targeted CSS/role selectors, compress viewports (`1280x720` or `375x812`), and persist stable facts once in `memory` MCP or `agent-memory.md`.
