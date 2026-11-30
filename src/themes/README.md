# 🎨 UI Themes & Design System (`src/themes/`)

The full UI theme suite lives in the dedicated public template repository **[North-Abyss/ui-themes](https://github.com/North-Abyss/ui-themes)** (**34 Vanilla CSS themes + 11 swappable palettes**, zero dependencies) so PT stays compact and lightweight.

- **Live UI Studio & Showcase:** [https://north-abyss.github.io/ui-themes/](https://north-abyss.github.io/ui-themes/)
- **Full Theme & Palette Catalog:** [THEMES_AND_PALETTES.md](https://github.com/North-Abyss/ui-themes/blob/main/docs/THEMES_AND_PALETTES.md) | [docs/guides/ui_theme_catalog.md](../../docs/guides/ui_theme_catalog.md)

## Quick Integration

1. **1-Line CDN:**
   ```html
   <link rel="stylesheet" href="https://cdn.jsdelivr.net/gh/North-Abyss/ui-themes@main/dist/universal-themes.min.css">
   <html data-theme="tokyo-night">
   ```
2. **Pull Local CSS Into `src/themes/`:**
   ```bash
   curl -fsSL https://raw.githubusercontent.com/North-Abyss/ui-themes/main/sync-ui-themes.sh | bash -s -- --dest src/themes
   ```
3. **App-Specific Tokens:** Place custom project tokens under `tokens/`, `semantic/`, and `components/` (see [src/ARCHITECTURE.md](../ARCHITECTURE.md)).
