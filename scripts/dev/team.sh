#!/usr/bin/env bash

# ==============================================================================
# PT Team Accountability, Issue/Bounty & PR CLI (scripts/dev/team.sh)
# Launches the btop-style TrueColor TUI by default or runs 1-command gh actions.
# Usage: ./team.sh [command] [options]
# ==============================================================================

set -e

GREEN='\033[0;32m'
BLUE='\033[0;34m'
YELLOW='\033[1;33m'
RED='\033[0;31m'
BOLD='\033[1m'
NC='\033[0m'

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"
UI_SCRIPT="$SCRIPT_DIR/team_ui.py"

DRY_RUN=false
AUTO_YES=false

show_help() {
    echo -e "${BOLD}PT Team, Issue/Bounty & PR Manager (team.sh)${NC}"
    echo ""
    echo "Usage: ./team.sh [--dry-run] [--yes] [subcommand ...]"
    echo ""
    echo "Dashboard & Help:"
    echo "  (no args)              Launch btop-style TrueColor Team TUI dashboard"
    echo "  roster                 Print Contributor Roster, Severity & Rework graph"
    echo "  help-guide             Print plain-English Help & workflow glossary"
    echo "  init-labels            Bootstrap 6-level bug labels (blocker..polish), pts & role"
    echo ""
    echo "Issues, Bug Severity & Bounties:"
    echo "  issue list             List repo issues (--bounty | --mine | --regression | --open)"
    echo "  issue open             Create issue/bounty (interactive or --title/--sev/--pts/--role)"
    echo "  issue claim <id>       Assign @me, mark claimed, checkout linked branch (--worktree)"
    echo "  issue bounty <id>      Assign points/severity/role (--pts 50 --sev critical --role backend)"
    echo "  issue reopen <id>      Reopen bug with regression + rework:<user> accountability tag"
    echo "  issue close <id>       Close issue (--reason completed|not_planned)"
    echo ""
    echo "Pull Requests (Atomic Squash Merge Default) & OSS Companions:"
    echo "  pr open                Run --audit, link #issue, open PR via gh pr create"
    echo "  pr status              Show open PRs and CI check status"
    echo "  pr merge [<id>]        Atomic --squash --delete-branch (or --merge / --rebase)"
    echo "  pr close [<id>]        Close PR and clean remote/local branch"
    echo "  dash                   Launch optional 'gh dash' PR/Issue OSS TUI if installed"
    echo "  git                    Launch optional 'lazygit' TUI if installed"
    echo ""
    echo "Options:"
    echo "  -n, --dry-run          Preview gh CLI commands without executing remote writes"
    echo "  -y, --yes              Skip interactive confirmation prompts"
    echo "  -h, --help             Show this help message"
    exit 0
}

run_or_preview() {
    local cmd_str="$*"
    if [[ "$DRY_RUN" == true ]]; then
        echo -e "${YELLOW}[DRY RUN]${NC} $cmd_str"
    else
        eval "$cmd_str"
    fi
}

require_gh() {
    if [[ "$DRY_RUN" == true ]]; then
        return 0
    fi
    if ! command -v gh >/dev/null 2>&1; then
        echo -e "${RED}Error: GitHub CLI (gh) is required. Install gh and run 'gh auth login'.${NC}"
        exit 1
    fi
}

normalize_sev() {
    case "${1,,}" in
        crashed|crash|fatal) echo "blocker" ;;
        medium|med) echo "normal" ;;
        low) echo "minor" ;;
        warning|warn|ui) echo "polish" ;;
        *) echo "${1,,}" ;;
    esac
}

POSITIONAL=()
while [[ "$#" -gt 0 ]]; do
    case "$1" in
        -n|--dry-run) DRY_RUN=true; shift ;;
        -y|--yes) AUTO_YES=true; shift ;;
        -h|--help) show_help ;;
        *) POSITIONAL+=("$1"); shift ;;
    esac
done
set -- "${POSITIONAL[@]}"

if [[ "$#" -eq 0 ]]; then
    exec python3 "$UI_SCRIPT"
fi

CMD="$1"
shift

