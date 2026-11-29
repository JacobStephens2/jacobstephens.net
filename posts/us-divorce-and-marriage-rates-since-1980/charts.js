/* Pure vanilla SVG interactive chart builders (light/dark aware via CSS variables). */
(function (global) {
  "use strict";

  const NS = "http://www.w3.org/2000/svg";

  function el(tag, attrs, text) {
    const node = document.createElementNS(NS, tag);
    if (attrs) {
      for (const [k, v] of Object.entries(attrs)) {
        if (v !== null && v !== undefined) node.setAttribute(k, String(v));
      }
    }
    if (text !== undefined) node.textContent = String(text);
    return node;
  }

  function fmtNum(n) {
    return Number(n).toLocaleString("en-US");
  }

  function createTooltipManager() {
    const tip = document.getElementById("chart-tooltip");
    if (!tip) {
      return { show: function () {}, hide: function () {} };
    }
    function show(evt, html) {
      tip.innerHTML = html;
      tip.hidden = false;
      const pad = 12;
      let clientX = 0;
      let clientY = 0;
      if (evt && typeof evt.clientX === "number" && (evt.clientX || evt.clientY)) {
        clientX = evt.clientX;
        clientY = evt.clientY;
      } else if (evt && evt.target && evt.target.getBoundingClientRect) {
        const r = evt.target.getBoundingClientRect();
        clientX = r.left + r.width / 2;
        clientY = r.top;
      }
      const rect = tip.getBoundingClientRect();
      let left = clientX + 14;
      let top = clientY - rect.height - 12;
      if (left + rect.width + pad > window.innerWidth) {
        left = Math.max(pad, clientX - rect.width - 14);
      }
      if (top < pad) {
        top = Math.min(window.innerHeight - rect.height - pad, clientY + 18);
      }
      tip.style.left = `${left}px`;
      tip.style.top = `${top}px`;
    }
    function hide() {
      tip.hidden = true;
    }
    return { show, hide };
  }

  function bindHit(node, tipMgr, htmlBuilder) {
    node.classList.add("svg-hit");
    node.setAttribute("tabindex", "0");
    node.setAttribute("role", "graphics-symbol");
    node.addEventListener("pointerenter", (e) => tipMgr.show(e, htmlBuilder()));
    node.addEventListener("pointermove", (e) => tipMgr.show(e, htmlBuilder()));
    node.addEventListener("pointerleave", tipMgr.hide);
    node.addEventListener("focus", (e) => tipMgr.show(e, htmlBuilder()));
    node.addEventListener("blur", tipMgr.hide);
  }

  function linePath(points) {
    return points.map((p, i) => `${i === 0 ? "M" : "L"}${p[0].toFixed(2)},${p[1].toFixed(2)}`).join(" ");
  }

  function areaPath(upper, lower) {
    const rev = [...lower].reverse();
    return (
      upper.map((p, i) => `${i === 0 ? "M" : "L"}${p[0].toFixed(2)},${p[1].toFixed(2)}`).join(" ") +
      " " +
      rev.map((p) => `L${p[0].toFixed(2)},${p[1].toFixed(2)}`).join(" ") +
      " Z"
    );
  }

  function drawAxesGrid(svg, opts) {
    const { x0, x1, y0, y1, yTicks, xTicks, xScale, yScale, yLabel } = opts;
    for (const t of yTicks) {
      const y = yScale(t);
      svg.appendChild(el("line", { x1: x0, x2: x1, y1: y, y2: y, stroke: "var(--grid)", "stroke-width": 1 }));
      svg.appendChild(el("text", { x: x0 - 8, y: y + 4, "text-anchor": "end", class: "svg-tick" }, t));
    }
    svg.appendChild(el("line", { x1: x0, x2: x1, y1: y1, y2: y1, stroke: "var(--border)", "stroke-width": 1.2 }));
    svg.appendChild(el("line", { x1: x0, x2: x0, y1: y0, y2: y1, stroke: "var(--border)", "stroke-width": 1.2 }));
    for (const tx of xTicks) {
      const x = xScale(tx);
      svg.appendChild(el("line", { x1: x, x2: x, y1: y1, y2: y1 + 5, stroke: "var(--border)", "stroke-width": 1 }));
      svg.appendChild(el("text", { x, y: y1 + 18, "text-anchor": "middle", class: "svg-tick" }, tx));
    }
    if (yLabel) {
      svg.appendChild(
        el("text", {
          x: 16,
          y: (y0 + y1) / 2,
          transform: `rotate(-90 16 ${(y0 + y1) / 2})`,
          "text-anchor": "middle",
          class: "svg-axis-label",
        }, yLabel)
      );
    }
  }

  // 1. Century Chart (Stacked 1900-2024 OR Indexed 1970-2024)
  function renderCentury(container, data, opts) {
    const tipMgr = createTooltipManager();
    container.innerHTML = "";
    const mode = opts.mode || "stacked";
    const showMarkers = opts.showMarkers !== false;

    if (mode === "indexed") {
      const W = 980, H = 430;
      const x0 = 66, x1 = 760, y0 = 38, y1 = 376;
      const xScale = (yr) => x0 + ((yr - 1969) / (2025 - 1969)) * (x1 - x0);
      const yScale = (v) => y1 - ((v - 20) / (135 - 20)) * (y1 - y0);
      const svg = el("svg", { viewBox: `0 0 ${W} ${H}`, role: "img", "aria-label": "Refined marriage and divorce rates indexed to 1980 equals 100 from 1970 to 2024" });

      svg.appendChild(el("rect", { x: xScale(1990.5), y: y0, width: xScale(2007.5) - xScale(1990.5), height: y1 - y0, fill: "var(--gap-band)" }));
      svg.appendChild(el("text", { x: xScale(1999), y: y0 + 22, "text-anchor": "middle", class: "svg-muted", "font-style": "italic" }, "NCHS → ACS Data Break (1991/94–2007)"));

      drawAxesGrid(svg, {
        x0, x1, y0, y1,
        yTicks: [20, 40, 60, 80, 100, 120],
        xTicks: [1970, 1975, 1980, 1985, 1990, 1995, 2000, 2005, 2010, 2015, 2020, 2024],
        xScale, yScale, yLabel: "Index (1980 = 100)",
      });

      svg.appendChild(el("line", { x1: x0, x2: x1, y1: yScale(100), y2: yScale(100), stroke: "var(--ink-soft)", "stroke-dasharray": "5 4", "stroke-width": 1.2 }));
      svg.appendChild(el("text", { x: xScale(2008.5), y: yScale(100) - 6, class: "svg-muted" }, "1980 Baseline = 100"));

      const mPre = data.nchsMarriageAnnual.filter((d) => d.year >= 1970).map((d) => ({ year: d.year, rate: d.rate, idx: (100 * d.rate) / 61.4 }));
      const mPost = data.acsAnnual.map((d) => ({ year: d.year, rate: d.mar.women.rate, idx: (100 * d.mar.women.rate) / 61.4 }));
      const dPre = data.nchsDivorceAnnual.filter((d) => d.year >= 1970).map((d) => ({ year: d.year, rate: d.rate, idx: (100 * d.rate) / 22.6 }));
      const dPost = data.acsAnnual.map((d) => ({ year: d.year, rate: d.div.women.rate, idx: (100 * d.div.women.rate) / 22.6 }));

      svg.appendChild(el("path", { d: linePath(mPre.map((d) => [xScale(d.year), yScale(d.idx)])), fill: "none", stroke: "var(--marriage)", "stroke-width": 2.6 }));
      svg.appendChild(el("path", { d: linePath(mPost.map((d) => [xScale(d.year), yScale(d.idx)])), fill: "none", stroke: "var(--marriage)", "stroke-width": 2.6 }));
      svg.appendChild(el("path", { d: linePath(dPre.map((d) => [xScale(d.year), yScale(d.idx)])), fill: "none", stroke: "var(--divorce)", "stroke-width": 2.6 }));
      svg.appendChild(el("path", { d: linePath(dPost.map((d) => [xScale(d.year), yScale(d.idx)])), fill: "none", stroke: "var(--divorce)", "stroke-width": 2.6 }));

      const dEndX = xScale(2024) + 10;
      const dEndY = yScale(dPost[dPost.length - 1].idx);
      const dLabel = el("text", { x: dEndX, y: dEndY - 3, fill: "var(--divorce)", "font-size": 11.5, "font-weight": 700 });
      dLabel.appendChild(el("tspan", { x: dEndX, dy: "0" }, "Divorce: 62.8 (-37.2%)"));
      dLabel.appendChild(el("tspan", { x: dEndX, dy: "14", "font-size": 10.5, "font-weight": 600 }, "(14.2 / 1k married women)"));
      svg.appendChild(dLabel);

      const mEndX = xScale(2024) + 10;
      const mEndY = yScale(mPost[mPost.length - 1].idx);
      const mLabel = el("text", { x: mEndX, y: mEndY - 3, fill: "var(--marriage)", "font-size": 11.5, "font-weight": 700 });
      mLabel.appendChild(el("tspan", { x: mEndX, dy: "0" }, "Marriage: 50.8 (-49.2%)"));
      mLabel.appendChild(el("tspan", { x: mEndX, dy: "14", "font-size": 10.5, "font-weight": 600 }, "(31.2 / 1k unmarried women)"));
      svg.appendChild(mLabel);

      for (const pt of mPre.concat(mPost)) {
        const g = el("g");
        g.appendChild(el("circle", { cx: xScale(pt.year), cy: yScale(pt.idx), r: 8, fill: "transparent" }));
        g.appendChild(el("circle", { cx: xScale(pt.year), cy: yScale(pt.idx), r: pt.year === 1980 || pt.year === 2024 ? 4 : 2.5, fill: "var(--marriage)", class: "hit-dot" }));
        bindHit(g, tipMgr, () => `<strong>${pt.year} — Refined Marriage</strong>Rate: ${pt.rate.toFixed(1)} per 1,000 unmarried women<br>Index (1980=100): <b>${pt.idx.toFixed(1)}</b>`);
        svg.appendChild(g);
      }
      for (const pt of dPre.concat(dPost)) {
        const g = el("g");
        g.appendChild(el("circle", { cx: xScale(pt.year), cy: yScale(pt.idx), r: 8, fill: "transparent" }));
        g.appendChild(el("circle", { cx: xScale(pt.year), cy: yScale(pt.idx), r: pt.year === 1980 || pt.year === 2024 ? 4 : 2.5, fill: "var(--divorce)", class: "hit-dot" }));
        bindHit(g, tipMgr, () => `<strong>${pt.year} — Refined Divorce</strong>Rate: ${pt.rate.toFixed(1)} per 1,000 married women<br>Index (1980=100): <b>${pt.idx.toFixed(1)}</b>`);
        svg.appendChild(g);
      }
      container.appendChild(svg);
      return;
    }

    // Stacked mode (1900-2024)
    const W = 980, H = 560;
    const x0 = 66, x1 = 830;
    const xScale = (yr) => x0 + ((yr - 1898) / (2026 - 1898)) * (x1 - x0);
    const svg = el("svg", { viewBox: `0 0 ${W} ${H}`, role: "img", "aria-label": "U.S. refined marriage rate and refined divorce rate from 1900 to 2024" });

    // Top Panel (Marriage): y 42..255
    const ym0 = 42, ym1 = 252;
    const ymScale = (v) => ym1 - (v / 130) * (ym1 - ym0);
    // Bottom Panel (Divorce): y 312..516
    const yd0 = 312, yd1 = 516;
    const ydScale = (v) => yd1 - (v / 26) * (yd1 - yd0);

    // Gap shading
    svg.appendChild(el("rect", { x: xScale(1993.5), y: ym0, width: xScale(2007.5) - xScale(1993.5), height: ym1 - ym0, fill: "var(--gap-band)" }));
    svg.appendChild(el("rect", { x: xScale(1990.5), y: yd0, width: xScale(2007.5) - xScale(1990.5), height: yd1 - yd0, fill: "var(--gap-band)" }));
    svg.appendChild(el("text", { x: xScale(2000.5), y: ym0 + 24, "text-anchor": "middle", class: "svg-muted", "font-style": "italic" }, "NCHS → ACS Gap"));
    svg.appendChild(el("text", { x: xScale(1999), y: yd0 + 24, "text-anchor": "middle", class: "svg-muted", "font-style": "italic" }, "NCHS → ACS Gap"));

    // Historical vertical markers
    if (showMarkers) {
      const milestones = [
        [1946, "1946 WWII"],
        [1980, "1979–80 Peak"],
        [2008, "2008 ACS"],
        [2020, "2020 COVID"],
      ];
      for (const [yr, lbl] of milestones) {
        const xm = xScale(yr);
        svg.appendChild(el("line", { x1: xm, x2: xm, y1: ym0, y2: ym1, stroke: "var(--border)", "stroke-dasharray": "3 3", "stroke-width": 1 }));
        svg.appendChild(el("line", { x1: xm, x2: xm, y1: yd0, y2: yd1, stroke: "var(--border)", "stroke-dasharray": "3 3", "stroke-width": 1 }));
        svg.appendChild(el("text", { x: xm, y: ym0 - 6, "text-anchor": "middle", class: "svg-muted" }, lbl));
      }
    }

    const xTicks = [1900, 1910, 1920, 1930, 1940, 1950, 1960, 1970, 1980, 1990, 2000, 2010, 2020];
    drawAxesGrid(svg, { x0, x1, y0: ym0, y1: ym1, yTicks: [0, 30, 60, 90, 120], xTicks, xScale, yScale: ymScale, yLabel: "Marriage / 1k" });
    drawAxesGrid(svg, { x0, x1, y0: yd0, y1: yd1, yTicks: [0, 5, 10, 15, 20, 25], xTicks, xScale, yScale: ydScale, yLabel: "Divorce / 1k" });

    svg.appendChild(el("text", { x: x0, y: ym0 - 20, class: "svg-panel-title", fill: "var(--marriage)" }, "A. Refined Marriage Rate (per 1,000 unmarried women aged 15+)"));
    svg.appendChild(el("text", { x: x0, y: yd0 - 16, class: "svg-panel-title", fill: "var(--divorce)" }, "B. Refined Divorce Rate (per 1,000 married women aged 15+)"));

    // Marriage decennial dashed + annual NCHS + ACS MOE + ACS line
    const mDecPts = data.nchsMarriageDecennial.concat([data.nchsMarriageAnnual[0]]).map((d) => [xScale(d.year), ymScale(d.rate)]);
    svg.appendChild(el("path", { d: linePath(mDecPts), fill: "none", stroke: "var(--marriage)", "stroke-dasharray": "5 4", "stroke-width": 1.6 }));
    svg.appendChild(el("path", { d: linePath(data.nchsMarriageAnnual.map((d) => [xScale(d.year), ymScale(d.rate)])), fill: "none", stroke: "var(--marriage)", "stroke-width": 2.3 }));

    const mPre20 = data.acsAnnual.filter((d) => d.year < 2020);
    const mPost20 = data.acsAnnual.filter((d) => d.year > 2020);
    for (const seg of [mPre20, mPost20]) {
      const up = seg.map((d) => [xScale(d.year), ymScale(d.mar.women.rate + d.mar.women.moe)]);
      const lo = seg.map((d) => [xScale(d.year), ymScale(d.mar.women.rate - d.mar.women.moe)]);
      svg.appendChild(el("path", { d: areaPath(up, lo), fill: "var(--marriage-fill)" }));
    }
    svg.appendChild(el("path", { d: linePath(data.acsAnnual.map((d) => [xScale(d.year), ymScale(d.mar.women.rate)])), fill: "none", stroke: "var(--marriage)", "stroke-width": 2.4 }));

    // Divorce decennial dashed + annual NCHS + ACS MOE + ACS line
    const dDecPts = data.nchsDivorceDecennial.concat([data.nchsDivorceAnnual[0]]).map((d) => [xScale(d.year), ydScale(d.rate)]);
    svg.appendChild(el("path", { d: linePath(dDecPts), fill: "none", stroke: "var(--divorce)", "stroke-dasharray": "5 4", "stroke-width": 1.6 }));
    svg.appendChild(el("path", { d: linePath(data.nchsDivorceAnnual.map((d) => [xScale(d.year), ydScale(d.rate)])), fill: "none", stroke: "var(--divorce)", "stroke-width": 2.3 }));
    for (const seg of [mPre20, mPost20]) {
      const up = seg.map((d) => [xScale(d.year), ydScale(d.div.women.rate + d.div.women.moe)]);
      const lo = seg.map((d) => [xScale(d.year), ydScale(d.div.women.rate - d.div.women.moe)]);
      svg.appendChild(el("path", { d: areaPath(up, lo), fill: "var(--divorce-fill)" }));
    }
    svg.appendChild(el("path", { d: linePath(data.acsAnnual.map((d) => [xScale(d.year), ydScale(d.div.women.rate)])), fill: "none", stroke: "var(--divorce)", "stroke-width": 2.4 }));

    // End labels
    svg.appendChild(el("text", { x: xScale(2024) + 6, y: ymScale(31.2) + 4, fill: "var(--marriage)", "font-size": 11, "font-weight": 700 }, "31.2 (-49% vs. 1980)"));
    svg.appendChild(el("text", { x: xScale(2024) + 6, y: ydScale(14.2) + 4, fill: "var(--divorce)", "font-size": 11, "font-weight": 700 }, "14.2 (-37% vs. 1980)"));

    // Interactive points for Marriage
    const allM = [
      ...data.nchsMarriageDecennial.map((d) => ({ year: d.year, rate: d.rate, src: "NCHS Census year" })),
      ...data.nchsMarriageAnnual.map((d) => ({ year: d.year, rate: d.rate, src: d.provisional ? "NCHS (provisional)" : "NCHS Vital Statistics" })),
      ...data.acsAnnual.map((d) => ({ year: d.year, rate: d.mar.women.rate, moe: d.mar.women.moe, count: d.mar.women.count, src: d.expPums ? "2020 ACS Exp. PUMS" : "ACS 1-year (NCFMR)" })),
    ];
    for (const pt of allM) {
      const cx = xScale(pt.year), cy = ymScale(pt.rate);
      const g = el("g");
      g.appendChild(el("circle", { cx, cy, r: 7, fill: "transparent" }));
      const keyYr = [1900, 1920, 1946, 1970, 1980, 2008, 2020, 2024].includes(pt.year);
      g.appendChild(el("circle", {
        cx, cy, r: keyYr ? 3.5 : 1.8,
        fill: pt.year === 2020 ? "var(--surface)" : "var(--marriage)",
        stroke: "var(--marriage)", "stroke-width": pt.year === 2020 ? 1.8 : 0.8,
        class: "hit-dot",
      }));
      bindHit(g, tipMgr, () => {
        const moeTxt = pt.moe ? ` (±${pt.moe.toFixed(2)})` : "";
        const cntTxt = pt.count ? `<br>Women married: ${fmtNum(pt.count)}` : "";
        return `<strong>${pt.year} Refined Marriage Rate</strong><b>${pt.rate.toFixed(1)}</b>${moeTxt} per 1,000 unmarried women${cntTxt}<br><span style="opacity:.75">${pt.src}</span>`;
      });
      svg.appendChild(g);
    }

    // Interactive points for Divorce
    const allD = [
      ...data.nchsDivorceDecennial.map((d) => ({ year: d.year, rate: d.rate, src: "NCHS Census year" })),
      ...data.nchsDivorceAnnual.map((d) => ({ year: d.year, rate: d.rate, src: "NCHS Vital Statistics" })),
      ...data.acsAnnual.map((d) => ({ year: d.year, rate: d.div.women.rate, moe: d.div.women.moe, count: d.div.women.count, note: d.note, src: d.expPums ? "2020 ACS Exp. PUMS" : "ACS 1-year (NCFMR)" })),
    ];
    for (const pt of allD) {
      const cx = xScale(pt.year), cy = ydScale(pt.rate);
      const g = el("g");
      g.appendChild(el("circle", { cx, cy, r: 7, fill: "transparent" }));
      const keyYr = [1900, 1946, 1960, 1979, 1980, 2008, 2020, 2024].includes(pt.year);
      g.appendChild(el("circle", {
        cx, cy, r: keyYr ? 3.5 : 1.8,
        fill: pt.year === 2020 ? "var(--surface)" : "var(--divorce)",
        stroke: "var(--divorce)", "stroke-width": pt.year === 2020 ? 1.8 : 0.8,
        class: "hit-dot",
      }));
      bindHit(g, tipMgr, () => {
        const moeTxt = pt.moe ? ` (±${pt.moe.toFixed(2)})` : "";
        const cntTxt = pt.count ? `<br>Women divorced: ${fmtNum(pt.count)}` : "";
        const noteTxt = pt.note ? `<br><em>${pt.note}</em>` : "";
        return `<strong>${pt.year} Refined Divorce Rate</strong><b>${pt.rate.toFixed(1)}</b>${moeTxt} per 1,000 married women${cntTxt}${noteTxt}<br><span style="opacity:.75">${pt.src}</span>`;
      });
      svg.appendChild(g);
    }

    container.appendChild(svg);
  }

  // 2A. ACS 2008-2024 Refined Rates (Women / Men / Total)
  function renderAcs(container, data, opts) {
    const tipMgr = createTooltipManager();
    container.innerHTML = "";
    const grp = opts.group || "women";
    const W = 560, H = 370;
    const x0 = 56, x1 = 528, y0 = 32, y1 = 322;
    const xScale = (yr) => x0 + ((yr - 2007.5) / (2024.8 - 2007.5)) * (x1 - x0);
    const yScale = (v) => y1 - (v / 45) * (y1 - y0);
    const svg = el("svg", { viewBox: `0 0 ${W} ${H}`, role: "img", "aria-label": `Annual ACS refined marriage and divorce rates 2008 to 2024 for ${grp}` });

    drawAxesGrid(svg, {
      x0, x1, y0, y1,
      yTicks: [0, 10, 20, 30, 40],
      xTicks: [2008, 2010, 2012, 2014, 2016, 2018, 2020, 2022, 2024],
      xScale, yScale, yLabel: "Per 1,000 at risk",
    });

    const pre20 = data.acsAnnual.filter((d) => d.year < 2020);
    const post20 = data.acsAnnual.filter((d) => d.year > 2020);
    for (const [kind, col, fill] of [["mar", "var(--marriage)", "var(--marriage-fill)"], ["div", "var(--divorce)", "var(--divorce-fill)"]]) {
      for (const seg of [pre20, post20]) {
        const up = seg.map((d) => [xScale(d.year), yScale(d[kind][grp].rate + d[kind][grp].moe)]);
        const lo = seg.map((d) => [xScale(d.year), yScale(d[kind][grp].rate - d[kind][grp].moe)]);
        svg.appendChild(el("path", { d: areaPath(up, lo), fill }));
      }
      svg.appendChild(el("path", { d: linePath(data.acsAnnual.map((d) => [xScale(d.year), yScale(d[kind][grp].rate)])), fill: "none", stroke: col, "stroke-width": 2.4 }));
    }

    const last = data.acsAnnual[data.acsAnnual.length - 1];
    svg.appendChild(el("text", { x: xScale(2024) - 2, y: yScale(last.mar[grp].rate) - 10, "text-anchor": "end", fill: "var(--marriage)", "font-size": 11, "font-weight": 700 }, `Marriage 2024: ${last.mar[grp].rate.toFixed(1)}`));
    svg.appendChild(el("text", { x: xScale(2024) - 2, y: yScale(last.div[grp].rate) - 10, "text-anchor": "end", fill: "var(--divorce)", "font-size": 11, "font-weight": 700 }, `Divorce 2024: ${last.div[grp].rate.toFixed(1)}`));

    for (const d of data.acsAnnual) {
      for (const [kind, label, col] of [["mar", "Marriage", "var(--marriage)"], ["div", "Divorce", "var(--divorce)"]]) {
        const item = d[kind][grp];
        const cx = xScale(d.year), cy = yScale(item.rate);
        const g = el("g");
        g.appendChild(el("circle", { cx, cy, r: 7, fill: "transparent" }));
        g.appendChild(el("circle", {
          cx, cy, r: 3,
          fill: d.expPums ? "var(--surface)" : col,
          stroke: col, "stroke-width": 1.6,
          class: "hit-dot",
        }));
        bindHit(g, tipMgr, () => {
          const moe = item.moe ? ` ± ${item.moe.toFixed(2)}` : " (Exp. PUMS, MOE N.C.)";
          return `<strong>${d.year} ${label} (${grp})</strong>Rate: <b>${item.rate.toFixed(1)}</b>${moe}<br>Events: ${fmtNum(item.count)}${d.note && kind === "div" && grp === "women" ? `<br><em>${d.note}</em>` : ""}`;
        });
        svg.appendChild(g);
      }
    }
    container.appendChild(svg);
  }

  // 2B. Naive Crude Ratio (1940-2024)
  function renderRatio(container, data) {
    const tipMgr = createTooltipManager();
    container.innerHTML = "";
    const W = 560, H = 370;
    const x0 = 56, x1 = 532, y0 = 32, y1 = 322;
    const xScale = (yr) => x0 + ((yr - 1939) / (2026 - 1939)) * (x1 - x0);
    const yScale = (v) => y1 - ((v - 10) / (65 - 10)) * (y1 - y0);
    const svg = el("svg", { viewBox: `0 0 ${W} ${H}`, role: "img", "aria-label": "Naive ratio of crude divorce rate divided by crude marriage rate 1940 to 2024" });

    svg.appendChild(el("rect", { x: xScale(1990.5), y: y0, width: xScale(1999.5) - xScale(1990.5), height: y1 - y0, fill: "var(--gap-band)" }));
    svg.appendChild(el("text", { x: xScale(1995), y: y0 + 22, "text-anchor": "middle", class: "svg-muted", "font-style": "italic" }, "91–99 gap"));

    drawAxesGrid(svg, {
      x0, x1, y0, y1,
      yTicks: [10, 20, 30, 40, 50, 60],
      xTicks: [1940, 1950, 1960, 1970, 1980, 1990, 2000, 2010, 2020],
      xScale, yScale, yLabel: "Divorce / Marriage (%)",
    });

    svg.appendChild(el("line", { x1: x0, x2: x1, y1: yScale(50), y2: yScale(50), stroke: "var(--divorce)", "stroke-dasharray": "5 4", "stroke-width": 1.4 }));
    svg.appendChild(el("text", { x: x0 + 6, y: yScale(50) - 6, fill: "var(--divorce)", "font-size": 10.5, "font-weight": 700 }, '"50% Myth" Threshold'));

    svg.appendChild(el("path", { d: linePath(data.crude1940_1990.map((d) => [xScale(d.year), yScale(d.ratio)])), fill: "none", stroke: "var(--amber)", "stroke-width": 2.4 }));
    svg.appendChild(el("path", { d: linePath(data.crude2000_2024.map((d) => [xScale(d.year), yScale(d.ratio)])), fill: "none", stroke: "var(--amber)", "stroke-width": 2.4 }));

    for (const pt of data.crude1940_1990.concat(data.crude2000_2024)) {
      const cx = xScale(pt.year), cy = yScale(pt.ratio);
      const g = el("g");
      g.appendChild(el("circle", { cx, cy, r: 7, fill: "transparent" }));
      const key = [1979, 2011, 2024].includes(pt.year);
      g.appendChild(el("circle", { cx, cy, r: key ? 4 : 2, fill: "var(--amber)", class: "hit-dot" }));
      bindHit(g, tipMgr, () => `<strong>${pt.year} Naive Crude Ratio</strong>Ratio: <b>${pt.ratio.toFixed(1)}%</b><br>Crude Divorce: ${pt.div.toFixed(1)} / 1,000<br>Crude Marriage: ${pt.mar.toFixed(1)} / 1,000`);
      svg.appendChild(g);
    }

    svg.appendChild(el("text", { x: xScale(2024) - 4, y: yScale(36.5) + 18, "text-anchor": "end", fill: "var(--amber)", "font-size": 11, "font-weight": 700 }, "2024: 36.5%"));
    container.appendChild(svg);
  }

  // 3A. Age Crossover (1990 vs. 2023)
  function renderAge(container, data, opts) {
    const tipMgr = createTooltipManager();
    container.innerHTML = "";
    const grp = opts.group || "total";
    const W = 560, H = 370;
    const x0 = 56, x1 = 536, y0 = 36, y1 = 322;
    const n = data.ageRates1990_2023.length;
    const bandW = (x1 - x0) / n;
    const xCenter = (i) => x0 + (i + 0.5) * bandW;
    const yScale = (v) => y1 - (v / 58) * (y1 - y0);
    const svg = el("svg", { viewBox: `0 0 ${W} ${H}`, role: "img", "aria-label": `Refined divorce rate by age group 1990 versus 2023 for ${grp}` });

    drawAxesGrid(svg, {
      x0, x1, y0, y1,
      yTicks: [0, 10, 20, 30, 40, 50],
      xTicks: [], xScale: () => 0, yScale, yLabel: "Divorces / 1,000 married",
    });

    const divX = x0 + 3 * bandW;
    svg.appendChild(el("line", { x1: divX, x2: divX, y1: y0, y2: y1, stroke: "var(--border)", "stroke-dasharray": "4 4", "stroke-width": 1.2 }));
    svg.appendChild(el("text", { x: x0 + 1.5 * bandW, y: y0 - 8, "text-anchor": "middle", fill: "var(--teal)", "font-size": 11, "font-weight": 700 }, "← Falling (<45)"));
    svg.appendChild(el("text", { x: x0 + 4.5 * bandW, y: y0 - 8, "text-anchor": "middle", fill: "var(--divorce)", "font-size": 11, "font-weight": 700 }, "Rising (45+) →"));

    const bw = Math.min(26, bandW * 0.34);
    data.ageRates1990_2023.forEach((row, i) => {
      const [v90, v23] = row[grp];
      const pct = ((v23 - v90) / v90) * 100;
      const cx = xCenter(i);
      const y90 = yScale(v90), y23 = yScale(v23);
      const g = el("g");
      g.appendChild(el("rect", { x: cx - bw - 1.5, y: y90, width: bw, height: y1 - y90, rx: 3, fill: "var(--ink-soft)", opacity: 0.55 }));
      g.appendChild(el("rect", { x: cx + 1.5, y: y23, width: bw, height: y1 - y23, rx: 3, fill: "var(--marriage)" }));
      g.appendChild(el("text", { x: cx - bw / 2 - 1.5, y: y90 - 5, "text-anchor": "middle", class: "svg-tick" }, v90.toFixed(1)));
      g.appendChild(el("text", { x: cx + bw / 2 + 1.5, y: y23 - 5, "text-anchor": "middle", fill: "var(--marriage)", "font-size": 10.5, "font-weight": 700 }, v23.toFixed(1)));

      const badgeY = Math.min(y90, y23) - 22;
      const col = pct < 0 ? "var(--teal)" : "var(--divorce)";
      g.appendChild(el("text", { x: cx, y: badgeY, "text-anchor": "middle", fill: col, "font-size": 10.5, "font-weight": 700 }, `${pct >= 0 ? "+" : ""}${pct.toFixed(0)}%`));
      g.appendChild(el("text", { x: cx, y: y1 + 18, "text-anchor": "middle", class: "svg-axis-label" }, row.age));
      bindHit(g, tipMgr, () => `<strong>Ages ${row.age} (${grp})</strong>1990 (NCHS): ${v90.toFixed(1)} per 1,000<br>2023 (ACS): <b>${v23.toFixed(1)}</b> per 1,000<br>Change: <b>${pct >= 0 ? "+" : ""}${pct.toFixed(1)}%</b>`);
      svg.appendChild(g);
    });

    container.appendChild(svg);
  }

  // 3B. Brown & Lin (2022) Gray Divorce 1970-2019
  function renderGray(container, data) {
    const tipMgr = createTooltipManager();
    container.innerHTML = "";
    const W = 560, H = 370;
    const x0 = 56, x1 = 448, y0 = 36, y1 = 322;
    const xScale = (yr) => x0 + ((yr - 1966) / (2021 - 1966)) * (x1 - x0);
    const yScale = (v) => y1 - (v / 15) * (y1 - y0);
    const svg = el("svg", { viewBox: `0 0 ${W} ${H}`, role: "img", "aria-label": "Gray divorce rates 1970 to 2019 from Brown and Lin 2022" });

    svg.appendChild(el("rect", { x: xScale(1991), y: y0, width: xScale(2009) - xScale(1991), height: y1 - y0, fill: "var(--gap-band)" }));
    svg.appendChild(el("text", { x: xScale(2000), y: y0 + 20, "text-anchor": "middle", class: "svg-muted", "font-style": "italic" }, "Year 2000 N/A"));

    drawAxesGrid(svg, {
      x0, x1, y0, y1,
      yTicks: [0, 3, 6, 9, 12, 15],
      xTicks: [1970, 1980, 1990, 2000, 2010, 2019],
      xScale, yScale, yLabel: "Divorcing / 1,000 married",
    });

    const pre = data.grayDivorce.filter((d) => d.year <= 1990);
    const post = data.grayDivorce.filter((d) => d.year >= 2010);
    const specs = [
      ["r50_64", "Ages 50–64", "var(--divorce)"],
      ["r50_plus", "All 50+", "var(--amber)"],
      ["r65_plus", "Ages 65+", "var(--marriage)"],
    ];
    for (const [key, lbl, col] of specs) {
      svg.appendChild(el("path", { d: linePath(pre.map((d) => [xScale(d.year), yScale(d[key])])), fill: "none", stroke: col, "stroke-width": 2.4 }));
      svg.appendChild(el("line", { x1: xScale(1990), y1: yScale(pre[pre.length - 1][key]), x2: xScale(2010), y2: yScale(post[0][key]), stroke: col, "stroke-dasharray": "4 4", "stroke-width": 1.6 }));
      svg.appendChild(el("path", { d: linePath(post.map((d) => [xScale(d.year), yScale(d[key])])), fill: "none", stroke: col, "stroke-width": 2.4 }));
      const endY = yScale(post[post.length - 1][key]);
      svg.appendChild(el("text", { x: xScale(2019) + 6, y: endY + 4, fill: col, "font-size": 10.5, "font-weight": 700 }, `${lbl}: ${post[post.length - 1][key].toFixed(2)}`));
    }

    for (const d of data.grayDivorce) {
      for (const [key, lbl, col] of specs) {
        const cx = xScale(d.year), cy = yScale(d[key]);
        const g = el("g");
        g.appendChild(el("circle", { cx, cy, r: 8, fill: "transparent" }));
        g.appendChild(el("circle", { cx, cy, r: 4, fill: col, class: "hit-dot" }));
        bindHit(g, tipMgr, () => `<strong>${d.year} — ${lbl}</strong>Rate: <b>${d[key].toFixed(2)}</b> per 1,000 married<br>Share of all U.S. divorcing adults 50+: <b>${d.share50_plus}%</b>${d.count50_plus ? `<br>Adults 50+ divorcing: ${fmtNum(d.count50_plus)}` : ""}`);
        svg.appendChild(g);
      }
    }
    container.appendChild(svg);
  }

  // 4A. Education 2023 First Marriage vs. First Divorce
  function renderEducation(container, data, opts) {
    const tipMgr = createTooltipManager();
    container.innerHTML = "";
    const sex = opts.sex || "both";
    const W = 560, H = 400;
    const x0 = 132, xm1 = 335, xd0 = 368, x1 = 540;
    const y0 = 36, y1 = 364;
    const rows = [...data.education2023].reverse();
    const rowH = (y1 - y0) / rows.length;
    const xmScale = (v) => x0 + (v / 92) * (xm1 - x0);
    const xdScale = (v) => xd0 + (v / 20) * (x1 - xd0);
    const svg = el("svg", { viewBox: `0 0 ${W} ${H}`, role: "img", "aria-label": "2023 first marriage and first divorce rates by education" });

    svg.appendChild(el("text", { x: x0, y: 20, fill: "var(--marriage)", "font-size": 11.5, "font-weight": 700 }, "First Marriage Rate (/1k)"));
    svg.appendChild(el("text", { x: xd0, y: 20, fill: "var(--divorce)", "font-size": 11.5, "font-weight": 700 }, "First Divorce Rate (/1k)"));

    for (const t of [0, 30, 60, 90]) {
      const x = xmScale(t);
      svg.appendChild(el("line", { x1: x, x2: x, y1: y0, y2: y1, stroke: "var(--grid)", "stroke-width": 1 }));
      svg.appendChild(el("text", { x, y: y1 + 16, "text-anchor": "middle", class: "svg-tick" }, t));
    }
    for (const t of [0, 10, 20]) {
      const x = xdScale(t);
      svg.appendChild(el("line", { x1: x, x2: x, y1: y0, y2: y1, stroke: "var(--grid)", "stroke-width": 1 }));
      svg.appendChild(el("text", { x, y: y1 + 16, "text-anchor": "middle", class: "svg-tick" }, t));
    }

    rows.forEach((row, i) => {
      const cy = y0 + (i + 0.5) * rowH;
      svg.appendChild(el("text", { x: x0 - 10, y: cy + 4, "text-anchor": "end", class: "svg-axis-label" }, row.tier));

      const mVal = sex === "men" ? row.marMen : row.marWomen;
      const dVal = sex === "men" ? row.divMen : row.divWomen;
      const barH = 18;

      const gm = el("g");
      gm.appendChild(el("rect", { x: x0, y: cy - barH / 2, width: xmScale(mVal) - x0, height: barH, rx: 3, fill: "var(--marriage)", opacity: 0.88 }));
      if (sex === "both") {
        const mx = xmScale(row.marMen);
        gm.appendChild(el("polygon", { points: `${mx},${cy - 5} ${mx + 5},${cy} ${mx},${cy + 5} ${mx - 5},${cy}`, fill: "#F59E0B", stroke: "#0F172A", "stroke-width": 1 }));
      }
      gm.appendChild(el("text", { x: xmScale(Math.max(mVal, sex === "both" ? row.marMen : mVal)) + 5, y: cy + 4, class: "svg-tick" }, mVal.toFixed(1)));
      bindHit(gm, tipMgr, () => `<strong>${row.tier} — First Marriage (2023)</strong>Women: ${row.marWomen.toFixed(1)} / 1,000 never married<br>Men: ${row.marMen.toFixed(1)} / 1,000 never married`);
      svg.appendChild(gm);

      const gd = el("g");
      gd.appendChild(el("rect", { x: xd0, y: cy - barH / 2, width: xdScale(dVal) - xd0, height: barH, rx: 3, fill: "var(--divorce)", opacity: 0.85 }));
      if (sex === "both") {
        const dx = xdScale(row.divMen);
        gd.appendChild(el("polygon", { points: `${dx},${cy - 5} ${dx + 5},${cy} ${dx},${cy + 5} ${dx - 5},${cy}`, fill: "#F59E0B", stroke: "#0F172A", "stroke-width": 1 }));
      }
      gd.appendChild(el("text", { x: xdScale(Math.max(dVal, sex === "both" ? row.divMen : dVal)) + 5, y: cy + 4, class: "svg-tick" }, dVal.toFixed(1)));
      bindHit(gd, tipMgr, () => `<strong>${row.tier} — First Divorce (2023)</strong>Women: ${row.divWomen.toFixed(1)} / 1,000 in 1st marriage<br>Men: ${row.divMen.toFixed(1)} / 1,000 in 1st marriage`);
      svg.appendChild(gd);
    });

    container.appendChild(svg);
  }

  // 4B. Cohen (2019) Table 3 Odds Ratios
  function renderCohen(container, data) {
    const tipMgr = createTooltipManager();
    container.innerHTML = "";
    const W = 560, H = 370;
    const x0 = 195, x1 = 536, y0 = 34, y1 = 318;
    const xScale = (orVal) => x0 + ((orVal - 0.4) / (4.95 - 0.4)) * (x1 - x0);
    const svg = el("svg", { viewBox: `0 0 ${W} ${H}`, role: "img", "aria-label": "Odds ratios for annual divorce in first 10 years of marriage from Cohen 2019" });

    for (const t of [0.5, 1.0, 1.5, 2.0, 2.5, 3.0, 3.5, 4.0]) {
      const x = xScale(t);
      svg.appendChild(el("line", { x1: x, x2: x, y1: y0, y2: y1, stroke: t === 1.0 ? "var(--ink-soft)" : "var(--grid)", "stroke-dasharray": t === 1.0 ? "5 4" : null, "stroke-width": t === 1.0 ? 1.4 : 1 }));
      svg.appendChild(el("text", { x, y: y1 + 17, "text-anchor": "middle", class: "svg-tick" }, t.toFixed(1)));
    }
    svg.appendChild(el("text", { x: xScale(1.0) + 4, y: y0 + 10, class: "svg-muted" }, "OR = 1.0 (Ref.)"));
    svg.appendChild(el("text", { x: (x0 + x1) / 2, y: y1 + 36, "text-anchor": "middle", class: "svg-axis-label" }, "Odds Ratio (OR) with 95% Confidence Interval"));

    const items = [...data.cohen2019Odds];
    const rowH = (y1 - y0 - 16) / items.length;
    items.forEach((item, i) => {
      const cy = y0 + 18 + (i + 0.5) * rowH;
      const col = item.group === "protective" ? "var(--teal)" : "var(--divorce)";
      svg.appendChild(el("text", { x: x0 - 10, y: cy + 4, "text-anchor": "end", class: "svg-axis-label" }, item.label));

      const g = el("g");
      g.appendChild(el("line", { x1: xScale(item.ciLo), x2: xScale(item.ciHi), y1: cy, y2: cy, stroke: col, "stroke-width": 3 }));
      g.appendChild(el("circle", { cx: xScale(item.or), cy, r: 5.5, fill: col, class: "hit-dot" }));
      const lblX = Math.max(xScale(item.ciHi) + 8, xScale(1.0) + 10);
      g.appendChild(el("text", { x: lblX, y: cy + 4, fill: col, "font-size": 11, "font-weight": 700 }, `OR ${item.or.toFixed(2)} [${item.ciLo.toFixed(2)}, ${item.ciHi.toFixed(2)}]`));
      bindHit(g, tipMgr, () => `<strong>${item.label}</strong>Odds Ratio: <b>${item.or.toFixed(2)}</b> (95% CI: ${item.ciLo.toFixed(2)}–${item.ciHi.toFixed(2)})<br>Log-odds b = ${item.b.toFixed(3)} (SE = ${item.se.toFixed(3)}, p &lt; .01)${item.note ? `<br>${item.note}` : ""}`);
      svg.appendChild(g);
    });

    container.appendChild(svg);
  }

  // Helper: build lookup maps of refined marriage & divorce rates (1900-2024)
  function buildPairedRefinedMaps(data) {
    const marMap = new Map();
    for (const x of data.nchsMarriageDecennial) marMap.set(x.year, { rate: x.rate, src: "NCHS decennial" });
    for (const x of data.nchsMarriageAnnual) marMap.set(x.year, { rate: x.rate, src: x.provisional ? "NCHS (prov.)" : "NCHS" });
    for (const x of data.acsAnnual) marMap.set(x.year, { rate: x.mar.women.rate, src: x.expPums ? "2020 Exp. PUMS" : "ACS 1-yr" });

    const divMap = new Map();
    for (const x of data.nchsDivorceDecennial) divMap.set(x.year, { rate: x.rate, src: "NCHS decennial" });
    for (const x of data.nchsDivorceAnnual) divMap.set(x.year, { rate: x.rate, src: "NCHS" });
    for (const x of data.acsAnnual) divMap.set(x.year, { rate: x.div.women.rate, src: x.expPums ? "2020 Exp. PUMS" : "ACS 1-yr" });

    const paired = [];
    for (const [yr, mObj] of [...marMap.entries()].sort((a, b) => a[0] - b[0])) {
      if (divMap.has(yr)) {
        const dObj = divMap.get(yr);
        paired.push({
          year: yr,
          mar: mObj.rate,
          div: dObj.rate,
          ratio: (100 * dObj.rate) / mObj.rate,
          share: (100 * dObj.rate) / (mObj.rate + dObj.rate),
          src: dObj.src,
        });
      }
    }
    return { marMap, divMap, paired };
  }

  // 1B-Left: Refined Divorce-to-Marriage Ratio / Lagged Ratio / Exit Share (1900-2024)
  function renderRefinedRatio(container, data, opts) {
    const tipMgr = createTooltipManager();
    container.innerHTML = "";
    const mode = (opts && opts.mode) || "same-year";
    const { marMap, paired } = buildPairedRefinedMaps(data);

    let pts = [];
    let yMax = 70;
    let yTicks = [0, 15, 30, 45, 60];
    let yLabel = "Divorce / Marriage (per 100)";
    let ref1980 = 36.8;
    let gapStart = 1990.5;
    let gapEnd = 2007.5;
    let gapText = "NCHS → ACS Gap";

    if (mode === "lagged-7") {
      yMax = 60;
      yTicks = [0, 15, 30, 45, 60];
      yLabel = "Div_t / Mar_{t-7} (per 100)";
      ref1980 = 29.7;
      gapStart = 1990.5;
      gapEnd = 2014.5;
      gapText = "No t-7 marriage (1991–2014)";
      for (const p of paired) {
        if (marMap.has(p.year - 7)) {
          const mLag = marMap.get(p.year - 7).rate;
          pts.push({
            year: p.year,
            val: (100 * p.div) / mLag,
            div: p.div,
            marRef: mLag,
            marYear: p.year - 7,
            src: p.src,
          });
        }
      }
    } else if (mode === "exit-share") {
      yMax = 45;
      yTicks = [0, 10, 20, 30, 40];
      yLabel = "Div / (Mar + Div) (%)";
      ref1980 = 26.9;
      for (const p of paired) {
        pts.push({ year: p.year, val: p.share, div: p.div, marRef: p.mar, marYear: p.year, src: p.src });
      }
    } else {
      for (const p of paired) {
        pts.push({ year: p.year, val: p.ratio, div: p.div, marRef: p.mar, marYear: p.year, src: p.src });
      }
    }

    const W = 560, H = 370;
    const x0 = 58, x1 = 528, y0 = 32, y1 = 322;
    const minYr = mode === "lagged-7" ? 1945 : 1898;
    const xScale = (yr) => x0 + ((yr - minYr) / (2026 - minYr)) * (x1 - x0);
    const yScale = (v) => y1 - (v / yMax) * (y1 - y0);
    const svg = el("svg", { viewBox: `0 0 ${W} ${H}`, role: "img", "aria-label": `Refined divorce relative to refined marriage (${mode})` });

    svg.appendChild(el("rect", { x: xScale(gapStart), y: y0, width: xScale(gapEnd) - xScale(gapStart), height: y1 - y0, fill: "var(--gap-band)" }));
    svg.appendChild(el("text", { x: xScale((gapStart + gapEnd) / 2), y: y0 + 20, "text-anchor": "middle", class: "svg-muted", "font-style": "italic" }, gapText));

    drawAxesGrid(svg, {
      x0, x1, y0, y1,
      yTicks,
      xTicks: mode === "lagged-7" ? [1950, 1960, 1970, 1980, 1990, 2000, 2010, 2020] : [1900, 1920, 1940, 1960, 1980, 2000, 2020],
      xScale, yScale, yLabel,
    });

    // 1980 baseline line
    svg.appendChild(el("line", { x1: x0, x2: x1, y1: yScale(ref1980), y2: yScale(ref1980), stroke: "var(--ink-soft)", "stroke-dasharray": "4 4", "stroke-width": 1.2 }));
    svg.appendChild(el("text", { x: x0 + 6, y: yScale(ref1980) - 5, class: "svg-muted" }, `1980 level: ${ref1980.toFixed(1)}${mode === "exit-share" ? "%" : ""}`));

    const pre = pts.filter((d) => d.year <= 1990);
    const post = pts.filter((d) => d.year >= 2008);
    if (mode !== "lagged-7") {
      const dec = pre.filter((d) => d.year <= 1940);
      const ann = pre.filter((d) => d.year >= 1920 && d.year <= 1990);
      svg.appendChild(el("path", { d: linePath(dec.filter((d) => d.year <= 1920).concat(pre.filter((d) => d.year === 1930 || d.year === 1940)).map((d) => [xScale(d.year), yScale(d.val)])), fill: "none", stroke: "var(--amber)", "stroke-dasharray": "4 4", "stroke-width": 1.5 }));
      svg.appendChild(el("path", { d: linePath(ann.map((d) => [xScale(d.year), yScale(d.val)])), fill: "none", stroke: "var(--amber)", "stroke-width": 2.4 }));
    } else {
      svg.appendChild(el("path", { d: linePath(pre.map((d) => [xScale(d.year), yScale(d.val)])), fill: "none", stroke: "var(--amber)", "stroke-width": 2.4 }));
    }
    svg.appendChild(el("path", { d: linePath(post.map((d) => [xScale(d.year), yScale(d.val)])), fill: "none", stroke: "var(--amber)", "stroke-width": 2.4 }));

    const lastPt = post[post.length - 1];
    const peakPt = pts.reduce((a, b) => (b.val > a.val ? b : a));
    svg.appendChild(el("text", { x: xScale(peakPt.year) - 4, y: yScale(peakPt.val) - 9, "text-anchor": "middle", fill: "var(--amber)", "font-size": 10.5, "font-weight": 700 }, `Peak ${peakPt.year}: ${peakPt.val.toFixed(1)}${mode === "exit-share" ? "%" : ""}`));
    svg.appendChild(el("text", { x: xScale(lastPt.year) - 2, y: yScale(lastPt.val) + 16, "text-anchor": "end", fill: "var(--amber)", "font-size": 11, "font-weight": 700 }, `2024: ${lastPt.val.toFixed(1)}${mode === "exit-share" ? "%" : ""}`));

    for (const pt of pts) {
      const cx = xScale(pt.year), cy = yScale(pt.val);
      const g = el("g");
      g.appendChild(el("circle", { cx, cy, r: 7, fill: "transparent" }));
      const key = [1900, 1946, 1960, 1980, 2011, 2017, 2024].includes(pt.year) || pt.year === peakPt.year;
      g.appendChild(el("circle", { cx, cy, r: key ? 3.8 : 1.9, fill: "var(--amber)", class: "hit-dot" }));
      bindHit(g, tipMgr, () => {
        const unit = mode === "exit-share" ? "%" : " per 100";
        const marLbl = mode === "lagged-7" ? `Refined Marriage (${pt.marYear})` : "Refined Marriage";
        return `<strong>${pt.year} — Refined Ratio</strong>Value: <b>${pt.val.toFixed(1)}${unit}</b><br>Refined Divorce: ${pt.div.toFixed(1)} / 1k<br>${marLbl}: ${pt.marRef.toFixed(1)} / 1k<br><span style="opacity:.75">${pt.src}</span>`;
      });
      svg.appendChild(g);
    }

    container.appendChild(svg);
  }

  // 1B-Right: Chronological Marriage vs. Divorce Phase-Space Trajectory (1900-2024)
  function renderPhaseSpace(container, data) {
    const tipMgr = createTooltipManager();
    container.innerHTML = "";
    const { paired } = buildPairedRefinedMaps(data);

    const W = 560, H = 370;
    const x0 = 56, x1 = 532, y0 = 32, y1 = 322;
    const xScale = (m) => x0 + ((m - 20) / (125 - 20)) * (x1 - x0);
    const yScale = (d) => y1 - (d / 25) * (y1 - y0);
    const svg = el("svg", { viewBox: `0 0 ${W} ${H}`, role: "img", "aria-label": "Chronological trajectory of U.S. refined divorce rate versus refined marriage rate 1900 to 2024" });

    drawAxesGrid(svg, {
      x0, x1, y0, y1,
      yTicks: [0, 5, 10, 15, 20, 25],
      xTicks: [20, 40, 60, 80, 100, 120],
      xScale, yScale, yLabel: "Refined Divorce (/1k married)",
    });
    svg.appendChild(el("text", { x: (x0 + x1) / 2, y: y1 + 36, "text-anchor": "middle", class: "svg-axis-label" }, "Refined Marriage Rate (per 1,000 unmarried women 15+)"));

    // Iso-ratio rays D/M = r (clipped visually inside x:[20,125], y:[0,25])
    const rays = [
      [0.10, "10%"],
      [0.20, "20%"],
      [0.35, "35%"],
      [0.50, "50%"],
      [0.65, "65%"],
    ];
    for (const [r, lbl] of rays) {
      const mStart = 20;
      const dStart = r * mStart;
      let mEnd = 125;
      let dEnd = r * mEnd;
      if (dEnd > 25) {
        dEnd = 25;
        mEnd = dEnd / r;
      }
      if (mEnd >= mStart) {
        svg.appendChild(el("line", {
          x1: xScale(mStart), y1: yScale(dStart),
          x2: xScale(mEnd), y2: yScale(dEnd),
          stroke: "var(--border)", "stroke-dasharray": "3 3", "stroke-width": 1,
        }));
        const tx = mEnd >= 124.5 ? xScale(124) - 4 : xScale(mEnd);
        const ty = mEnd >= 124.5 ? yScale(dEnd) - 4 : y0 + 12;
        svg.appendChild(el("text", { x: tx, y: ty, "text-anchor": mEnd >= 124.5 ? "end" : "middle", class: "svg-muted" }, `D/M ${lbl}`));
      }
    }

    const eras = [
      { name: "1900–1930", color: "var(--ink-soft)", dashed: true, filter: (p) => p.year <= 1940, pts: paired.filter((p) => p.year <= 1940 && (p.year <= 1930 || p.year === 1940)) },
      { name: "1940–1960 (r=+0.75)", color: "var(--teal)", dashed: false, pts: paired.filter((p) => p.year >= 1940 && p.year <= 1960) },
      { name: "1960–1980 (r=-0.69)", color: "var(--divorce)", dashed: false, pts: paired.filter((p) => p.year >= 1960 && p.year <= 1980) },
      { name: "1980–1990 (r=+0.87)", color: "var(--amber)", dashed: false, pts: paired.filter((p) => p.year >= 1980 && p.year <= 1990) },
      { name: "2008–2024 (r=+0.66)", color: "var(--marriage)", dashed: false, pts: paired.filter((p) => p.year >= 2008) },
    ];

    // Faint dotted jump indicator 1990 -> 2008
    const p1990 = paired.find((p) => p.year === 1990);
    const p2008 = paired.find((p) => p.year === 2008);
    if (p1990 && p2008) {
      svg.appendChild(el("line", {
        x1: xScale(p1990.mar), y1: yScale(p1990.div),
        x2: xScale(p2008.mar), y2: yScale(p2008.div),
        stroke: "var(--ink-soft)", "stroke-dasharray": "2 4", "stroke-width": 1.2, opacity: 0.7,
      }));
    }

    for (const era of eras) {
      if (era.pts.length < 2) continue;
      svg.appendChild(el("path", {
        d: linePath(era.pts.map((d) => [xScale(d.mar), yScale(d.div)])),
        fill: "none",
        stroke: era.color,
        "stroke-dasharray": era.dashed ? "4 3" : null,
        "stroke-width": 2.3,
      }));
    }

    // Direct milestone year callouts
    const callouts = [
      [1900, 6, 12],
      [1946, -6, -8],
      [1960, 10, 12],
      [1979, 8, -8],
      [1990, 8, 12],
      [2008, 6, -8],
      [2011, -10, -8],
      [2024, 6, 13],
    ];
    for (const [yr, dx, dy] of callouts) {
      const p = paired.find((d) => d.year === yr);
      if (!p) continue;
      svg.appendChild(el("text", { x: xScale(p.mar) + dx, y: yScale(p.div) + dy, class: "svg-annotation", "text-anchor": dx < 0 ? "end" : "start" }, yr));
    }

    // Points + interactive tooltips
    for (const pt of paired) {
      let col = "var(--marriage)";
      if (pt.year <= 1930) col = "var(--ink-soft)";
      else if (pt.year <= 1960) col = "var(--teal)";
      else if (pt.year <= 1980) col = "var(--divorce)";
      else if (pt.year <= 1990) col = "var(--amber)";

      const cx = xScale(pt.mar), cy = yScale(pt.div);
      const g = el("g");
      g.appendChild(el("circle", { cx, cy, r: 7, fill: "transparent" }));
      const key = [1900, 1946, 1960, 1970, 1979, 1980, 1990, 2008, 2011, 2020, 2024].includes(pt.year);
      g.appendChild(el("circle", { cx, cy, r: key ? 4.2 : 2.3, fill: col, class: "hit-dot" }));
      bindHit(g, tipMgr, () => `<strong>${pt.year}</strong>Refined Marriage: <b>${pt.mar.toFixed(1)}</b> / 1k<br>Refined Divorce: <b>${pt.div.toFixed(1)}</b> / 1k<br>Exit-to-Entry Ratio (D/M): <b>${pt.ratio.toFixed(1)} per 100</b>`);
      svg.appendChild(g);
    }

    container.appendChild(svg);
  }

  global.MarriageDivorceCharts = {
    renderCentury,
    renderRefinedRatio,
    renderPhaseSpace,
    renderAcs,
    renderRatio,
    renderAge,
    renderGray,
    renderEducation,
    renderCohen,
  };
})(typeof window !== "undefined" ? window : globalThis);
