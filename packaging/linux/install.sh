#!/usr/bin/env bash
# ==============================================================================
# packaging/linux/install.sh
# Zero-Overhead Universal Linux Installer for SoundDeck
#
# [WHAT]
# Detects the user's Linux distro and architecture, verifies GitHub Release
# SHA256 checksums, installs PipeWire/GTK3 runtime dependencies and SoundDeck
# (.deb, .rpm, .tar.gz, or source build), enables sounddeckd.service, and starts
# the top-bar StatusNotifierItem background companion (`sounddeck-ui --background`).
#
# [WHY]
# Lets Linux users install SoundDeck with a single `curl | bash` command
# without worrying about package formats, PipeWire dependencies, or daemon setup.
#
# [USAGE]
#   curl -fsSL https://north-abyss.github.io/SoundDeck/install.sh | bash
#   bash install.sh [--user] [--quick | --background | --no-tray] [--version v1.1.0]
#   bash install.sh --uninstall [--user]
# ==============================================================================

set -euo pipefail

REPO_SLUG="North-Abyss/SoundDeck"
GITHUB_BASE="https://github.com/${REPO_SLUG}"
API_LATEST="https://api.github.com/repos/${REPO_SLUG}/releases/latest"

GREEN='\033[0;32m'
BLUE='\033[0;34m'
YELLOW='\033[1;33m'
RED='\033[0;31m'
BOLD='\033[1m'
NC='\033[0m'

DRY_RUN=false
USER_MODE=false
FROM_SOURCE=false
APPIMAGE_MODE=false
UNINSTALL=false
LAUNCH_MODE="background"
VERSION="${SOUNDDECK_VERSION:-}"
AUTO_YES=true

log_info() { echo -e "${BLUE}[sounddeck]${NC} $*"; }
log_ok()   { echo -e "${GREEN}[ok]${NC} $*"; }
log_warn() { echo -e "${YELLOW}[warn]${NC} $*" >&2; }
log_err()  { echo -e "${RED}[error]${NC} $*" >&2; }

show_help() {
    cat <<EOF
SoundDeck Universal Linux Installer

Usage:
  curl -fsSL https://north-abyss.github.io/SoundDeck/install.sh | bash
  curl -fsSL https://north-abyss.github.io/SoundDeck/install.sh | bash -s -- [options]

Options:
  -y, --yes             Non-interactive install (default for curl | bash)
      --user            Rootless install into ~/.local (no sudo required)
      --appimage        Install portable SoundDeck AppImage (with embedded icon)
      --from-source     Build from source via git + cmake
      --version <tag>   Install specific release tag (e.g. v1.1.0)
      --quick           Launch SoundDeck Quick-Switch mini player after install
      --background      Start SoundDeck UI in background tray mode (default when GUI active)
      --no-tray         Install without auto-launching sounddeck-ui tray companion
      --uninstall       Remove SoundDeck binaries, service, and desktop file
      --dry-run         Print planned commands without modifying the system
  -h, --help            Show this help message
EOF
    exit 0
}

while [[ "$#" -gt 0 ]]; do
    case "$1" in
        -y|--yes) AUTO_YES=true; shift ;;
        --user) USER_MODE=true; shift ;;
        --appimage) APPIMAGE_MODE=true; shift ;;
        --from-source) FROM_SOURCE=true; shift ;;
        --version)
            [[ -n "${2:-}" ]] || { log_err "--version requires a tag (e.g. v1.1.0)"; exit 1; }
            VERSION="$2"; shift 2 ;;
        --quick) LAUNCH_MODE="quick"; shift ;;
        --background) LAUNCH_MODE="background"; shift ;;
        --no-tray) LAUNCH_MODE="none"; shift ;;
        --uninstall) UNINSTALL=true; shift ;;
        --dry-run) DRY_RUN=true; shift ;;
        -h|--help) show_help ;;
        *) log_err "Unknown option: $1 (try --help)"; exit 1 ;;
    esac
done

run_cmd() {
    if [[ "$DRY_RUN" == true ]]; then
        echo "[dry-run] $*"
        return 0
    fi
    "$@"
}

run_sudo() {
    if [[ "$(id -u)" -eq 0 ]]; then
        run_cmd "$@"
    elif [[ "$DRY_RUN" == true ]]; then
        echo "[dry-run] sudo $*"
    else
        if [[ -r /dev/tty && ! -t 0 ]]; then
            sudo "$@" </dev/tty
        else
            sudo "$@"
        fi
    fi
}

