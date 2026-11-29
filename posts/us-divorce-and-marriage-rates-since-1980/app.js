(function () {
  "use strict";

  const DATA = window.MARRIAGE_DIVORCE_DATA;
  const CHARTS = window.MarriageDivorceCharts;

  // 1. Two-state dark-mode toggle (per modern-web-guidance dark-mode-toggle)
  function initThemeToggle() {
    const meta = document.querySelector('meta[name="color-scheme"]');
    const btn = document.getElementById("theme-toggle");
    if (!meta || !btn) return;

    const mql = window.matchMedia("(prefers-color-scheme: dark)");

    function syncFromStorage() {
      try {
        meta.content = localStorage.getItem("color-scheme") ?? "light dark";
      } catch {
        meta.content = "light dark";
      }
    }

    btn.addEventListener("click", () => {
      const systemDark = mql.matches;
      let stored = null;
      try {
        stored = localStorage.getItem("color-scheme");
      } catch {}
      const renderedDark = stored ? stored === "dark" : systemDark;
      const target = renderedDark ? "light" : "dark";
      const systemScheme = systemDark ? "dark" : "light";

      try {
        if (target === systemScheme) {
          localStorage.removeItem("color-scheme");
          meta.content = "light dark";
        } else {
          localStorage.setItem("color-scheme", target);
          meta.content = target;
        }
      } catch {
        meta.content = target;
      }
    });

    window.addEventListener("storage", (e) => {
      if (e.key === "color-scheme") syncFromStorage();
    });
  }

  // 2. Interactive SVG charts
  function initCharts() {
    if (!DATA || !CHARTS) return;

    const centuryHost = document.getElementById("chart-century");
    const markersCheck = document.getElementById("toggle-markers");
    function updateCentury() {
      const checked = document.querySelector('input[name="century-mode"]:checked');
      const mode = checked ? checked.value : "stacked";
      const showMarkers = markersCheck ? markersCheck.checked : true;
      if (markersCheck) {
        markersCheck.disabled = mode === "indexed";
      }
      CHARTS.renderCentury(centuryHost, DATA, { mode, showMarkers });
    }
    document.querySelectorAll('input[name="century-mode"]').forEach((el) => {
      el.addEventListener("change", updateCentury);
    });
    if (markersCheck) markersCheck.addEventListener("change", updateCentury);
    updateCentury();

    const refRatioHost = document.getElementById("chart-refined-ratio");
    if (refRatioHost) {
      function updateRefRatio() {
        const checked = document.querySelector('input[name="refined-ratio-mode"]:checked');
        CHARTS.renderRefinedRatio(refRatioHost, DATA, { mode: checked ? checked.value : "same-year" });
      }
      document.querySelectorAll('input[name="refined-ratio-mode"]').forEach((el) => {
        el.addEventListener("change", updateRefRatio);
      });
      updateRefRatio();
    }

    const phaseHost = document.getElementById("chart-phase-space");
    if (phaseHost) {
      CHARTS.renderPhaseSpace(phaseHost, DATA);
    }

    const acsHost = document.getElementById("chart-acs");
    function updateAcs() {
      const checked = document.querySelector('input[name="acs-group"]:checked');
      CHARTS.renderAcs(acsHost, DATA, { group: checked ? checked.value : "women" });
    }
    document.querySelectorAll('input[name="acs-group"]').forEach((el) => {
      el.addEventListener("change", updateAcs);
    });
    updateAcs();

    CHARTS.renderRatio(document.getElementById("chart-ratio"), DATA);

    const ageHost = document.getElementById("chart-age");
    function updateAge() {
      const checked = document.querySelector('input[name="age-group"]:checked');
      CHARTS.renderAge(ageHost, DATA, { group: checked ? checked.value : "total" });
    }
    document.querySelectorAll('input[name="age-group"]').forEach((el) => {
      el.addEventListener("change", updateAge);
    });
    updateAge();

    CHARTS.renderGray(document.getElementById("chart-gray"), DATA);

    const eduHost = document.getElementById("chart-education");
    function updateEdu() {
      const checked = document.querySelector('input[name="edu-sex"]:checked');
      CHARTS.renderEducation(eduHost, DATA, { sex: checked ? checked.value : "both" });
    }
    document.querySelectorAll('input[name="edu-sex"]').forEach((el) => {
      el.addEventListener("change", updateEdu);
    });
    updateEdu();

    CHARTS.renderCohen(document.getElementById("chart-cohen"), DATA);
  }

  // 3. Light-dismiss PNG lightbox dialog (with Safari fallback)
  function initLightbox() {
    const dialog = document.getElementById("chart-lightbox");
    const titleEl = document.getElementById("lightbox-title");
    const imgEl = document.getElementById("lightbox-img");
    const capEl = document.getElementById("lightbox-caption");
    const dlEl = document.getElementById("lightbox-download");
    if (!dialog || !imgEl) return;

    document.querySelectorAll("[data-lightbox-src]").forEach((btn) => {
      btn.addEventListener("click", () => {
        const src = btn.getAttribute("data-lightbox-src");
        const title = btn.getAttribute("data-lightbox-title") || "Chart";
        const caption = btn.getAttribute("data-lightbox-caption") || "";
        titleEl.textContent = title;
        imgEl.src = src;
        imgEl.alt = title;
        capEl.textContent = caption;
        if (dlEl) dlEl.href = src;
        dialog.showModal();
      });
    });

    if (!("closedBy" in HTMLDialogElement.prototype)) {
      dialog.addEventListener("click", (event) => {
        if (event.target !== dialog) return;
        const rect = dialog.getBoundingClientRect();
        const isDialogContent =
          rect.top <= event.clientY &&
          event.clientY <= rect.top + rect.height &&
          rect.left <= event.clientX &&
          event.clientX <= rect.left + rect.width;
        if (!isDialogContent) dialog.close();
      });
    }
  }

  // 4. Accordion Expand/Collapse All + toggle state sync
  function initAccordion() {
    const accordion = document.getElementById("evidence-accordion");
    if (!accordion) return;
    const toggleBtn = accordion.querySelector('[command="--toggle-all"]');

    function runToggleAll(targetAccordion, sourceBtn) {
      const expand = sourceBtn.getAttribute("aria-expanded") !== "true";
      for (const details of targetAccordion.querySelectorAll(":scope > details")) {
        details.open = expand;
      }
      sourceBtn.setAttribute("aria-expanded", String(expand));
    }

    document.addEventListener(
      "command",
      (event) => {
        if (event.command !== "--toggle-all" || !event.target) return;
        runToggleAll(event.target, event.source);
      },
      { capture: true }
    );

    if (!Object.hasOwn(HTMLButtonElement.prototype, "commandForElement") && toggleBtn) {
      toggleBtn.addEventListener("click", () => runToggleAll(accordion, toggleBtn));
    }

    document.addEventListener(
      "toggle",
      (event) => {
        if (!event.target.matches("#evidence-accordion > details") || !toggleBtn) return;
        const items = accordion.querySelectorAll(":scope > details");
        const allOpen = Array.prototype.every.call(items, (d) => d.open);
        toggleBtn.setAttribute("aria-expanded", String(allOpen));
      },
      { capture: true }
    );
  }

  document.addEventListener("DOMContentLoaded", () => {
    initThemeToggle();
    initCharts();
    initLightbox();
    initAccordion();
  });
})();
