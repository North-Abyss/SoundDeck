(function () {
  const root = document.documentElement;
  const btnLight = document.getElementById("btn-light");
  const btnDark = document.getElementById("btn-dark");
  const menuBtn = document.getElementById("menu-toggle");
  const sidebar = document.getElementById("docs-sidebar");
  const backdrop = document.getElementById("drawer-backdrop");

  function setTheme(theme) {
    root.setAttribute("data-theme", theme);
    localStorage.setItem("sounddeck-site-theme", theme);
    const isLight = theme === "mono-light";
    if (btnLight) btnLight.classList.toggle("active", isLight);
    if (btnDark) btnDark.classList.toggle("active", !isLight);
  }

  const savedTheme = localStorage.getItem("sounddeck-site-theme");
  setTheme(savedTheme === "mono-light" ? "mono-light" : "mono-dark");

  if (btnLight) {
    btnLight.addEventListener("click", function () {
      setTheme("mono-light");
    });
  }
  if (btnDark) {
    btnDark.addEventListener("click", function () {
      setTheme("mono-dark");
    });
  }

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