detect_pm() {
    if [[ -n "${SOUNDDECK_PM:-}" ]]; then
        echo "$SOUNDDECK_PM"
        return 0
    fi
    if command -v apt-get >/dev/null 2>&1; then echo "apt"
    elif command -v dnf >/dev/null 2>&1; then echo "dnf"
    elif command -v zypper >/dev/null 2>&1; then echo "zypper"
    elif command -v pacman >/dev/null 2>&1; then echo "pacman"
    else echo "generic"
    fi
}

fetch_url() {
    local url="$1"
    local dst="$2"
    if command -v curl >/dev/null 2>&1; then
        curl -fsSL "$url" -o "$dst"
    elif command -v wget >/dev/null 2>&1; then
        wget -qO "$dst" "$url"
    else
        log_err "Neither curl nor wget is installed."
        exit 1
    fi
}

resolve_latest_tag() {
    if [[ -n "$VERSION" ]]; then
        [[ "$VERSION" == v* ]] || VERSION="v${VERSION}"
        echo "$VERSION"
        return 0
    fi
    if [[ "$DRY_RUN" == true ]]; then
        echo "v1.1.0"
        return 0
    fi
    local tmp_json
    tmp_json="$(mktemp)"
    if fetch_url "$API_LATEST" "$tmp_json" 2>/dev/null; then
        local tag
        tag="$(grep -oE '"tag_name"[[:space:]]*:[[:space:]]*"[^"]+"' "$tmp_json" | head -n1 | cut -d'"' -f4 || true)"
        rm -f "$tmp_json"
        if [[ -n "$tag" ]]; then
            echo "$tag"
            return 0
        fi
    fi
    rm -f "$tmp_json"
    if command -v curl >/dev/null 2>&1; then
        local eff
        eff="$(curl -fsSLI -o /dev/null -w '%{url_effective}' "${GITHUB_BASE}/releases/latest" 2>/dev/null || true)"
        local tag="${eff##*/}"
        if [[ "$tag" == v* ]]; then
            echo "$tag"
            return 0
        fi
    fi
    log_err "Could not resolve latest release tag. Pass --version v1.1.0 explicitly."
    exit 1
}

verify_checksum() {
    local sums_file="$1"
    local target_file="$2"
    local base_name
    base_name="$(basename "$target_file")"
    local expected
    expected="$(awk -v f="$base_name" '$2 == f || $2 == ("*" f) { print $1; exit }' "$sums_file" || true)"
    if [[ -z "$expected" ]]; then
        log_err "Checksum entry for ${base_name} missing in SHA256SUMS.txt"
        exit 1
    fi
    local actual
    if command -v sha256sum >/dev/null 2>&1; then
        actual="$(sha256sum "$target_file" | awk '{print $1}')"
    elif command -v shasum >/dev/null 2>&1; then
        actual="$(shasum -a 256 "$target_file" | awk '{print $1}')"
    else
        log_err "sha256sum/shasum not found; cannot verify download integrity."
        exit 1
    fi
    if [[ "$expected" != "$actual" ]]; then
        log_err "Checksum verification failed for ${base_name} (expected ${expected}, got ${actual})"
        exit 1
    fi
    log_ok "Verified SHA256 checksum for ${base_name}"
}

uninstall_sounddeck() {
    local pm
    pm="$(detect_pm)"
    log_info "Stopping SoundDeck UI & background daemon..."
    run_cmd pkill -x sounddeck-ui 2>/dev/null || true
    if command -v systemctl >/dev/null 2>&1; then
        run_cmd systemctl --user disable --now sounddeckd.service 2>/dev/null || true
    fi
    run_cmd rm -f "$HOME/.config/autostart/sounddeck-tray.desktop"
    if [[ "$USER_MODE" == true || -x "$HOME/.local/bin/sounddeckd" ]]; then
        log_info "Removing user installation from ~/.local..."
        run_cmd rm -f "$HOME/.local/bin/sounddeck" "$HOME/.local/bin/sounddeckd" "$HOME/.local/bin/sounddeck-ui"
        run_cmd rm -rf "$HOME/.local/share/sounddeck"
        run_cmd rm -f "$HOME/.local/share/applications/sounddeck.desktop"
        run_cmd rm -f "$HOME/.config/autostart/sounddeck-tray.desktop"
        run_cmd rm -f "$HOME/.config/systemd/user/sounddeckd.service"
        if command -v systemctl >/dev/null 2>&1; then
            run_cmd systemctl --user daemon-reload 2>/dev/null || true
        fi
    fi
    if [[ "$USER_MODE" != true ]]; then
        case "$pm" in
            apt)
                if [[ "$DRY_RUN" == true ]] || dpkg -s sounddeck >/dev/null 2>&1; then
                    run_sudo apt-get remove -y sounddeck || true
                fi
                ;;
            dnf)
                if [[ "$DRY_RUN" == true ]] || rpm -q sounddeck >/dev/null 2>&1; then
                    run_sudo dnf remove -y sounddeck || true
                fi
                ;;
            zypper)
                if [[ "$DRY_RUN" == true ]] || rpm -q sounddeck >/dev/null 2>&1; then
                    run_sudo zypper remove -y sounddeck || true
                fi
                ;;
        esac
        run_sudo rm -f /usr/local/bin/sounddeck /usr/local/bin/sounddeckd /usr/local/bin/sounddeck-ui 2>/dev/null || true
        run_sudo rm -rf /usr/local/share/sounddeck 2>/dev/null || true
        run_sudo rm -f /usr/local/share/applications/sounddeck.desktop /usr/local/lib/systemd/user/sounddeckd.service 2>/dev/null || true
    fi
    log_ok "SoundDeck uninstalled."
    exit 0
}

