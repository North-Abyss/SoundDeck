# 🎨 Universal UI Theme Template Guide

> **Canonical UI Theme Repository:** [North-Abyss/ui-themes](https://github.com/North-Abyss/ui-themes)
> **Live Showcase & UI Studio:** [https://north-abyss.github.io/ui-themes/](https://north-abyss.github.io/ui-themes/)
> **Local Workspace Target:** [src/themes/README.md](../../src/themes/README.md) │ **Architecture:** [src/ARCHITECTURE.md](../../src/ARCHITECTURE.md)

---

## 1. Why UI Themes Live Externally

To keep **PT** clean, fast to index, and low-token for AI agents, the full multi-preset CSS library and interactive HTML studio are hosted in **[North-Abyss/ui-themes](https://github.com/North-Abyss/ui-themes)** (`Public UI Template of PT`).

- **34 Production Presets:** Complete Morphisms suite (*Material 3, Minimal 2D Mono, Glassmorphism 2.0, Claymorphism 3D, Neo-Brutalism, Neumorphism, Skeuomorphism, Spatial visionOS 2.0, Vaporwave, E-Ink, Swiss Modernism, Papercraft, Frutiger Aero, Retro 90s, Aurora Mesh, OLED Black, Phosphor CRT*) + 8 Developer Syntax schemes (*Nord Frost, GitHub Dark, VS Code Dark+, Tokyo Night, Catppuccin Mocha, Dracula, One Dark Pro, Solarized Dark*).
- **11 Swappable Palettes:** Instant palette overlays from Linear, Stripe, Vercel, Supabase, Notion, Raycast, ChatGPT, Figma, Spotify, Discord, and Resurrect-64.
- **Zero Build Dependencies:** Standard CSS custom properties triggered by `<html data-theme="...">`.

See the authoritative catalog in [North-Abyss/ui-themes — THEMES_AND_PALETTES.md](https://github.com/North-Abyss/ui-themes/blob/main/docs/THEMES_AND_PALETTES.md).

---

## 2. How to Use in a PT Project

### Option A — CDN Import (Zero Local Bloat)
```html
<link rel="stylesheet" href="https://cdn.jsdelivr.net/gh/North-Abyss/ui-themes@main/dist/universal-themes.min.css">
<html data-theme="material3">
```

### Option B — Sync Modular Presets Into `src/themes/`
```bash
curl -fsSL https://raw.githubusercontent.com/North-Abyss/ui-themes/main/sync-ui-themes.sh | bash -s -- --dest src/themes
```

### Option C — Project Design Token Contract
Keep all UI styling inside `src/themes/` (`tokens/`, `semantic/`, `components/`) with **zero inline hex codes or hardcoded pixel shadows** inside `src/frontend/` (enforced by `./run.sh --audit` via `scripts/dev/verify_code_rules.py`).
