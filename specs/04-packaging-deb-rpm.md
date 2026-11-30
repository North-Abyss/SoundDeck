# Spec 04: Linux Packaging (.deb / .rpm) & Desktop Integration

## 1. Scope & Target Files
- `CMakeLists.txt`
- `packaging/linux/sounddeck.desktop`
- `packaging/linux/sounddeckd.service`
- `run.sh`

## 2. Packaging Layout
- Install targets under `CMAKE_INSTALL_PREFIX` (`/usr`):
  - `bin/sounddeckd`
  - `bin/sounddeck`
  - `bin/sounddeck-ui`
  - `share/sounddeck/gtk_semantic.css`
  - `share/applications/sounddeck.desktop`
  - `lib/systemd/user/sounddeckd.service`
- `CPack` configuration:
  - Package name: `sounddeck`, version from `VERSION` (`0.1.0`), arch `amd64`/`x86_64`.
  - Debian dependencies: `libgtk-3-0, pipewire-bin, wireplumber, pulseaudio-utils`.
  - RPM dependencies: `gtk3, pipewire-utils, wireplumber, pulseaudio-utils`.
- `./run.sh --package linux` builds `Release` binaries and outputs `dist/sounddeck_0.1.0_amd64.deb` (plus `.rpm` when `rpmbuild` is installed, ready for GitHub Actions CI/CD).

## 3. Verification Commands
```bash
./run.sh --test
./run.sh --build
./run.sh --package linux
dpkg-deb -I dist/sounddeck_*.deb
./run.sh --audit
```
