#!/usr/bin/env bash
# Top-level launcher delegating to scripts/dev/team.sh (btop Team TUI & gh CLI helper)
exec "$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)/scripts/dev/team.sh" "$@"
