#!/usr/bin/env bash

# ==============================================================================
# Autonomous Browser & Web Verification Helper
# Tests web endpoints, verifies HTTP responses, and captures screenshots + slim
# error logs strictly inside workspace/audit/ to prevent LLM token floods.
# ==============================================================================

set -e

URL="${1:-http://localhost:8080}"
AUDIT_DIR="workspace/audit"
CONSOLE_LOG="$AUDIT_DIR/web_console.log"
mkdir -p "$AUDIT_DIR"

echo "🌐 Verifying web application at $URL..."

# 1. Basic HTTP Health Check
HTTP_STATUS=$(curl -s -o /dev/null -w "%{http_code}" "$URL" || echo "000")

if [[ "$HTTP_STATUS" =~ ^(200|301|302|304)$ ]]; then
    echo "✅ HTTP Connection Successful (Status: $HTTP_STATUS)"
else
    echo "❌ Web server not reachable or returned error status: $HTTP_STATUS"
    exit 1
fi

# 2. Check for Playwright / Headless Browser
if python3 -c "import playwright" 2>/dev/null; then
    echo "🚀 Running Playwright browser validation..."
    python3 - <<EOF
import sys
from playwright.sync_api import sync_playwright

url = "$URL"
screenshot_path = "$AUDIT_DIR/browser_screenshot.png"
log_path = "$CONSOLE_LOG"

with sync_playwright() as p:
    browser = p.chromium.launch(headless=True)
    page = browser.new_page(viewport={"width": 1280, "height": 720})
    errors = []
    page.on("pageerror", lambda err: errors.append(f"[pageerror] {err}"))
    page.on("console", lambda msg: errors.append(f"[{msg.type}] {msg.text}") if msg.type == "error" else None)

    page.goto(url, wait_until="networkidle")
    page.screenshot(path=screenshot_path)
    title = page.title()
    print(f"📄 Page Title: {title}")
    browser.close()

unique_errors = list(dict.fromkeys(errors))
with open(log_path, "w", encoding="utf-8") as fh:
    fh.write("\n".join(unique_errors) + ("\n" if unique_errors else ""))

if unique_errors:
    print(f"⚠️  {len(unique_errors)} console/page error(s) detected (saved to {log_path}):")
    for line in unique_errors[:5]:
        print(f"   - {line[:220]}")
    if len(unique_errors) > 5:
        print(f"   ... ({len(unique_errors) - 5} more in {log_path})")
    sys.exit(1)

print(f"📸 Screenshot captured: {screenshot_path}")
print("✅ Zero browser console errors!")
EOF
else
    # Fallback to curl HTML sanity check
    echo "ℹ️  Playwright not installed. Performing HTML structure verification..."
    curl -s "$URL" > "$AUDIT_DIR/page_dump.html"
    if grep -q -i "<html" "$AUDIT_DIR/page_dump.html"; then
        echo "✅ Valid HTML document structure verified (saved to $AUDIT_DIR/page_dump.html)."
    else
        echo "⚠️  Response received but does not contain valid HTML."
    fi
fi
