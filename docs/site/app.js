(function () {
  const root = document.documentElement;
  const themeBtn = document.getElementById("theme-toggle");
  const installCmd = document.getElementById("install-cmd");
  const installHint = document.getElementById("install-hint");
  const copyBtn = document.getElementById("copy-install");

  const savedTheme = localStorage.getItem("sounddeck-site-theme");
  if (savedTheme === "sounddeck-clay-light" || savedTheme === "sounddeck-clay-dark") {
    root.setAttribute("data-theme", savedTheme);
  }

  function syncThemeLabel() {
    if (!themeBtn) return;
    const isLight = root.getAttribute("data-theme") === "sounddeck-clay-light";
    themeBtn.textContent = isLight ? "Dark Theme" : "Light Theme";
  }
  syncThemeLabel();

  if (themeBtn) {
    themeBtn.addEventListener("click", function () {
      const next =
        root.getAttribute("data-theme") === "sounddeck-clay-light"
          ? "sounddeck-clay-dark"
          : "sounddeck-clay-light";
      root.setAttribute("data-theme", next);
      localStorage.setItem("sounddeck-site-theme", next);
      syncThemeLabel();
    });
  }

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

  if (copyBtn && installCmd) {
    copyBtn.addEventListener("click", function () {
      const text = installCmd.textContent || "";
      if (navigator.clipboard && navigator.clipboard.writeText) {
        navigator.clipboard.writeText(text).then(function () {
          copyBtn.textContent = "Copied!";
          setTimeout(function () {
            copyBtn.textContent = "Copy";
          }, 1600);
        });
      }
    });
  }

  document.querySelectorAll(".tab-btn").forEach(function (tab) {
    tab.addEventListener("click", function () {
      const target = tab.dataset.tab;
      document.querySelectorAll(".tab-btn").forEach(function (b) {
        b.setAttribute("aria-selected", b === tab ? "true" : "false");
      });
      document.querySelectorAll(".distro-panel").forEach(function (panel) {
        panel.classList.toggle("active", panel.id === "tab-" + target);
      });
    });
  });
})();
