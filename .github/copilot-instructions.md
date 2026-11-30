# GitHub Copilot Instructions — {{PROJECT_NAME}}

This repository uses a structured AI Agent governance protocol.
Before making code suggestions or generating solutions:

1. **Review Rules:** Consult [AGENTS.md](../AGENTS.md) for project constraints and clean architecture standards.
2. **Review Context:** Consult [agent-memory.md](../agent-memory.md) for the active directory map and tech stack decisions.
3. **Coding Standards:**
   - Adhere strictly to the primary stack: **{{TECH_STACK}}**.
   - Do not hardcode magic numbers, credentials, or inline CSS values.
   - Reuse existing utilities in `src/` rather than adding duplicate helpers.
   - Do not generate or place temporary files outside `workspace/`.
4. **Testing:** Accompany functional additions with unit tests in `tests/unit/`.