check_pipewire_prereqs() {
    local pm="$1"
    local missing=()
    for cmd in pw-dump wpctl pw-loopback pactl; do
        command -v "$cmd" >/dev/null 2>&1 || missing+=("$cmd")
    done
    if [[ "${#missing[@]}" -eq 0 ]]; then
        log_ok "PipeWire + WirePlumber + pipewire-pulse detected"
        return 0
    fi
    log_warn "Missing PipeWire audio tools: ${missing[*]}"
    if [[ "$USER_MODE" == true ]]; then
        log_warn "Install runtime packages for your distro (pipewire-bin/utils, wireplumber, pulseaudio-utils, gtk3)."
        return 0
    fi
    case "$pm" in
        apt)
            log_info "Will install runtime dependencies via apt-get (pipewire-bin, wireplumber, pulseaudio-utils, libgtk-3-0)."
            ;;
        dnf)
            log_info "Will install runtime dependencies via dnf (pipewire-utils, wireplumber, pulseaudio-utils, gtk3)."
            ;;
        zypper)
            log_info "Will install runtime dependencies via zypper (pipewire-tools, wireplumber, pulseaudio-utils, libgtk-3-0)."
            ;;
        pacman)
            run_sudo pacman -S --needed --noconfirm gtk3 pipewire pipewire-pulse wireplumber
            ;;
        *)
            log_warn "Ensure PipeWire, WirePlumber, pipewire-pulse, and GTK3 are installed."
            ;;
    esac
}

