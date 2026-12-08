(function () {
  "use strict";

  const dialog = document.getElementById("chart-lightbox");
  if (typeof dialog?.showModal !== "function" || typeof dialog.close !== "function") return;

  const image = dialog.querySelector("#lightbox-img");
  const caption = dialog.querySelector("#lightbox-caption");
  if (!image || !caption) return;

  const title = dialog.querySelector("#lightbox-title");
  const rawLink = dialog.querySelector("#lightbox-download");

  function openChart({ src, alt, captionText, titleText }) {
    image.src = src;
    image.alt = alt;
    caption.textContent = captionText;
    if (title) title.textContent = titleText;
    if (rawLink) rawLink.href = src;
    dialog.showModal();
  }

  for (const link of document.querySelectorAll("figure.chart-figure a.chart-trigger")) {
    link.addEventListener("click", (event) => {
      if (event.defaultPrevented || event.button !== 0 || event.metaKey ||
          event.ctrlKey || event.shiftKey || event.altKey) return;

      const chart = link.querySelector("img");
      const src = chart?.currentSrc || chart?.getAttribute("src");
      if (!src) return;

      const figureCaption = link.closest("figure")?.querySelector("figcaption");
      event.preventDefault();
      openChart({ src, alt: chart.alt, captionText: figureCaption?.textContent ?? "" });
    });
  }

  for (const button of document.querySelectorAll("button[data-lightbox-src]")) {
    button.addEventListener("click", () => {
      const src = button.getAttribute("data-lightbox-src");
      if (!src) return;

      const titleText = button.getAttribute("data-lightbox-title") || "Chart";
      const captionText = button.getAttribute("data-lightbox-caption") || "";
      openChart({ src, alt: titleText, captionText, titleText });
    });
  }

  dialog.querySelector("[data-lightbox-close]")?.addEventListener("click", () => dialog.close());

  const dismissOnSurface = dialog.hasAttribute("data-lightbox-dismiss-on-surface");
  if (dismissOnSurface || !("closedBy" in dialog)) {
    dialog.addEventListener("click", (event) => {
      if (event.target !== dialog) return;
      if (!dismissOnSurface) {
        const { left, top, right, bottom } = dialog.getBoundingClientRect();
        const { clientX, clientY } = event;
        if (left <= clientX && clientX <= right && top <= clientY && clientY <= bottom) return;
      }
      dialog.close();
    });
  }

  dialog.addEventListener("close", () => {
    if (!dialog.open) image.removeAttribute("src");
  });
})();