case "$CMD" in
    roster|dashboard)
        python3 "$UI_SCRIPT" --snapshot "$@"
        ;;
    help-guide|guide|help)
        python3 "$UI_SCRIPT" --help-guide
        ;;
    dash)
        if command -v gh >/dev/null 2>&1 && gh extension list 2>/dev/null | grep -q "gh-dash"; then
            exec gh dash "$@"
        fi
        echo -e "${YELLOW}Optional OSS tool 'gh-dash' is not installed.${NC}"
        echo -e "Install once with: ${BOLD}gh extension install dlvhdr/gh-dash${NC}"
        ;;
    git|lazygit)
        if command -v lazygit >/dev/null 2>&1; then
            exec lazygit -p "$PROJECT_ROOT" "$@"
        fi
        echo -e "${YELLOW}Optional OSS tool 'lazygit' is not installed on PATH.${NC}"
        ;;
    init-labels)
        require_gh
        echo -e "${BLUE}Bootstrapping 6-level bug severity (Blocker->Polish), role, points & regression labels...${NC}"
        LABELS=(
            "sev:blocker|b60205|S0 Blocker: App cannot boot or run at all"
            "sev:critical|d93f0b|S1 Critical: Core error, security or data loss"
            "sev:high|fbca04|S2 High: Major user feature broken"
            "sev:normal|0075ca|S3 Normal: Standard bug"
            "sev:minor|0e8a16|S4 Minor: Small edge-case defect"
            "sev:polish|d4c5f9|S5 Polish: Tiny UI tweak e.g. circle to square"
            "pts:10|0e8a16|Effort/Bounty: 10 points"
            "pts:25|0e8a16|Effort/Bounty: 25 points"
            "pts:50|1d76db|Effort/Bounty: 50 points"
            "pts:100|5319e7|Effort/Bounty: 100 points"
            "bounty|0e8a16|Active tracked deliverable / bounty"
            "bounty:small|c2e0c6|Small bounty tier"
            "bounty:medium|bfd4f2|Medium bounty tier"
            "bounty:large|d4c5f9|Large bounty tier"
            "status:bounty-open|0e8a16|Open and available to claim"
            "status:bounty-claimed|fbca04|Claimed by an active assignee"
            "status:bounty-review|1d76db|PR opened and awaiting review"
            "status:bounty-paid|5319e7|Merged, verified, and credited"
            "role:frontend|006b75|Frontend & Themes scope"
            "role:backend|0052cc|Backend, DB & Integrations scope"
            "role:devops|5319e7|CI/CD, Docker & Tooling scope"
            "role:docs|0075ca|Documentation & Guides scope"
            "regression|b60205|Bug recurred after closure (rework tracked)"
            "status:reopened|d93f0b|Reopened issue requiring rework"
        )
        for entry in "${LABELS[@]}"; do
            IFS='|' read -r lname lcolor ldesc <<< "$entry"
            run_or_preview "gh label create $(printf '%q' "$lname") --color $(printf '%q' "$lcolor") --description $(printf '%q' "$ldesc") --force"
        done
        echo -e "${GREEN}✔ Team label taxonomy synced.${NC}"
        ;;
    issue)
        SUB="${1:-list}"
        shift || true
        case "$SUB" in
            list)
                require_gh
                QUERY_ARGS="--limit 30"
                while [[ "$#" -gt 0 ]]; do
                    case "$1" in
                        --bounty) QUERY_ARGS="$QUERY_ARGS --label bounty"; shift ;;
                        --mine) QUERY_ARGS="$QUERY_ARGS --assignee @me"; shift ;;
                        --regression) QUERY_ARGS="$QUERY_ARGS --label regression"; shift ;;
                        --open) QUERY_ARGS="$QUERY_ARGS --state open"; shift ;;
                        --sev) QUERY_ARGS="$QUERY_ARGS --label sev:$(normalize_sev "$2")"; shift 2 ;;
                        *) shift ;;
                    esac
                done
                run_or_preview "gh issue list $QUERY_ARGS"
                ;;
            open)
                require_gh
                TITLE="" BODY="" SEV="" PTS="" ROLE="" EXTRA_LBL=""
                while [[ "$#" -gt 0 ]]; do
                    case "$1" in
                        --title) TITLE="$2"; shift 2 ;;
                        --body) BODY="$2"; shift 2 ;;
                        --sev) SEV="$2"; shift 2 ;;
                        --pts) PTS="$2"; shift 2 ;;
                        --role) ROLE="$2"; shift 2 ;;
                        --bounty) EXTRA_LBL="bounty"; shift ;;
                        *) shift ;;
                    esac
                done
                if [[ -z "$TITLE" ]]; then read -r -p "Issue title: " TITLE; fi
                if [[ -z "$SEV" ]]; then read -r -p "Bug Level [blocker|critical|high|normal|minor|polish] (normal): " SEV; fi
                if [[ -z "$PTS" ]]; then read -r -p "Points [10|25|50|100] (25): " PTS; fi
                if [[ -z "$ROLE" ]]; then read -r -p "Role [frontend|backend|devops|docs] (backend): " ROLE; fi
                SEV="$(normalize_sev "${SEV:-normal}")"; PTS="${PTS:-25}"; ROLE="${ROLE:-backend}"
                BODY="${BODY:-Created via PT team.sh. Specify acceptance criteria and target files.}"
                LBLS="sev:${SEV},pts:${PTS},role:${ROLE},status:bounty-open"
                [[ -n "$EXTRA_LBL" ]] && LBLS="${LBLS},${EXTRA_LBL}"
                run_or_preview "gh issue create --title $(printf '%q' "$TITLE") --body $(printf '%q' "$BODY") --label $(printf '%q' "$LBLS")"
                ;;
            claim)
                require_gh
                ID="$1"; shift || true
                USE_WT=false
                [[ "${1:-}" == "--worktree" ]] && USE_WT=true
                [[ -z "$ID" ]] && { echo -e "${RED}Usage: ./team.sh issue claim <id> [--worktree]${NC}"; exit 1; }
                run_or_preview "gh issue edit $(printf '%q' "$ID") --add-assignee @me --remove-label 'status:bounty-open' --add-label 'status:bounty-claimed'"
                if [[ "$USE_WT" == true ]]; then
                    run_or_preview "git worktree add workspace/repos/wt-${ID} -b feat/issue-${ID}"
                else
                    run_or_preview "gh issue develop $(printf '%q' "$ID") --checkout"
                fi
                ;;
            bounty)
                require_gh
                ID="$1"; shift || true
                [[ -z "$ID" ]] && { echo -e "${RED}Usage: ./team.sh issue bounty <id> --pts <N> [--sev <level>] [--role <role>] [--amount '$50']${NC}"; exit 1; }
                PTS="25" SEV="" ROLE="" AMOUNT=""
                while [[ "$#" -gt 0 ]]; do
                    case "$1" in
                        --pts) PTS="$2"; shift 2 ;;
                        --sev) SEV="$(normalize_sev "$2")"; shift 2 ;;
                        --role) ROLE="$2"; shift 2 ;;
                        --amount) AMOUNT="$2"; shift 2 ;;
                        *) shift ;;
                    esac
                done
                ADD="bounty,pts:${PTS},status:bounty-open"
                [[ -n "$SEV" ]] && ADD="${ADD},sev:${SEV}"
                [[ -n "$ROLE" ]] && ADD="${ADD},role:${ROLE}"
                [[ -n "$AMOUNT" ]] && ADD="${ADD},bounty:${AMOUNT}"
                run_or_preview "gh issue edit $(printf '%q' "$ID") --add-label $(printf '%q' "$ADD")"
                ;;
            reopen)
                require_gh
                ID="$1"; shift || true
                [[ -z "$ID" ]] && { echo -e "${RED}Usage: ./team.sh issue reopen <id> [--blame <handle>] [--reason '...']${NC}"; exit 1; }
                BLAME="" REASON="Regression detected after closure; reopening for rework."
                while [[ "$#" -gt 0 ]]; do
                    case "$1" in
                        --blame) BLAME="${2#@}"; shift 2 ;;
                        --reason) REASON="$2"; shift 2 ;;
                        *) shift ;;
                    esac
                done
                ADD="regression,status:reopened"
                [[ -n "$BLAME" ]] && ADD="${ADD},rework:${BLAME}"
                run_or_preview "gh issue reopen $(printf '%q' "$ID") --comment $(printf '%q' "$REASON")"
                run_or_preview "gh issue edit $(printf '%q' "$ID") --add-label $(printf '%q' "$ADD")"
                ;;
            close)
                require_gh
                ID="$1"; shift || true
                REASON="completed"
                [[ "${1:-}" == "--reason" ]] && REASON="${2:-completed}"
                [[ -z "$ID" ]] && { echo -e "${RED}Usage: ./team.sh issue close <id>${NC}"; exit 1; }
                run_or_preview "gh issue close $(printf '%q' "$ID") --reason $(printf '%q' "$REASON")"
                ;;
            *)
                echo -e "${RED}Unknown issue action: $SUB${NC}"; exit 1 ;;
        esac
        ;;
    pr)
        SUB="${1:-status}"
        shift || true
        case "$SUB" in
            status|list)
                require_gh
                run_or_preview "gh pr status"
                ;;
            open)
                require_gh
                ISSUE_NUM="" DRAFT="" NO_AUDIT=false TITLE=""
                while [[ "$#" -gt 0 ]]; do
                    case "$1" in
                        --issue) ISSUE_NUM="$2"; shift 2 ;;
                        --title) TITLE="$2"; shift 2 ;;
                        --draft) DRAFT="--draft"; shift ;;
                        --no-audit) NO_AUDIT=true; shift ;;
                        *) shift ;;
                    esac
                done
                if [[ "$NO_AUDIT" != true && "$DRY_RUN" != true ]]; then
                    "$PROJECT_ROOT/run.sh" --audit
                fi
                BRANCH=$(git -C "$PROJECT_ROOT" rev-parse --abbrev-ref HEAD 2>/dev/null || echo "")
                if [[ -z "$ISSUE_NUM" && "$BRANCH" =~ ([0-9]+) ]]; then
                    ISSUE_NUM="${BASH_REMATCH[1]}"
                fi
                BODY="Submitted via PT team.sh."
                [[ -n "$ISSUE_NUM" ]] && BODY="${BODY}"$'\n\n'"Closes #${ISSUE_NUM}"
                TITLE_ARG=""
                [[ -n "$TITLE" ]] && TITLE_ARG="--title $(printf '%q' "$TITLE")" || TITLE_ARG="--fill"
                run_or_preview "gh pr create $TITLE_ARG --body $(printf '%q' "$BODY") $DRAFT"
                [[ -n "$ISSUE_NUM" ]] && run_or_preview "gh issue edit $(printf '%q' "$ISSUE_NUM") --remove-label 'status:bounty-claimed' --add-label 'status:bounty-review' || true"
                ;;
            merge)
                # Atomic per-PR squash merge keeps main linear & easy to revert cleanly;
                # overridable with --merge or --rebase, or done directly in GitHub Web UI.
                require_gh
                ID="" MERGE_MODE="--squash"
                while [[ "$#" -gt 0 ]]; do
                    case "$1" in
                        --merge) MERGE_MODE="--merge"; shift ;;
                        --rebase) MERGE_MODE="--rebase"; shift ;;
                        --squash) MERGE_MODE="--squash"; shift ;;
                        *) [[ -z "$ID" ]] && ID="$1"; shift ;;
                    esac
                done
                if [[ "$AUTO_YES" != true && "$DRY_RUN" != true ]]; then
                    read -r -p "Merge PR ${ID:-current branch} with ${MERGE_MODE} --delete-branch? (y/n) [y]: " ok
                    [[ "${ok,,}" =~ ^(n|no)$ ]] && exit 0
                fi
                run_or_preview "gh pr merge ${ID} ${MERGE_MODE} --delete-branch"
                ;;
            close)
                require_gh
                ID="${1:-}" COMMENT=""
                shift || true
                [[ "${1:-}" == "--comment" ]] && COMMENT="--comment $(printf '%q' "${2:-Closed without merge}")"
                if [[ "$AUTO_YES" != true && "$DRY_RUN" != true ]]; then
                    read -r -p "Close PR ${ID:-current branch} and delete branch? (y/n) [n]: " ok
                    [[ "${ok,,}" != "y" ]] && exit 0
                fi
                run_or_preview "gh pr close ${ID} --delete-branch ${COMMENT}"
                ;;
            *)
                echo -e "${RED}Unknown pr action: $SUB${NC}"; exit 1 ;;
        esac
        ;;
    *)
        echo -e "${RED}Unknown command: $CMD${NC}"
        show_help
        ;;
esac