install_from_tarball() {
    local tar_path="$1"
    local prefix="$2"
    local extract_dir
    extract_dir="$(mktemp -d)"
    run_cmd tar -xzf "$tar_path" -C "$extract_dir"
    local root_sub
    root_sub="$(find "$extract_dir" -mindepth 1 -maxdepth 1 -type d | head -n1)"
    [[ -n "$root_sub" ]] || root_sub="$extract_dir"

    if [[ "$USER_MODE" == true ]]; then
        run_cmd mkdir -p "$prefix/bin" "$prefix/share/sounddeck" "$prefix/share/applications" "$prefix/share/icons/hicolor/scalable/apps" "$HOME/.config/autostart" "$HOME/.config/systemd/user"
        run_cmd install -m 755 "$root_sub/bin/sounddeckd" "$root_sub/bin/sounddeck" "$root_sub/bin/sounddeck-ui" "$prefix/bin/"
        run_cmd install -m 644 "$root_sub/share/sounddeck/gtk_semantic.css" "$prefix/share/sounddeck/gtk_semantic.css"
        if [[ -f "$root_sub/share/icons/hicolor/scalable/apps/sounddeck.svg" ]]; then
            run_cmd install -m 644 "$root_sub/share/icons/hicolor/scalable/apps/sounddeck.svg" "$prefix/share/icons/hicolor/scalable/apps/sounddeck.svg"
            run_cmd install -m 644 "$root_sub/share/icons/hicolor/scalable/apps/sounddeck.svg" "$prefix/share/icons/hicolor/scalable/apps/com.sounddeck.App.svg"
        fi
        if [[ -f "$root_sub/share/sounddeck/sounddeck-tray.desktop" ]]; then
            run_cmd install -m 644 "$root_sub/share/sounddeck/sounddeck-tray.desktop" "$prefix/share/sounddeck/sounddeck-tray.desktop"
        fi
        sed "s|^Exec=sounddeck-ui|Exec=${prefix}/bin/sounddeck-ui|g" \
            "$root_sub/share/applications/sounddeck.desktop" > "$prefix/share/applications/sounddeck.desktop"
        sed "s|^ExecStart=.*|ExecStart=${prefix}/bin/sounddeckd|" \
            "$root_sub/lib/systemd/user/sounddeckd.service" > "$HOME/.config/systemd/user/sounddeckd.service"
    else
        run_sudo mkdir -p "$prefix/bin" "$prefix/share/sounddeck" "$prefix/share/applications" "$prefix/lib/systemd/user"
        run_sudo install -m 755 "$root_sub/bin/sounddeckd" "$root_sub/bin/sounddeck" "$root_sub/bin/sounddeck-ui" "$prefix/bin/"
        run_sudo install -m 644 "$root_sub/share/sounddeck/gtk_semantic.css" "$prefix/share/sounddeck/gtk_semantic.css"
        if [[ -f "$root_sub/share/sounddeck/sounddeck-tray.desktop" ]]; then
            run_sudo install -m 644 "$root_sub/share/sounddeck/sounddeck-tray.desktop" "$prefix/share/sounddeck/sounddeck-tray.desktop"
        fi
        run_sudo install -m 644 "$root_sub/share/applications/sounddeck.desktop" "$prefix/share/applications/sounddeck.desktop"
        sed "s|^ExecStart=.*|ExecStart=${prefix}/bin/sounddeckd|" \
            "$root_sub/lib/systemd/user/sounddeckd.service" > "$extract_dir/sounddeckd.service"
        run_sudo install -m 644 "$extract_dir/sounddeckd.service" "$prefix/lib/systemd/user/sounddeckd.service"
    fi
    rm -rf "$extract_dir"
}

install_from_source() {
    local pm="$1"
    local prefix="$2"
    log_info "Building SoundDeck from source..."
    if [[ "$USER_MODE" != true ]]; then
        case "$pm" in
            apt) run_sudo apt-get update && run_sudo apt-get install -y git build-essential cmake pkg-config libgtk-3-dev pipewire-bin wireplumber pulseaudio-utils ;;
            dnf) run_sudo dnf install -y git gcc cmake pkgconf-pkg-config gtk3-devel pipewire-utils wireplumber pulseaudio-utils make ;;
            pacman) run_sudo pacman -S --needed --noconfirm git base-devel cmake pkgconf gtk3 pipewire pipewire-pulse wireplumber ;;
        esac
    fi
    local src_tmp
    src_tmp="$(mktemp -d)"
    run_cmd git clone --depth 1 "${GITHUB_BASE}.git" "$src_tmp/SoundDeck"
    run_cmd cmake -S "$src_tmp/SoundDeck" -B "$src_tmp/build" -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$prefix"
    run_cmd cmake --build "$src_tmp/build" -j"$(nproc)"
    if [[ "$USER_MODE" == true ]]; then
        run_cmd cmake --install "$src_tmp/build"
        run_cmd mkdir -p "$HOME/.config/autostart" "$HOME/.config/systemd/user"
        sed "s|^ExecStart=.*|ExecStart=${prefix}/bin/sounddeckd|" \
            "$src_tmp/SoundDeck/packaging/linux/sounddeckd.service" > "$HOME/.config/systemd/user/sounddeckd.service"
    else
        run_sudo cmake --install "$src_tmp/build"
    fi
    rm -rf "$src_tmp"
}

