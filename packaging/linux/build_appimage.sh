#!/usr/bin/env bash
# ==============================================================================
# Build a portable SoundDeck AppImage (with embedded sounddeck.svg icon)
# Outputs: dist/SoundDeck-<version>-x86_64.AppImage
# ==============================================================================
set -euo pipefail

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
cd "$PROJECT_ROOT"

ARCH="$(uname -m)"
if [[ "$ARCH" != "x86_64" ]]; then
    echo "AppImage builder currently targets x86_64 (detected: $ARCH)" >&2
    exit 1
fi

VER="$(grep -oE 'project\(sounddeck VERSION [0-9]+\.[0-9]+\.[0-9]+' CMakeLists.txt | awk '{print $3}')"
VER="${VER:-1.1.1}"

cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"

APPDIR="$PROJECT_ROOT/workspace/tmp/AppDir"
rm -rf "$APPDIR"
mkdir -p "$APPDIR" dist

cmake --install build --prefix "$APPDIR/usr"

# AppImage spec requires .desktop and PNG .DirIcon (plus SVG icon) at AppDir root
cp -f packaging/linux/sounddeck.desktop "$APPDIR/sounddeck.desktop"
cp -f packaging/linux/sounddeck.svg "$APPDIR/sounddeck.svg"
cp -f packaging/linux/sounddeck.svg "$APPDIR/com.sounddeck.App.svg"
if command -v rsvg-convert >/dev/null 2>&1; then
    rsvg-convert -w 256 -h 256 packaging/linux/sounddeck.svg -o "$APPDIR/sounddeck.png"
    ln -sf sounddeck.png "$APPDIR/.DirIcon"
elif python3 -c "import gi; gi.require_version('GdkPixbuf', '2.0'); from gi.repository import GdkPixbuf; pb = GdkPixbuf.Pixbuf.new_from_file_at_scale('packaging/linux/sounddeck.svg', 256, 256, True); pb.savev('$APPDIR/sounddeck.png', 'png', [], [])" 2>/dev/null; then
    ln -sf sounddeck.png "$APPDIR/.DirIcon"
fi

cat > "$APPDIR/AppRun" <<'EOF'
#!/usr/bin/env bash
set -e
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export PATH="${HERE}/usr/bin:${PATH}"
export XDG_DATA_DIRS="${HERE}/usr/share:${XDG_DATA_DIRS:-/usr/local/share:/usr/share}"
"${HERE}/usr/bin/sounddeckd" --ensure >/dev/null 2>&1 || true
if [[ "$(basename "$0")" == "sounddeck" ]]; then
    exec "${HERE}/usr/bin/sounddeck" "$@"
fi
exec "${HERE}/usr/bin/sounddeck-ui" "$@"
EOF
chmod +x "$APPDIR/AppRun"

TOOL_BIN="$(command -v appimagetool || true)"
if [[ -z "$TOOL_BIN" ]]; then
    TOOL_BIN="$PROJECT_ROOT/workspace/tmp/appimagetool-x86_64.AppImage"
    if [[ ! -x "$TOOL_BIN" ]]; then
        curl -fsSL -o "$TOOL_BIN" \
            "https://github.com/AppImage/appimagetool/releases/download/continuous/appimagetool-x86_64.AppImage"
        chmod +x "$TOOL_BIN"
    fi
fi

OUT_IMG="$PROJECT_ROOT/dist/SoundDeck-${VER}-x86_64.AppImage"
ARCH=x86_64 APPIMAGE_EXTRACT_AND_RUN=1 "$TOOL_BIN" "$APPDIR" "$OUT_IMG"
chmod +x "$OUT_IMG"
echo "✔ AppImage created: $OUT_IMG"
