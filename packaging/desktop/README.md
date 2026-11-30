# Desktop Application Packaging (Tauri v2)

> **Standard Harness:** Native cross-platform desktop compilation for the Universal PT Template.  
> **Target Engine:** [Tauri v2](https://v2.tauri.app/) (Lightweight native webview, ~10 MB binary, ~40 MB RAM).

---

## 1. Architectural Separation

The PT template strictly isolates user-facing web logic from platform packaging:

```text
PT/
├── src/
│   ├── frontend/              # Primary web SPA / UI components
│   └── themes/                # Design tokens & CSS
├── dist/                      # Compiled frontend distribution (produced by ./run.sh --build)
└── packaging/
    └── desktop/               # Standalone desktop packaging harness (Tauri v2)
        ├── README.md          # This documentation
        ├── tauri.conf.json    # Tauri configuration (pointing frontendDist to ../../dist)
        ├── capabilities/      # Tauri v2 granular security permissions
        │   └── default.json
        └── src-tauri/         # Rust native application shell
            ├── Cargo.toml
            └── src/
                ├── lib.rs     # Cross-platform logic (desktop + mobile entry)
                └── main.rs    # Desktop entry point
```

**Boundary Rules:**
- `src/frontend/` must never import Rust crates or desktop-specific code directly.
- `packaging/desktop/` consumes the built web distribution in `../../dist`.

---

## 2. Prerequisites

### Universal:
- [Rust](https://rustup.rs/) (stable toolchain)
- Node.js (or project frontend build tools)

### Linux (Ubuntu / Debian):
```bash
sudo apt update
sudo apt install -y \
  libwebkit2gtk-4.1-dev \
  build-essential \
  curl \
  wget \
  file \
  libxdo-dev \
  libssl-dev \
  libayatana-appindicator3-dev \
  librsvg2-dev
```

### macOS:
- Xcode Command Line Tools: `xcode-select --install`

### Windows:
- Microsoft Visual Studio C++ Build Tools
- WebView2 Runtime (pre-installed on Windows 10/11)

---

## 3. Usage & Compilation Commands

### Running Locally with PT Runner:
```bash
# Bundle web assets and compile local desktop binary:
./run.sh --package desktop

# Package pure web distribution:
./run.sh --package web
```

### Direct Tauri CLI Usage (Inside `packaging/desktop/`):
```bash
# Initialize templates (first time setup):
cp tauri.conf.json.template tauri.conf.json
cp capabilities/default.json.template capabilities/default.json
cp src-tauri/Cargo.toml.template src-tauri/Cargo.toml
cp src-tauri/src/lib.rs.template src-tauri/src/lib.rs
cp src-tauri/src/main.rs.template src-tauri/src/main.rs

# Run in live desktop development mode:
cargo tauri dev

# Build production desktop installers (.deb, .AppImage, .msi, .dmg):
cargo tauri build
```

---

## 4. Security & Capabilities in Tauri v2

Tauri v2 introduces capability-based access control. Permissions are declared in `capabilities/default.json`:
- Granular permissions prevent unauthorized file system or shell execution.
- Window controls, menus, and notifications must be explicitly allowed.

---

## 5. Automated CI/CD Desktop Releases

Multi-platform builds and releases are automated via GitHub Actions:
- Template: `config/ci/desktop-release.yml`
- Triggers on semantic version tags (`git tag v1.0.0 && git push origin v1.0.0`).
- Produces signed release installers and generates `latest.json` for OTA updates.