post_install_setup() {
    local prefix="$1"
    if [[ "$DRY_RUN" == true ]]; then
        echo "[dry-run] systemctl --user daemon-reload && systemctl --user enable --now sounddeckd.service"
        if [[ "$LAUNCH_MODE" == "quick" ]]; then
            echo "[dry-run] nohup sounddeck-ui --quick --background &"
        elif [[ "$LAUNCH_MODE" == "background" ]]; then
            echo "[dry-run] nohup sounddeck-ui --background &"
        fi
        return 0
    fi
    if command -v update-desktop-database >/dev/null 2>&1; then
        update-desktop-database "${prefix}/share/applications" 2>/dev/null || true
    fi
    if command -v systemctl >/dev/null 2>&1; then
        systemctl --user daemon-reload 2>/dev/null || true
        systemctl --user enable --now sounddeckd.service 2>/dev/null || true
    fi
    local daemon_bin="sounddeckd"
    local ui_bin="sounddeck-ui"
    if [[ "$USER_MODE" == true ]]; then
        daemon_bin="$HOME/.local/bin/sounddeckd"
        ui_bin="$HOME/.local/bin/sounddeck-ui"
    fi

    if [[ "$LAUNCH_MODE" != "none" ]]; then
        mkdir -p "$HOME/.config/autostart"
        cat > "$HOME/.config/autostart/sounddeck-tray.desktop" <<EOF
[Desktop Entry]
Type=Application
Name=SoundDeck Tray
Comment=Keep SoundDeck Quick-Switch audio companion active in the system top bar
Exec=${ui_bin} --background
Icon=multimedia-volume-control
Terminal=false
Categories=AudioVideo;Audio;
NoDisplay=true
X-GNOME-Autostart-enabled=true
EOF
    fi

    "$daemon_bin" --ensure 2>/dev/null || true

    if [[ -n "${DISPLAY:-}" || -n "${WAYLAND_DISPLAY:-}" ]]; then
        if [[ "$LAUNCH_MODE" == "quick" ]]; then
            nohup "$ui_bin" --quick --background >/dev/null 2>&1 &
        elif [[ "$LAUNCH_MODE" == "background" ]]; then
            nohup "$ui_bin" --background >/dev/null 2>&1 &
        fi
    fi

    echo ""
    log_ok "${BOLD}SoundDeck installed and daemon ready!${NC}"
    if [[ "$USER_MODE" == true && ":$PATH:" != *":$HOME/.local/bin:"* ]]; then
        log_warn "Add ~/.local/bin to PATH: export PATH=\"\$HOME/.local/bin:\$PATH\""
    fi
    echo "  • Open Quick Switch:    sounddeck-ui --quick"
    echo "  • Open full UI:         sounddeck-ui"
    echo "  • Keep in background:   sounddeck-ui --background  (adds Top Bar tray icon)"
    echo "  • Terminal status:      sounddeck status"
}

