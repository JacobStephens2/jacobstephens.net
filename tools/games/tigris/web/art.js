// All pictures are drawn here: simple original symbols, one per colour, shared by tiles and leaders.
const MAP = ['....~~~~~.T.~...', '.C..~.......~..C', '...~~T......~~..', '~~~~.........~~~', '.............T~~', '..............~.', '~~~~....T...~~~.', '.C.~~~~.....~...', '......~~~~~~~.C.', '.....T..........', '..........T.....'];
const isRiver = c => MAP[c >> 4][c & 15] === '~', isCorner = c => MAP[c >> 4][c & 15] === 'C';
const PAIR = [[0, 1], [0, 2], [0, 3], [1, 2], [1, 3], [2, 3]];
const HUE = [['#cf3f25', '#e4593c', '#8f2412'], ['#2568c4', '#3f86e0', '#163f7c'], ['#23804a', '#37a062', '#12502b'], ['#2d2b2c', '#4b4849', '#0c0b0c']];
const GLYPH = [
  c => `<path fill="${c}" d="M12 82V69h10V56h10V43h10V29h16v14h10v13h10v13h10v13H58V66a8 8 0 0 0-16 0v16z"/>`,
  c => `<g fill="${c}"><path d="M47.500 88V30h5v58z"/>${[[24, 0], [38, 1], [54, 1], [70, 1]].map(([y, s]) => s ? `<path d="M48 ${y + 12}C34 ${y + 12} 27 ${y + 4} 26 ${y - 8}c13 0 21 7 22 20zM52 ${y + 12}c14 0 21-8 22-20-13 0-21 7-22 20z"/>` : `<path d="M50 34c-8-7-8-16 0-25 8 9 8 18 0 25z"/>`).join('')}</g>`,
  c => `<g><path d="M35 33C18 29 17 50 30 56M65 33c17-4 18 17 5 23" fill="none" stroke="${c}" stroke-width="6"/><path fill="${c}" d="M37 13h26v9h-5c0 9 17 15 17 33 0 15-9 24-16 28v6H41v-6c-7-4-16-13-16-28 0-18 17-24 17-33h-5z"/></g>`,
  c => `<path fill="${c}" d="M14 84V26h14v10h9V26h26v10h9V26h14v58H61V64a11 11 0 0 0-22 0v20z"/>`
];
const PALE = ['#ffe9dc', '#e6f2ff', '#e2f7e8', '#f3ecdf'];
const BULL = 'M20 40C5 36 0 18 9 3c3 13 11 19 24 20 10-5 24-5 34 0C80 22 88 16 91 3c9 15 4 33-11 37 15 32-4 57-30 57S5 72 20 40z';
const LION = (() => { let d = ''; for (let i = 0; i < 24; i++) { const a = Math.PI * 2 * i / 24 - Math.PI / 2, r = i % 2 ? 38 : 49.500; d += (i ? 'L' : 'M') + (50 + r * Math.cos(a)).toFixed(1) + ' ' + (51 + r * Math.sin(a)).toFixed(1); } return d + 'z'; })();
const GEM = '<path d="M50 6 86 34 50 94 14 34z" fill="#f6bf2f" stroke="#4a2d00" stroke-width="7" stroke-linejoin="round"/><path d="M50 6 34 34h32z" fill="#ffe9a3"/><path d="M34 34h32L50 94z" fill="#ffd257"/><path d="M14 34h20l16 60z" fill="#e39b12"/>';
const SWORDS = c => `<g stroke="${c}" stroke-width="9" stroke-linecap="round" fill="none"><path d="M20 18 74 76M80 18 26 76M62 82l20-18M38 82 18 64M78 80l8 8M22 80l-8 8"/></g>`;
function defs() {
  const o = [];
  for (let k = 0; k < 4; k++) {
    o.push(`<symbol id="g${k}" viewBox="0 0 100 100">${GLYPH[k](PALE[k])}</symbol><symbol id="c${k}" viewBox="0 0 100 100">${GLYPH[k](HUE[k][0])}</symbol>`);
    o.push(`<symbol id="t${k}" viewBox="0 0 100 100"><rect x="3" y="5" width="94" height="93" rx="11" fill="${HUE[k][2]}"/><rect x="3" y="2" width="94" height="91" rx="11" fill="${HUE[k][0]}"${k === 3 ? ' stroke="#8d8680" stroke-width="2.500"' : ''}/><path d="M14 4.500h72a9 9 0 0 1 9 9" fill="none" stroke="${HUE[k][1]}" stroke-width="4" stroke-linecap="round"/><g transform="translate(13 10) scale(.74)">${GLYPH[k](PALE[k])}</g></symbol>`);
    const face = r => `<circle cx="50" cy="${r[1]}" r="${r[0]}" fill="${HUE[k][0]}" stroke="#14100c" stroke-width="2.500"/><g transform="translate(${50 - r[2] / 2} ${r[1] - r[2] / 2 - 1}) scale(${r[2] / 100})">${GLYPH[k](PALE[k])}</g>`;
    o.push(`<symbol id="l0${k}" viewBox="0 0 100 100"><path d="${BULL}" transform="translate(0 2)" fill="#0006"/><path d="${BULL}" fill="#fffaf0" stroke="#14100c" stroke-width="4" stroke-linejoin="round"/>${face([29, 59, 40])}</symbol>`);
    o.push(`<symbol id="l1${k}" viewBox="0 0 100 100"><path d="${LION}" transform="translate(0 2)" fill="#0006"/><path d="${LION}" fill="#f3b62c" stroke="#14100c" stroke-width="4" stroke-linejoin="round"/>${face([30, 51, 40])}</symbol>`);
  }
  o.push(`<symbol id="d0" viewBox="0 0 100 100"><path d="${BULL}" fill="#fffaf0" stroke="#14100c" stroke-width="5" stroke-linejoin="round"/><circle cx="37" cy="52" r="5"/><circle cx="63" cy="52" r="5"/><path d="M36 76c8 7 20 7 28 0" fill="none" stroke="#14100c" stroke-width="5" stroke-linecap="round"/><circle cx="43" cy="74" r="3"/><circle cx="57" cy="74" r="3"/></symbol>`);
  o.push(`<symbol id="d1" viewBox="0 0 100 100"><path d="${LION}" fill="#f3b62c" stroke="#14100c" stroke-width="5" stroke-linejoin="round"/><circle cx="50" cy="52" r="26" fill="#ffe0a0"/><circle cx="40" cy="47" r="4"/><circle cx="60" cy="47" r="4"/><path d="M43 57h14l-7 7zM50 63v4c-3 5-9 5-12 1M50 67c3 5 9 5 12 1" stroke="#14100c" stroke-width="3" fill="#14100c" fill-rule="evenodd" stroke-linecap="round"/></symbol>`);
  o.push(`<symbol id="gem" viewBox="0 0 100 100">${GEM}</symbol><symbol id="swords" viewBox="0 0 100 100">${SWORDS('#fff')}</symbol>`);
  o.push(`<symbol id="cata" viewBox="0 0 100 100"><rect x="3" y="3" width="94" height="94" rx="9" fill="#5a4a41"/><path d="M7 12 40 7l6 28-26 17L6 40zM52 6l40 4 2 30-26 6-15-14zM8 50l12 10 6 32-18-3zM30 58l20-14 13 12-5 36H34zM72 54l22-6-2 44-26 1z" fill="#8a7465"/><path d="M47 4 45 36 24 54l7 42M45 36l23 16-5 44M68 52l28-8M24 54 4 46" stroke="#1f1612" stroke-width="5" fill="none" stroke-linejoin="round"/></symbol>`);
  return `<svg width="0" height="0" style="position:absolute" aria-hidden="true"><defs>${o.join('')}</defs></svg>`;
}
const ico = (id, cls = '') => `<svg class="i ${cls}" viewBox="0 0 100 100" aria-hidden="true"><use href="#${id}"/></svg>`;
function monument(X, Y, pair, extra = '') {
  const [a, b] = PAIR[pair]; let s = `<g transform="translate(${X} ${Y})" ${extra}><rect x="4" y="8" width="192" height="190" rx="14" fill="#5b4a2c"/><rect x="4" y="3" width="192" height="189" rx="14" fill="#f0e2bb"/>`;
  [[14, 0], [40, 1], [66, 0]].forEach(([m, h], i) => { const n = 200 - m, l = 195 - m; s += `<path d="M${m} ${m}H${n}L${m} ${l}z" fill="${HUE[a][i === 1 ? 1 : 0]}"/><path d="M${n} ${m}V${l}H${m}z" fill="${HUE[b][i === 1 ? 1 : 0]}"/><path d="M${m} ${m}H${n}V${l}H${m}z" fill="none" stroke="#f0e2bb" stroke-width="5"/>`; });
  return s + `<circle cx="66" cy="64" r="36" fill="${HUE[a][0]}" stroke="#f0e2bb" stroke-width="5"/><use href="#g${a}" x="41" y="38" width="50" height="50"/><circle cx="134" cy="132" r="36" fill="${HUE[b][0]}" stroke="#f0e2bb" stroke-width="5"/><use href="#g${b}" x="109" y="106" width="50" height="50"/></g>`;
}
// Trace the outline of a set of cells as one path with rounded corners. pos maps a cell corner to drawing units.
function outline(set, pos, inset, r) {
  const has = (x, y) => x >= 0 && y >= 0 && x < 16 && y < 11 && set.has(y * 16 + x), next = new Map(), key = (x, y) => x + ',' + y;
  const add = (x1, y1, x2, y2) => { const k = key(x1, y1); (next.get(k) || next.set(k, []).get(k)).push([x2, y2]); };
  for (const c of set) { const x = c & 15, y = c >> 4; if (!has(x, y - 1)) add(x, y, x + 1, y); if (!has(x + 1, y)) add(x + 1, y, x + 1, y + 1); if (!has(x, y + 1)) add(x + 1, y + 1, x, y + 1); if (!has(x - 1, y)) add(x, y + 1, x, y); }
  let out = '';
  while (next.size) {
    const [k0] = next.keys(); let [x, y] = k0.split(',').map(Number), pts = [[x, y]], dx = 0, dy = 0;
    for (; ;) {
      const k = key(x, y), l = next.get(k); if (!l) break;
      let j = 0; if (l.length > 1) j = l.findIndex(([a, b]) => (a - x) === -dy && (b - y) === dx); if (j < 0) j = 0; // turn right at pinch points, so cells touching only at a corner stay apart
      const [n] = l.splice(j, 1); if (!l.length) next.delete(k);
      dx = n[0] - x; dy = n[1] - y; x = n[0]; y = n[1]; if (key(x, y) === k0) break; pts.push([x, y]);
    }
    pts = pts.filter((p, i) => { const a = pts[(i + pts.length - 1) % pts.length], b = pts[(i + 1) % pts.length]; return !(a[0] === p[0] && p[0] === b[0] || a[1] === p[1] && p[1] === b[1]); });
    const n = pts.length, q = pts.map((p, i) => { const a = pts[(i + n - 1) % n], b = pts[(i + 1) % n], d1 = [Math.sign(p[0] - a[0]), Math.sign(p[1] - a[1])], d2 = [Math.sign(b[0] - p[0]), Math.sign(b[1] - p[1])]; return { p: [p[0] - (d1[1] + d2[1]) * inset / 100, p[1] + (d1[0] + d2[0]) * inset / 100], d1, d2 }; });
    q.forEach(({ p, d1, d2 }, i) => { const e = r / 100, A = pos(p[0] - d1[0] * e, p[1] - d1[1] * e), P = pos(p[0], p[1]), B = pos(p[0] + d2[0] * e, p[1] + d2[1] * e); out += `${i ? 'L' : 'M'}${A.map(v => +v.toFixed(1))}Q${P.map(v => +v.toFixed(1))} ${B.map(v => +v.toFixed(1))}`; });
    out += 'z';
  }
  return out;
}
class Board {
  constructor(el, onTap) {
    this.el = el; this.rot = null; this.cur = 88; this.onTap = onTap;
    el.innerHTML = '<g class="base"></g><g class="play"></g><g class="top"></g>'; [this.base, this.playG, this.topG] = el.children;
    el.addEventListener('click', e => { const c = this.at(e); if (c >= 0) { this.cur = c; onTap(c); } });
    el.addEventListener('pointermove', e => { if (e.pointerType === 'mouse') this.hover(this.at(e)); }); el.addEventListener('pointerleave', () => this.hover(-1));
    el.addEventListener('keydown', e => { const v = { ArrowUp: [0, -1], ArrowDown: [0, 1], ArrowLeft: [-1, 0], ArrowRight: [1, 0] }[e.key]; if (v) { e.preventDefault(); const [dx, dy] = this.rot ? [v[1], -v[0]] : v, x = Math.min(15, Math.max(0, (this.cur & 15) + dx)), y = Math.min(10, Math.max(0, (this.cur >> 4) + dy)); this.cur = y * 16 + x; this.hover(this.cur, true); } else if (e.key === 'Enter' || e.key === ' ') { e.preventDefault(); onTap(this.cur, true); } });
  }
  xy(c) { const x = c & 15, y = c >> 4; return this.rot ? [(10 - y) * 100, x * 100] : [x * 100, y * 100]; }
  pos = (x, y) => this.rot ? [(11 - y) * 100, x * 100] : [x * 100, y * 100];
  at(e) { const r = this.el.getBoundingClientRect(), s = (this.rot ? 1190 : 1690) / r.width, X = Math.floor(((e.clientX - r.left) * s - 60) / 100), Y = Math.floor(((e.clientY - r.top) * s - 60) / 100), [x, y] = this.rot ? [Y, 10 - X] : [X, Y]; return x < 0 || y < 0 || x > 15 || y > 10 ? -1 : y * 16 + x; }
  hover(c, focus) { let h = this.topG.querySelector('.hov'); if (c < 0) { h && h.remove(); return; } if (!h) { h = document.createElementNS('http://www.w3.org/2000/svg', 'rect'); h.setAttribute('class', 'hov'); h.setAttribute('width', 96); h.setAttribute('height', 96); h.setAttribute('rx', 11); this.topG.append(h); } const [X, Y] = this.xy(c); h.setAttribute('x', X + 2); h.setAttribute('y', Y + 2); h.classList.toggle('strong', !!focus); if (focus) this.onMove && this.onMove(c); }
  setRot(rot) {
    if (rot === this.rot) return; this.rot = rot; const Wd = rot ? 1100 : 1600, Ht = rot ? 1600 : 1100;
    this.el.setAttribute('viewBox', `-60 -60 ${Wd + 90} ${Ht + 90}`); this.el.style.aspectRatio = `${Wd + 90}/${Ht + 90}`;
    const riv = new Set; for (let c = 0; c < 176; c++) if (isRiver(c)) riv.add(c); const R = outline(riv, this.pos, 0, 34);
    let s = `<rect x="-60" y="-60" width="${Wd + 90}" height="${Ht + 90}" rx="26" class="frame"/><clipPath id="bc${this.el.id}"><rect width="${Wd}" height="${Ht}" rx="8"/></clipPath><g clip-path="url(#bc${this.el.id})"><rect width="${Wd}" height="${Ht}" class="land"/>`;
    let g = 7; const rn = () => (g = g * 16807 % 2147483647) / 2147483647; let dune = '';
    for (let i = 0; i < 120; i++) { const X = rn() * Wd, Y = rn() * Ht, w = 26 + rn() * 50; dune += `M${X | 0} ${Y | 0}q${w / 2 | 0} ${-(8 + rn() * 12) | 0} ${w | 0} 0`; } s += `<path d="${dune}" class="dune"/>`;
    s += `<path d="${R}" class="bank"/><path d="${R}" class="river"/>`;
    let wv = ''; for (const c of riv) { const [X, Y] = this.xy(c); for (const [a, b] of [[16, 34], [44, 66]]) wv += `M${X + a} ${Y + b}q10-9 20 0t20 0`; } s += `<path d="${wv}" class="wave"/>`;
    let gr = ''; for (let i = 1; i < Wd / 100; i++) gr += `M${i * 100} 0V${Ht}`; for (let i = 1; i < Ht / 100; i++) gr += `M0 ${i * 100}H${Wd}`; s += `<path d="${gr}" class="grid"/></g>`;
    for (let x = 0; x < 16; x++) s += rot ? `<text x="-30" y="${x * 100 + 50}">${x + 1}</text>` : `<text x="${x * 100 + 50}" y="-28">${x + 1}</text>`;
    for (let y = 0; y < 11; y++) s += rot ? `<text x="${(10 - y) * 100 + 50}" y="-28">${String.fromCharCode(65 + y)}</text>` : `<text x="-30" y="${y * 100 + 50}">${String.fromCharCode(65 + y)}</text>`;
    this.base.innerHTML = s;
  }
  // v: what the seat may see. o: {seat, legal:Set, ghost, ring:[cells], cross:[cells], sides:{a,d}, marks:[{cells,label,kind}], sel}
  draw(v, o = {}) {
    const S = o.seat || 0, U = (id, c, m = 0, cls = '') => { const [X, Y] = this.xy(c); return `<use href="#${id}" x="${X + m}" y="${Y + m}" width="${100 - 2 * m}" height="${100 - 2 * m}" ${cls && `class="${cls}"`}/>`; };
    let s = '';
    for (const c of v.cat) s += U('cata', c);
    v.tiles.forEach((l, k) => { for (const c of l) s += U('t' + k, c); });
    if (v.unif) { s += U('t' + v.unif[1], v.unif[0]); }
    for (const [c, p] of v.mon) { const [X, Y] = this.xy(c); s += monument(this.rot ? X - 100 : X, Y, p); }
    for (const c of v.tr) { const [X, Y] = this.xy(c); s += (isCorner(c) ? `<circle cx="${X + 74}" cy="${Y + 27}" r="26" fill="#fff3cf" stroke="#4a2d00" stroke-width="4"/>` : '') + `<use href="#gem" x="${X + 52}" y="${Y + 3}" width="44" height="46"/>`; }
    if (!o.noKings) for (const k of v.kings) { const d = outline(new Set(k.cells), this.pos, 3, 16), cl = k.own === 3 ? 'both' : k.own === 1 + S ? 'mine' : 'theirs'; s += `<path d="${d}" class="kd0"/><path d="${d}" class="kd ${cl}"/>`; }
    v.lead.forEach((l, p) => l.forEach((c, k) => { if (c < 255) s += U(`l${p === S ? 0 : 1}${k}`, c, 1, o.sel === k && p === S ? 'sel' : ''); }));
    let t = '';
    if (o.sides) { for (const [i, l] of [o.sides.a, o.sides.d].entries()) for (const c of l) { const [X, Y] = this.xy(c); t += `<rect x="${X + 6}" y="${Y + 6}" width="88" height="88" rx="10" class="side s${i}"/>`; } }
    if (v.unif) { const [X, Y] = this.xy(v.unif[0]); t += `<circle cx="${X + 50}" cy="${Y + 50}" r="40" class="burst"/><use href="#swords" x="${X + 24}" y="${Y + 24}" width="52" height="52"/>`; }
    if (o.legal) for (const c of o.legal) { const [X, Y] = this.xy(c); t += `<rect x="${X + 3}" y="${Y + 3}" width="94" height="94" rx="12" class="okb"/><circle cx="${X + 50}" cy="${Y + 50}" r="${o.legal.length > 40 ? 12 : 17}" class="ok"/>`; }
    for (const c of o.cross || []) { const [X, Y] = this.xy(c); t += `<path d="M${X + 24} ${Y + 24}l52 52M${X + 76} ${Y + 24}l-52 52" class="x0"/><path d="M${X + 24} ${Y + 24}l52 52M${X + 76} ${Y + 24}l-52 52" class="x1"/>`; }
    if (o.arrow) { const [A, B] = o.arrow.map(c => this.xy(c)); t += `<path d="M${A[0] + 50} ${A[1] + 50}L${B[0] + 50} ${B[1] + 50}" class="arr"/>`; }
    if (o.ghost) t += this.piece(o.ghost, 'ghost');
    for (const c of o.ring || []) { const [X, Y] = this.xy(c); t += `<rect x="${X - 3}" y="${Y - 3}" width="106" height="106" rx="16" class="ring0"/><rect x="${X - 3}" y="${Y - 3}" width="106" height="106" rx="16" class="ring"/>`; }
    for (const m of o.marks || []) t += this.piece(m.move, 'mk ' + m.kind, m.label, m.below, m.cell);
    this.playG.innerHTML = s; this.topG.innerHTML = t;
  }
  piece(m, cls, label, below, cell) { // a proposed move drawn over the board
    const [t, a, b] = m, at = t === 0 || t === 1 ? b : t === 3 || t === 7 || t === 9 ? a : t === 2 && cell !== undefined ? cell : -1; if (at < 0) return ''; let [X, Y] = this.xy(at), w = 100, s;
    if (t === 7) { X = this.rot ? X - 100 : X; w = 200; s = monument(X, Y, b); } else if (t === 2) s = `<path d="M${X + 22} ${Y + 22}l56 56M${X + 78} ${Y + 22}l-56 56" class="x0"/><path d="M${X + 22} ${Y + 22}l56 56M${X + 78} ${Y + 22}l-56 56" class="x1"/>`; else s = `<use href="#${t === 0 ? 't' + a : t === 1 ? 'l0' + a : t === 3 ? 'cata' : 'gem'}" x="${X}" y="${Y}" width="100" height="100"/>`;
    const lx = X + w / 2, up = Y > 60 && !below, ly = up ? Y - 30 : Y + w + 30, lw = label ? label.length * 21 + 36 : 0, cx = Math.max(lw / 2, Math.min((this.rot ? 1100 : 1600) - lw / 2, lx));
    return `<g class="${cls}">${s}<rect x="${X - 4}" y="${Y - 4}" width="${w + 8}" height="${w + 8}" rx="17" class="gr0"/><rect x="${X - 4}" y="${Y - 4}" width="${w + 8}" height="${w + 8}" rx="17" class="gr"/>${label ? `<rect x="${cx - lw / 2}" y="${ly - 27}" width="${lw}" height="52" rx="26" class="tagb"/><text x="${cx}" y="${ly}" class="tag">${label}</text>` : ''}</g>`;
  }
}
