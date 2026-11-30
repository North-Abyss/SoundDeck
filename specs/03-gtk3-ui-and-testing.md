# Spec 03: GNOME-Themed GTK3 UI & Automated Verification

## 1. Scope & Target Files
- `src/themes/tokens/gtk_semantic.css`
- `src/frontend/gui/ipc_client.h`, `src/frontend/gui/ipc_client.c`
- `src/frontend/gui/ui_window.h`, `src/frontend/gui/ui_window.c`, `src/frontend/gui/main_gui.c`
- `scripts/dev/verify_ui.sh`, `tests/e2e/test_ui_broadway_and_atspi.py`

## 2. Visual Design & GNOME Theme Fidelity
- Inherit system GTK3 theme (`Yaru-blue-dark` / `Adwaita` light & dark) via semantic CSS tokens only (`@theme_bg_color`, `@theme_base_color`, `@theme_fg_color`, `@theme_selected_bg_color`, `@borders` — zero hardcoded hex colors).
- Match GNOME desktop apps (Calculator / Calendar / Files):
  - `GtkHeaderBar` with centered `GtkStackSwitcher` pill tabs (`Apps & Routing`, `Multi-Output`, `Priority & Profiles`) + Refresh button.
  - Rounded surface cards (`.sounddeck-card`), crisp 12px/16px padding, subtle borders, and clean empty states.
- Three tabs:
  1. **Apps & Routing:** Playback streams & microphones with target sink `GtkComboBoxText`, mute toggle, `0–150%` `GtkScale`, and **Feedback Loopback** toggle + target selector.
  2. **Multi-Output:** Master enable switch, output checkboxes (`>= 2`), per-device `0–500 ms` delay `GtkScale` + `ms` badge.
  3. **Priority & Profiles:** Priority list with Up/Down + Apply Now, plus Scene Profiles list (Save with optional BT Auto-Apply device, Load, Delete).

## 3. Automated UI / UX Verification (`broadwayd` + `Atspi`)
- Every interactive widget sets a deterministic `gtk_widget_set_name()` & `AtkObject` accessible name (`tab-apps`, `tab-multi`, `tab-profiles`, `btn-refresh`, `switch-multi-enable`, etc.).
- `scripts/dev/verify_ui.sh` runs `sounddeck-ui` against a mock `sounddeckd` Unix socket server under `broadwayd :5 --port 8085` (`http://127.0.0.1:8085`) and verifies widget tree + tab switching via `Atspi 2.0` + Playwright screenshot capture.