main() {
    local os_name arch pm tag ver prefix
    os_name="$(uname)"
    if [[ "$os_name" != "Linux" ]]; then
        log_err "SoundDeck requires Linux with PipeWire (detected: $os_name)."
        exit 1
    fi

    if [[ "$UNINSTALL" == true ]]; then
        uninstall_sounddeck
    fi

    arch="$(uname -m)"
    pm="$(detect_pm)"
    check_pipewire_prereqs "$pm"

    if [[ "$USER_MODE" == true ]]; then
        prefix="$HOME/.local"
    else
        prefix="/usr/local"
    fi

    # Stop older background sounddeck-ui cleanly before upgrading binaries
    if [[ "$DRY_RUN" != true ]]; then
        sounddeck-ui --quit 2>/dev/null || pkill -x sounddeck-ui 2>/dev/null || true
    fi

    if [[ "$FROM_SOURCE" == true || ( "$arch" != "x86_64" && "$arch" != "amd64" ) ]]; then
        if [[ "$FROM_SOURCE" != true ]]; then
            log_warn "No pre-built binary for ${arch}; switching cleanly to --from-source."
        fi
        install_from_source "$pm" "$prefix"
        post_install_setup "$prefix"
        exit 0
    fi

    tag="$(resolve_latest_tag)"
    ver="${tag#v}"
    local dl_base="${GITHUB_BASE}/releases/download/${tag}"
    local sums_url="${dl_base}/SHA256SUMS.txt"

    local asset_name=""
    if [[ "$APPIMAGE_MODE" == true ]]; then
        asset_name="SoundDeck-${ver}-x86_64.AppImage"
    elif [[ "$USER_MODE" == true ]]; then
        asset_name="sounddeck-${ver}-Linux.tar.gz"
    else
        case "$pm" in
            apt) asset_name="sounddeck_${ver}_amd64.deb" ;;
            dnf|zypper) asset_name="sounddeck-${ver}-1.x86_64.rpm" ;;
            *) asset_name="sounddeck-${ver}-Linux.tar.gz" ;;
        esac
    fi
    local asset_url="${dl_base}/${asset_name}"

    if [[ "$DRY_RUN" == true ]]; then
        log_info "[dry-run] Release: ${tag} | Distro PM: ${pm} | User mode: ${USER_MODE} | AppImage: ${APPIMAGE_MODE}"
        echo "[dry-run] download ${sums_url}"
        echo "[dry-run] download ${asset_url} && sha256sum verify"
        if [[ "$APPIMAGE_MODE" == true ]]; then
            echo "[dry-run] install ${asset_name} -> ${prefix}/bin/SoundDeck.AppImage"
        elif [[ "$USER_MODE" == true ]]; then
            echo "[dry-run] extract ${asset_name} -> ${HOME}/.local/bin + ~/.local/share"
        else
            case "$pm" in
                apt) echo "[dry-run] sudo apt-get update && sudo apt-get install -y /tmp/${asset_name}" ;;
                dnf) echo "[dry-run] sudo dnf install -y /tmp/${asset_name}" ;;
                zypper) echo "[dry-run] sudo zypper install -y --allow-unsigned-rpm /tmp/${asset_name}" ;;
                *) echo "[dry-run] extract ${asset_name} -> ${prefix}" ;;
            esac
        fi
        post_install_setup "$prefix"
        exit 0
    fi

    local work_tmp
    work_tmp="$(mktemp -d)"
    trap 'rm -rf "${work_tmp:-}"' EXIT

    log_info "Downloading SoundDeck ${tag} (${asset_name})..."
    fetch_url "$sums_url" "$work_tmp/SHA256SUMS.txt"
    fetch_url "$asset_url" "$work_tmp/${asset_name}"
    verify_checksum "$work_tmp/SHA256SUMS.txt" "$work_tmp/${asset_name}"

    if [[ "$APPIMAGE_MODE" == true ]]; then
        local target_bin="${prefix}/bin/SoundDeck.AppImage"
        if [[ "$USER_MODE" == true ]]; then
            run_cmd mkdir -p "${prefix}/bin"
            run_cmd install -m 755 "$work_tmp/${asset_name}" "$target_bin"
            run_cmd ln -sf "$target_bin" "${prefix}/bin/sounddeck-ui"
            run_cmd ln -sf "$target_bin" "${prefix}/bin/sounddeck"
        else
            run_sudo mkdir -p "${prefix}/bin"
            run_sudo install -m 755 "$work_tmp/${asset_name}" "$target_bin"
            run_sudo ln -sf "$target_bin" "${prefix}/bin/sounddeck-ui"
            run_sudo ln -sf "$target_bin" "${prefix}/bin/sounddeck"
        fi
        log_ok "Installed SoundDeck AppImage -> ${target_bin}"
        return 0
    fi

    if [[ "$USER_MODE" == true ]]; then
        install_from_tarball "$work_tmp/${asset_name}" "$prefix"
    else
        case "$pm" in
            apt)
                run_sudo rm -f /usr/local/bin/sounddeck /usr/local/bin/sounddeckd /usr/local/bin/sounddeck-ui
                run_sudo apt-get update
                run_sudo apt-get install -y "$work_tmp/${asset_name}"
                ;;
            dnf)
                run_sudo rm -f /usr/local/bin/sounddeck /usr/local/bin/sounddeckd /usr/local/bin/sounddeck-ui
                run_sudo dnf install -y "$work_tmp/${asset_name}"
                ;;
            zypper)
                run_sudo rm -f /usr/local/bin/sounddeck /usr/local/bin/sounddeckd /usr/local/bin/sounddeck-ui
                run_sudo zypper install -y --allow-unsigned-rpm "$work_tmp/${asset_name}"
                ;;
            *)
                install_from_tarball "$work_tmp/${asset_name}" "$prefix"
                ;;
        esac
    fi

    post_install_setup "$prefix"
}

main "$@"
