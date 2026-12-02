(function () {
  const root = document.documentElement;
  const menuBtn = document.getElementById("menu-toggle");
  const sidebar = document.getElementById("docs-sidebar");
  const backdrop = document.getElementById("drawer-backdrop");
  const themeToggle = document.querySelector(".theme-toggle");

  const FLAVORS = [
    { id: "pulse", label: "Pulse", swatch: "#38bdf8", title: "PipeWire Pulse (Obsidian + Cyan)" },
    { id: "yaru", label: "Yaru", swatch: "#e95420", title: "GNOME Yaru (Ubuntu Orange + Blue)" },
    { id: "tokyo", label: "Tokyo", swatch: "#bb9af7", title: "Tokyo Night (Midnight + Violet)" },
    { id: "daylight", label: "Light", swatch: "#2563eb", title: "Daylight (Crisp Light + Cobalt)" }
  ];

  const LEGACY_MAP = {
    "mono-dark": "pulse",
    "mono-light": "daylight"
  };

  let audioCtx = null;
  function playSoftTick(freq) {
    try {
      const Ctx = window.AudioContext || window.webkitAudioContext;
      if (!Ctx) return;
      if (!audioCtx) audioCtx = new Ctx();
      if (audioCtx.state === "suspended") audioCtx.resume();
      const now = audioCtx.currentTime;
      const osc = audioCtx.createOscillator();
      const gain = audioCtx.createGain();
      osc.type = "sine";
      osc.frequency.setValueAtTime(freq || 540, now);
      osc.frequency.exponentialRampToValueAtTime((freq || 540) * 1.25, now + 0.045);
      gain.gain.setValueAtTime(0.035, now);
      gain.gain.exponentialRampToValueAtTime(0.0001, now + 0.055);
      osc.connect(gain);
      gain.connect(audioCtx.destination);
      osc.start(now);
      osc.stop(now + 0.06);
    } catch (_err) {
      /* AudioContext unavailable or blocked by autoplay policy */
    }
  }

  function normalizeTheme(theme) {
    if (!theme) return "pulse";
    const mapped = LEGACY_MAP[theme] || theme;
    return FLAVORS.some((f) => f.id === mapped) ? mapped : "pulse";
  }

  function setTheme(theme, playSound) {
    const active = normalizeTheme(theme);
    root.setAttribute("data-theme", active);
    localStorage.setItem("sounddeck-site-theme", active);
    if (themeToggle) {
      const btns = themeToggle.querySelectorAll(".flavor-btn");
      btns.forEach(function (btn) {
        const match = btn.getAttribute("data-flavor") === active;
        btn.classList.toggle("active", match);
        btn.setAttribute("aria-pressed", match ? "true" : "false");
      });
    }
    if (playSound) playSoftTick(active === "daylight" ? 660 : 520);
  }

  if (themeToggle) {
    themeToggle.setAttribute("aria-label", "Theme Flavor");
    themeToggle.innerHTML = "";
    FLAVORS.forEach(function (flavor) {
      const btn = document.createElement("button");
      btn.type = "button";
      btn.className = "flavor-btn";
      btn.setAttribute("data-flavor", flavor.id);
      btn.setAttribute("title", flavor.title);
      btn.setAttribute("aria-pressed", "false");

      const dot = document.createElement("span");
      dot.className = "flavor-swatch";
      dot.style.background = flavor.swatch;

      const text = document.createElement("span");
      text.textContent = flavor.label;

      btn.appendChild(dot);
      btn.appendChild(text);
      btn.addEventListener("click", function () {
        setTheme(flavor.id, true);
      });
      themeToggle.appendChild(btn);
    });
  }

  const savedTheme = localStorage.getItem("sounddeck-site-theme");
  setTheme(savedTheme, false);

  /* Responsive Drawer Navigation */
  function setDrawer(open) {
    if (!sidebar || !backdrop || !menuBtn) return;
    sidebar.classList.toggle("open", open);
    backdrop.classList.toggle("open", open);
    menuBtn.setAttribute("aria-expanded", open ? "true" : "false");
  }

  if (menuBtn && sidebar && backdrop) {
    menuBtn.addEventListener("click", function () {
      setDrawer(!sidebar.classList.contains("open"));
    });
    backdrop.addEventListener("click", function () {
      setDrawer(false);
    });
    document.addEventListener("keydown", function (ev) {
      if (ev.key === "Escape") setDrawer(false);
    });
  }

  /* Overview Installer Mode Presets */
  const installCmd = document.getElementById("install-cmd");
  const installHint = document.getElementById("install-hint");
  document.querySelectorAll(".mode-chip").forEach(function (chip) {
    chip.addEventListener("click", function () {
      document.querySelectorAll(".mode-chip").forEach(function (c) {
        c.classList.remove("active");
      });
      chip.classList.add("active");
      if (installCmd && chip.dataset.cmd) {
        installCmd.textContent = chip.dataset.cmd;
      }
      if (installHint && chip.dataset.hint) {
        installHint.textContent = chip.dataset.hint;
      }
    });
  });

  /* Generic Copy-to-Clipboard Buttons */
  document.querySelectorAll("[data-copy-target]").forEach(function (btn) {
    btn.addEventListener("click", function () {
      const targetId = btn.getAttribute("data-copy-target");
      const targetEl = targetId ? document.getElementById(targetId) : null;
      const text = targetEl ? (targetEl.textContent || "").trim() : "";
      if (!text) return;
      if (navigator.clipboard && navigator.clipboard.writeText) {
        navigator.clipboard.writeText(text).then(function () {
          const prev = btn.textContent;
          btn.textContent = "Copied!";
          setTimeout(function () {
            btn.textContent = prev || "Copy";
          }, 1500);
        });
      }
    });
  });

  /* Screenshot Tabs & Distro Tabs */
  document.querySelectorAll("[data-tab-group]").forEach(function (btn) {
    btn.addEventListener("click", function () {
      const group = btn.getAttribute("data-tab-group");
      const target = btn.getAttribute("data-tab-target");
      if (!group || !target) return;

      document
        .querySelectorAll('[data-tab-group="' + group + '"]')
        .forEach(function (other) {
          const active = other === btn;
          other.classList.toggle("active", active);
          other.setAttribute("aria-selected", active ? "true" : "false");
        });

      document
        .querySelectorAll('[data-panel-group="' + group + '"]')
        .forEach(function (panel) {
          panel.classList.toggle("active", panel.id === target);
        });
    });
  });

  /* Install Page Flag Builder */
  const builderFlags = document.querySelectorAll("[data-install-flag]");
  const builtCmd = document.getElementById("built-install-cmd");
  function updateInstallBuilder() {
    if (!builtCmd) return;
    const flags = [];
    builderFlags.forEach(function (el) {
      if (el instanceof HTMLInputElement && el.checked) {
        const val = el.getAttribute("data-install-flag");
        if (val) flags.push(val);
      }
    });
    const base =
      "curl -fsSL https://north-abyss.github.io/SoundDeck/install.sh | bash";
    builtCmd.textContent = flags.length
      ? base + " -s -- " + flags.join(" ")
      : base;
  }
  builderFlags.forEach(function (el) {
    el.addEventListener("change", updateInstallBuilder);
  });

  /* Routing Page Multi-Output Delay Helper */
  const btDelayRange = document.getElementById("bt-delay-range");
  const btDelayOut = document.getElementById("bt-delay-readout");
  const btCmdOut = document.getElementById("bt-delay-cmd");
  function updateDelayHelper() {
    if (!(btDelayRange instanceof HTMLInputElement) || !btDelayOut || !btCmdOut)
      return;
    const ms = parseInt(btDelayRange.value, 10) || 0;
    btDelayOut.textContent = ms + " ms";
    btCmdOut.textContent =
      "sounddeck multi alsa_output.pci-0000_00_1f.3.analog-stereo:" +
      ms +
      " bluez_output.41:42:A1:23:DE:57:0";
  }
  if (btDelayRange) {
    btDelayRange.addEventListener("input", updateDelayHelper);
    updateDelayHelper();
  }
})();
