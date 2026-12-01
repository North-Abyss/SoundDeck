(function () {
  const root = document.documentElement;
  const btnLight = document.getElementById("btn-light");
  const btnDark = document.getElementById("btn-dark");
  const installCmd = document.getElementById("install-cmd");
  const installHint = document.getElementById("install-hint");
  const copyBtn = document.getElementById("copy-install");

  function setTheme(theme) {
    root.setAttribute("data-theme", theme);
    localStorage.setItem("sounddeck-site-theme", theme);
    const isLight = theme === "airflow-light";
    if (btnLight) btnLight.classList.toggle("active", isLight);
    if (btnDark) btnDark.classList.toggle("active", !isLight);
  }

  const savedTheme = localStorage.getItem("sounddeck-site-theme");
  if (savedTheme === "airflow-light" || savedTheme === "airflow-dark") {
    setTheme(savedTheme);
  } else {
    setTheme("airflow-dark");
  }

  if (btnLight) {
    btnLight.addEventListener("click", function () {
      setTheme("airflow-light");
    });
  }
  if (btnDark) {
    btnDark.addEventListener("click", function () {
      setTheme("airflow-dark");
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

  document.querySelectorAll(".shot-tab").forEach(function (tab) {
    tab.addEventListener("click", function () {
      const shot = tab.dataset.shot;
      document.querySelectorAll(".shot-tab").forEach(function (t) {
        const active = t === tab;
        t.classList.toggle("active", active);
        t.setAttribute("aria-selected", active ? "true" : "false");
      });
      document.querySelectorAll(".shot-figure").forEach(function (fig) {
        fig.classList.toggle("active", fig.id === "shot-" + shot);
      });
    });
  });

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
