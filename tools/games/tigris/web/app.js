{
document.body.insertAdjacentHTML('afterbegin', defs());
const $ = id => document.getElementById(id), esc = s => String(s).replace(/[&<>"']/g, c => '&#' + c.charCodeAt(0) + ';'), wait = ms => new Promise(r => setTimeout(r, ms));
const bytesOf = id => Uint8Array.from(atob($(id).textContent.trim()), c => c.charCodeAt(0)), WASM = bytesOf('wasm'), WEIGHTS = bytesOf('weights');
const E = connect(WASM, WEIGHTS), NEW = PLAYER === 'search', BUDGET = NEW ? { easy: 0, strong: 0, strongest: 3200 } : { easy: 0, strong: 400, strongest: 12000 }, LOOK = NEW ? { n: 80, cmp: 200, budget: 240, depth: 4 } : { n: 240, cmp: 480, budget: 1600, depth: 4 }, KEY = 'tigris-game-1', RKEY = 'tigris-review-1';
const store = { get(k) { try { return localStorage.getItem(k); } catch { return null; } }, set(k, v) { try { localStorage.setItem(k, v); } catch { } } };
let saved = null; // the last save string, also handed to a reloading page
const T = { n: 0, seat: 0, level: 'strong', view: null, legal: null, over: false, log: [], look: null, sel: null, ghost: null, pv: null, swap: new Set, sup: null, err: '', busy: '', review: null, run: 0, hold: null, hot: null };
const board = new Board($('board'), tap), views = new Map;
board.onMove = c => { $('live').textContent = sq(c) + ' ' + whatAt(c); };
const N = p => p === T.seat ? 'You' : 'Program';

// ---------- state
const same = (a, b) => a.every((x, i) => x === b[i]);
function clear() { T.sel = T.ghost = T.pv = T.sup = null; T.swap.clear(); T.err = T.info = ''; }
async function sync(s) { s ||= await E.call('state'); Object.assign(T, { n: s.n, seat: s.seat, level: s.level, over: s.over, view: s.view, legal: s.legal }); views.set(s.n, s.view); clear(); saved = await E.call('save'); store.set(KEY, saved); }
async function viewAt(i) { if (!views.has(i)) views.set(i, await E.call('view', i)); return views.get(i); }
async function begin(s) { T.run++; T.review = null; T.look = null; T.hold = null; T.busy = ''; stopReview(); views.clear(); T.log = await E.call('log', 0); await sync(s); render(); drive(); }
async function drive() { // let the program move until it is the person's turn
  const run = T.run; if (T.over || T.view.p === T.seat) { render(); return; }
  const from = T.n; T.busy = 'think'; render();
  while (run === T.run && !T.over && T.view.p !== T.seat) {
    const t0 = performance.now(), level = T.level; let move;
    if (level === 'strongest' && T.view.ph === 0) move = await ponder(run); if (run !== T.run) return;
    const f = await E.call('reply', { level, budget: BUDGET[level], move }); if (run !== T.run) return;
    const gap = 650 - (performance.now() - t0); if (gap > 0) await wait(gap); if (run !== T.run) return;
    T.log.push(f); await sync(); await step(T.n - 1, run); if (run !== T.run) return;
  }
  T.busy = ''; T.look = null; T.last = from; render(); if (T.over) finish();
}
async function ponder(run) { // a short look first; if no move is clearly ahead, one longer look sized to finish about 1.5 seconds after the start
  const t0 = performance.now(), PROBE = NEW ? 120 : 400, a = await E.call('ask', { budget: PROBE }); if (run !== T.run) return;
  const [x, y] = a, used = performance.now() - t0; if (!y || x[3] > 9 && y[3] > 0 && x[1] - y[1] > 4 * Math.hypot(x[2], y[2])) return x[0];
  const budget = Math.min(BUDGET.strongest, Math.round(PROBE * (1350 - used) / Math.max(1, used))); if (budget < 2 * PROBE) return x[0];
  const b = await E.call('ask', { budget }); return run === T.run ? b[0][0] : undefined;
}
async function step(i, run) { // show what move i did, then wait
  T.look = i; await viewAt(i + 1); await viewAt(i); render(); const f = T.log[i]; $('live').textContent = headline(f, T.seat) + '. ' + effects(f, T.seat).join('. ');
  if (f.won !== undefined) { T.hold = {}; const p = new Promise(r => T.hold.go = r); render(); await p; T.hold = null; }
  else { let done; T.skip = new Promise(r => done = r); T.skip.go = done; await Promise.race([T.skip, wait(f.m[0] === 5 ? 1000 : 1500)]); T.skip = null; }
  void run;
}
async function commit(m) {
  if (T.busy) return; T.busy = 'play'; const run = T.run;
  try { const f = await E.call('play', m); T.log.push(f); await sync(); if (run !== T.run) return; if (f.won !== undefined || f.tre[0] || f.tre[1]) await step(T.n - 1, run); if (run !== T.run) return; T.busy = ''; T.look = null; render(); if (T.over) finish(); else drive(); }
  catch (e) { T.busy = ''; T.err = e.message; render(); }
}
function finish() { T.look = null; render(); }

// ---------- choosing a move
const targets = () => { if (!T.legal) return null; const s = T.sel, ph = T.view.ph; if (ph === 5) return T.legal.filter(m => m[0] === 9); if (!s) return null; return T.legal.filter(m => s.k === 'tile' ? m[0] === 0 && m[1] === s.c : s.k === 'lead' ? m[0] === 1 && m[1] === s.c : s.k === 'cata' ? m[0] === 3 : false); };
const at = m => m[0] === 0 || m[0] === 1 ? m[2] : m[1];
function whatAt(c) { const v = T.view; if (!v) return ''; for (let p = 0; p < 2; p++) for (let k = 0; k < 4; k++) if (v.lead[p][k] === c) return (p === T.seat ? 'your ' : 'Program’s ') + LN[k]; if (v.cat.includes(c)) return 'catastrophe'; if (v.flip.includes(c)) return 'monument'; for (let k = 0; k < 4; k++) if (v.tiles[k].includes(c)) return TN[k] + (v.tr.includes(c) ? ' with treasure' : ''); return isRiver(c) ? 'river' : 'land'; }
function about(c) { // what stands here and how strong its kingdom is
  const v = T.view, k = v.kings.find(k => k.cells.includes(c)), p = [0, 1].find(p => v.lead[p].includes(c)), o = [];
  if (p !== undefined) { const t = [c - 16, c + 16, c & 15 ? c - 1 : -1, (c & 15) < 15 ? c + 1 : -1].filter(q => v.tiles[0].includes(q)).length; o.push(`${pl(t, 'temple')} beside it`); }
  if (k) o.push('Kingdom: ' + ([0, 1, 2, 3].map(i => { const n = v.tiles[i].filter(q => k.cells.includes(q)).length; return n ? pl(n, TN[i]) : ''; }).filter(Boolean).join(', ') || 'no tiles'));
  return [`${cap(whatAt(c))} at ${sq(c)}`, o.join('. ') || 'Choose a tile or a leader to play'];
}
function whyNot(c) {
  const v = T.view, s = T.sel, w = whatAt(c), empty = w === 'river' || w === 'land', near = [c - 16, c + 16, c & 15 ? c - 1 : -1, (c & 15) < 15 ? c + 1 : -1];
  if (s.k === 'cata') return v.tr.includes(c) ? 'A tile with a treasure cannot be destroyed.' : /king|priest|farmer|trader/.test(w) ? 'A catastrophe cannot hit a leader.' : 'Not there.';
  if (!empty) return `${sq(c)} is taken.`;
  if (s.k === 'tile') return s.c === 1 && w === 'land' ? 'Farms go on the river.' : s.c !== 1 && w === 'river' ? `Only farms go on the river.` : 'A tile may not join three kingdoms.';
  return w === 'river' ? 'Leaders stand on land.' : !near.some(q => v.tiles[0].includes(q)) ? 'A leader must stand next to a temple.' : 'A leader may not join two kingdoms.';
}
async function tap(c, key) {
  if (T.review || T.busy || T.look !== null || T.over || T.view.p !== T.seat) return;
  const ph = T.view.ph, mine = T.view.lead[T.seat].indexOf(c), tg = targets(), hit = tg && tg.find(m => at(m) === c); T.err = T.info = '';
  if (hit) { if (key && T.ghost && same(T.ghost, hit) && T.pv) return acts.ok(); return propose(hit); }
  if (ph === 0) {
    if (mine >= 0 && !(T.sel && T.sel.k === 'cata')) { choose({ k: 'lead', c: mine }); return; }
    if (T.sel && T.sel.k !== 'swap') { T.ghost = T.pv = null; T.err = whyNot(c); }
    else if (!T.sel) T.info = about(c);
  }
  render();
}
async function propose(m) { T.ghost = m; T.err = ''; T.pv = null; const pv = await E.call('preview', m); if (T.ghost !== m) return; T.pv = pv; render(); }
function choose(s) { const was = T.sel; clear(); T.sel = was && was.k === s.k && was.c === s.c && was.i === s.i ? null : s; render(); }

// ---------- drawing
const bigWords = m => m[0] === 0 ? `${cap(TN[m[1]])} at ${sq(m[2])}` : m[0] === 1 ? `${cap(LN[m[1]])} to ${sq(m[2])}` : cap(moveWords(m));
function marksOf(f) { // where the eye should go for a move already made
  if (!f) return {}; const [t, a, b] = f.m, ring = t === 0 || t === 1 ? [b] : t === 3 || t === 9 ? [a] : [], cross = [...f.gone.filter(c => t !== 3 || c !== a), ...f.lost.map(l => l[2])];
  return { ring, cross, arrow: t === 1 && f.from < 255 ? [f.from, b] : null };
}
async function drawBoard() {
  if (T.review) return drawReviewBoard();
  let v = T.view, o = { seat: T.seat }; const live = T.look === null;
  if (!live) { const f = T.log[T.look]; v = views.get(T.look + 1) || v; Object.assign(o, marksOf(f)); }
  else {
    const tg = targets(); if (tg && !T.busy) o.legal = tg.map(at); if (T.sel && T.sel.k === 'lead') o.sel = T.sel.c;
    if (T.ghost) { o.ghost = T.ghost; if (T.pv) o.cross = marksOf({ ...T.pv, m: T.ghost }).cross; } else if (!T.sel && T.n && T.log[T.n - 1]) Object.assign(o, { ring: marksOf(T.log[T.n - 1]).ring });
  }
  if (v.conflict) o.sides = { a: v.conflict.cellsA, d: v.conflict.cellsD };
  board.draw(v, o);
}
function scoreRow(v, p) {
  const f = v.fin[p], low = Math.min(...v.vp[p]);
  return `<div class="sc ${v.p === p ? 'on' : ''}">${ico(p === T.seat ? 'd0' : 'd1')}<div class="nm">${p === T.seat ? 'You' : `Program, ${LEVEL[T.level].toLowerCase()}`}</div><div class="big" aria-label="score ${f[0]}">${f[0]}</div><div></div><div class="cs">${v.vp[p].map((n, c) => `<span class="${n === low ? 'lo' : ''}" title="${n} ${CN[c]}">${ico('t' + c)}${n}<i class="sr">${CN[c]}</i></span>`).join('')}<span title="${pl(v.tre[p], 'treasure')}">${ico('gem')}${v.tre[p]}<i class="sr">treasures</i></span></div></div>`;
}
const pip = (n, id, cls = '') => Array.from({ length: n }, () => ico(id, cls)).join('');
function fightCard(k, o = {}) { // k: conflict facts
  const id = k.war ? 't' + k.col : 't0', row = p => { const att = p === k.att, base = att ? k.ba : k.bd, sup = att ? k.ca : o.cd, tot = base + (sup || 0); return `<div class="sd ${o.won === p ? 'win' : ''}">${ico(`l${p === T.seat ? 0 : 1}${k.col}`)}<div><p><b>${N(p)}</b> ${(p === T.seat ? ['attack', 'defend, win ties'] : ['attacks', 'defends, wins ties'])[att ? 0 : 1]}</p><div class="pips">${pip(base, id)}${sup ? pip(sup, id, 'sp') : ''}</div></div><div class="big">${tot}</div></div>`; };
  return `<h2>${ico('t' + k.col)}${k.war ? cap(CN[k.col]) + ' war' : 'Revolt: ' + LN[k.col] + 's'}</h2><div class="vs">${row(k.att)}${row(1 - k.att)}</div>`;
}
function supportNote(k, n) {
  const c = k.war ? k.col : 0, att = k.att === T.seat, me = (att ? k.ba : k.bd) + n, them = (att ? k.bd : k.ba + (k.ca || 0)), hn = T.view.hn[1 - T.seat];
  if (!att) return me >= them ? `You win, ${me} to ${them}.` : T.view.hand[T.seat ? c : c] >= them - (k.bd) ? `You need ${them - k.bd} to win.` : `You cannot win this one: Program has ${them}.`;
  return me > them ? `Program needs ${me - them} ${TN[c]}${me - them === 1 ? '' : 's'} from its ${hn} hidden tiles to beat this.` : `Not enough even if Program adds none: you need ${them - k.ba + 1} in support.`;
}
function trayPlay() {
  const v = T.view, live = T.look === null, b = (label, act, cls = '', x = '') => `<button class="${cls}" data-do="${act}" id="t-${act}" ${x}>${label}</button>`, row = (h, s, acts = '', cls = '') => `<div class="row1"><div class="msg ${cls}"><b>${h}</b>${s ? `<span>${s}</span>` : ''}</div>${acts ? `<div class="acts">${acts}</div>` : ''}</div>`;
  if (!live) {
    const f = T.log[T.look], e = effects(f, T.seat), auto = T.busy;
    const nav = auto ? (T.hold ? b('Continue', 'cont', 'go') : b('Skip', 'cont', 'quiet')) : b('Back', 'prev', '', T.look <= 0 ? 'disabled' : '') + b('Next', 'next', '', T.look >= T.n - 1 ? 'disabled' : '') + b('Return', 'live', 'go');
    if (f.conflict) return `<div class="ft">${fightCard(f.conflict.ca === null ? { ...f.conflict, ca: f.m[1] } : f.conflict, { cd: f.cd, won: f.won })}<p class="note"><b>${e[0] || headline(f, T.seat)}.</b> ${e.slice(1).join('. ')}${e.length > 1 ? '.' : ''}</p><div class="acts">${nav}</div></div>`;
    return row(headline(f, T.seat), e.join('. ') || (auto ? '' : `Move ${T.look + 1} of ${T.n}`), nav) + hand(v, false);
  }
  if (T.over) { const w = v.res[T.seat]; return row(w > .75 ? 'You won' : w < .25 ? 'Program won' : 'A draw', `Lowest colour first: you ${v.fin[T.seat].join(', ')}; Program ${v.fin[1 - T.seat].join(', ')}.`) + `<div class="acts">${b('Review the game', 'review', 'go')}${b('New game', 'new')}${b('Copy record', 'text')}</div>`; }
  if (T.busy === 'think') return `<div class="row1"><div class="msg"><span>Program’s turn<span class="think" aria-label="thinking"><i></i><i></i><i></i></span></span></div></div>` + hand(v, false);
  if (v.p !== T.seat) return row('One moment', '') + hand(v, false);
  if (v.ph === 1 || v.ph === 2) {
    const k = v.conflict, c = k.war ? k.col : 0, max = v.hand[c], n = T.sup ?? 0, mine = k.att === T.seat, kk = mine ? { ...k, ca: n } : k;
    return `<div class="ft">${fightCard(kk, mine ? {} : { cd: n })}<p class="note">${max ? '' : `You hold no ${TN[c]}s. `}${supportNote(k, n)}</p><div class="pickrow"><div class="pick" role="group" aria-label="Support">${Array.from({ length: max + 1 }, (_, i) => `<button data-do="sup" data-v="${i}" id="sup${i}" aria-pressed="${n === i}">${i ? '+' + i : '0'}${i ? ico('t' + c) : ''}</button>`).join('')}</div>${b(n ? `Add ${n} in support` : 'Add none', 'support', 'go')}</div></div>`;
  }
  if (v.ph === 3) return row('Two wars. Which first?', 'Strengths are before support') + `<div class="ft">${v.wars.map(k => { const m = k.att === T.seat ? [k.ba, k.bd] : [k.bd, k.ba]; return `<button data-do="war" data-v="${k.col}" id="war${k.col}">${ico('t' + k.col)} ${cap(CN[k.col])}: you ${m[0]}, Program ${m[1]}</button>`; }).join('')}</div>`;
  if (v.ph === 4) {
    const ms = T.legal.filter(m => m[0] === 7), many = new Set(ms.map(m => m[1])).size > 1;
    return row(T.ghost ? bigWords(T.ghost) : 'Build a monument?', T.pv ? forecast(T.pv, T.seat).join('. ') : 'It pays 1 point of each colour at the end of your turn, if your leader is joined to it') + `<div class="pick">${ms.map((m, i) => `<button data-do="mon" data-v="${i}" id="mon${i}" aria-pressed="${!!T.ghost && same(m, T.ghost)}">${PAIR[m[2]].map(c => ico('t' + c)).join('')}${cap(CN[PAIR[m[2]][0]])}, ${CN[PAIR[m[2]][1]]}${many ? ' ' + sq(m[1]) : ''}</button>`).join('')}</div><div class="acts" style="margin-top:12px">${b('Build', 'ok', 'go', T.ghost ? '' : 'disabled')}${b('No monument', 'nomon')}</div>`;
  }
  if (v.ph === 5) return row('Which treasure stays?', 'Your trader takes the others', b('Leave it here', 'ok', 'go', T.ghost ? '' : 'disabled'));
  // ordinary action
  let h, s, acts = ''; const g = T.ghost, sel = T.sel;
  if (g) { h = bigWords(g); s = T.pv ? forecast(T.pv, T.seat).join('. ') : ''; acts = b('Undo', 'undo') + b('Confirm', 'ok', 'go'); }
  else if (sel && sel.k === 'swap') { h = T.swap.size ? `Swap ${pl(T.swap.size, 'tile')}?` : 'Swap which tiles?'; s = T.swap.size ? '' : 'Tap them in your hand'; acts = b('Undo', 'undo') + b('Swap', 'ok', 'go', T.swap.size ? '' : 'disabled'); }
  else if (sel) { const n = targets().length; h = sel.k === 'cata' ? 'Catastrophe' : sel.k === 'lead' ? cap(LN[sel.c]) : cap(TN[sel.c]); s = n ? 'Tap a lit square' : 'Nowhere to go'; if (sel.k === 'lead') { const on = v.lead[T.seat][sel.c] < 255; if (on) acts = b('Take off', 'wd'); } acts = b('Undo', 'undo') + acts; }
  else { h = `Your turn, action ${3 - v.left} of 2`; s = 'Choose a tile or a leader'; if (T.last !== undefined && T.last < T.n && v.left === 2) { acts = b('Show its turn', 'replay'); } }
  if (T.err) return row(T.err, '', acts || b('Undo', 'undo'), 'err') + hand(v, true);
  if (T.info) [h, s] = T.info;
  return row(h, s, acts) + hand(v, true);
}
function hand(v, on) {
  if (T.look !== null) v = views.get(T.look + 1) || v; const l = []; v.hand.forEach((n, c) => { for (let i = 0; i < n; i++) l.push(c); }); const s = T.sel || {}, dis = on ? '' : 'disabled';
  return `<div class="${on ? '' : 'off'}"><div class="hand" role="group" aria-label="Your tiles">${l.map((c, i) => `<button class="pc" ${dis} data-do="tile" data-v="${c}" data-i="${i}" id="h${i}" aria-label="${TN[c]}" title="${cap(TN[c])}, ${CN[c]}" aria-pressed="${s.k === 'swap' ? T.swap.has(i) : s.k === 'tile' && s.i === i}">${ico('t' + c)}</button>`).join('')}</div>
  <div class="hand" role="group" aria-label="Your leaders and other actions">${[0, 1, 2, 3].map(c => { const p = v.lead[T.seat][c]; return `<button class="pc ${p < 255 ? 'away' : ''}" ${dis} data-do="lead" data-v="${c}" id="ld${c}" aria-label="${LN[c]}${p < 255 ? ' on ' + sq(p) : ''}" title="${cap(LN[c])}, ${CN[c]}" aria-pressed="${s.k === 'lead' && s.c === c}">${ico('l0' + c)}${p < 255 ? `<small>${sq(p)}</small>` : ''}</button>`; }).join('')}<button class="pc" ${dis || (v.cats[T.seat] ? '' : 'disabled')} data-do="cata" id="cata1" aria-label="Catastrophe, ${v.cats[T.seat]} left" title="Catastrophe" aria-pressed="${s.k === 'cata'}">${v.cats[T.seat] ? ico('cata') + `<small>${v.cats[T.seat]}</small>` : ''}</button><button class="pc sw" ${dis} data-do="swap" id="swap1" aria-label="Swap tiles" title="Swap tiles" aria-pressed="${s.k === 'swap'}"><svg class="i" viewBox="0 0 100 100"><rect x="3" y="3" width="94" height="94" rx="11" fill="var(--fill)" stroke="var(--line)" stroke-width="3"/><path d="M24 40h46M56 24l17 16-17 16M76 64H30M44 48 27 64l17 16" fill="none" stroke="var(--teal)" stroke-width="7" stroke-linecap="round" stroke-linejoin="round"/></svg></button></div></div>`;
}
function logHtml() {
  let o = '', turn = null, buf = []; const flush = () => { if (turn !== null) o = `<div class="tn">${ico(buf[0].f.act === T.seat ? 'd0' : 'd1')}Turn ${turn + 1}, ${N(buf[0].f.act)}</div>` + buf.map(({ f, i }) => `<button class="lg ${T.look === i ? 'at' : ''}" data-do="look" data-v="${i}" id="lg${i}">${headline(f, T.seat)}${(e => e.length ? `<span>${e.join('. ')}</span>` : '')(effects(f, T.seat))}</button>`).join('') + o; };
  T.log.forEach((f, i) => { if (f.turn !== turn) { flush(); turn = f.turn; buf = []; } buf.push({ f, i }); }); flush();
  return (T.view ? `<div class="tn end">${pl(T.view.bag, 'tile')} in the bag, ${pl(T.view.tr.length, 'treasure')} on the board</div>` : '') + (T.view && T.n < 2 ? HINT : '') + o;
}
const HINT = `<div class="hint"><p>${ico('t0')}${ico('l00')}<span>Same sign, same colour: a leader scores for tiles of its own sign laid in its kingdom.</span></p><p>${ico('d0')}${ico('d1')}<span>Horned leaders are yours, maned ones are Program’s.</span></p></div>`;
if (!store.get('tigris-seen')) $('dn').insertAdjacentHTML('afterend', HINT);
let logKey = '', fightSeen = '';
function keepInView(cells) { // on a phone, scroll so a conflict is not hidden behind the tray
  const r = $('board').getBoundingClientRect(), k = r.height / (board.rot ? 1690 : 1190), ys = cells.map(c => r.top + (board.xy(c)[1] + 60) * k), lo = Math.min(...ys) - 12, hi = Math.max(...ys) + 100 * k + 12, lim = $('tray').getBoundingClientRect().top;
  if (hi > lim) scrollBy({ top: Math.min(hi - lim, Math.max(0, lo)), behavior: 'smooth' }); else if (lo < 0) scrollBy({ top: lo, behavior: 'smooth' });
}
function render() {
  if (!T.view) return; const act = document.activeElement && document.activeElement.id;
  $('main').classList.toggle('review', !!T.review); layout(); drawBoard();
  const v = T.review ? views.get(T.review.at) || T.view : T.look !== null ? views.get(T.look + 1) || T.view : T.view;
  $('scores').className = T.review || innerHeight < 560 || document.body.classList.contains('small') ? 'mini' : ''; $('scores').innerHTML = scoreRow(v, T.seat) + scoreRow(v, 1 - T.seat);
  $('tray').innerHTML = T.review ? trayReview() : trayPlay();
  const k = T.review ? 'r' : T.log.length + ':' + T.look + ':' + T.n; if (T.review) $('log').innerHTML = listReview(); else if (k !== logKey) { const y = $('log').scrollTop; $('log').innerHTML = logHtml(); $('log').scrollTop = T.look === null ? 0 : y; } logKey = k;
  $('chart').hidden = !T.review; if (T.review) drawChart();
  if (document.body.classList.contains('small') && !T.review && v.conflict && fightSeen !== T.n + ':' + T.look) { fightSeen = T.n + ':' + T.look; keepInView([...(v.unif ? [v.unif[0]] : []), v.lead[0][v.conflict.col], v.lead[1][v.conflict.col]].filter(c => c < 255)); }
  if (act && $(act) && document.activeElement !== $(act)) $(act).focus({ preventScroll: true });
}
function layout() { const w = innerWidth, h = innerHeight, small = w / h <= 1 || w <= 820 && w / h < 1.5, hh = h - 288, p = small && (w < 560 || Math.min(w / 11.9, hh / 16.9) > Math.min(w / 16.9, hh / 11.9)); document.body.classList.toggle('small', small); board.setRot(p); document.documentElement.style.setProperty('--ar', p ? 1190 / 1690 : 1690 / 1190); }
addEventListener('resize', () => { layout(); render(); });

// ---------- review
let pool = [];
const odds = r => !r ? null : r.cmp ? r.cmp.reduce((a, b) => b.win > a[0] ? [b.win, b.se] : a, [-1, 0]) : r.chance; // win chance at a position: with the better of the two moves, when it was the person's choice
function stopReview() { for (const w of pool) w.close(); pool = []; }
const hash = s => { let h = 5381; for (const c of s) h = (h * 33 ^ c.charCodeAt(0)) >>> 0; return h.toString(36); };
async function openReview() {
  if (!T.log.length) return; stopReview(); T.look = null; clear(); const key = hash(saved), R = T.review = { at: 0, n: T.n, r: [], key, done: 0, tab: null };
  try { const o = JSON.parse(store.get(RKEY) || 'null'); if (o && o.key === key + PLAYER && o.v === 3) { R.r = o.r; R.done = o.r.filter(Boolean).length; } } catch { }
  for (let i = 0; i <= T.n; i++) await viewAt(i); T.log = await E.call('log', 0);
  R.at = Math.max(0, T.log.findIndex(f => f.p === T.seat)); render(); scrollTo(0, 0);
  const todo = []; for (let i = 0; i <= T.n; i++) if (!R.r[i]) todo.push(i); if (!todo.length) { pickWorst(R); return; }
  const k = E.worker ? Math.max(1, Math.min(4, (navigator.hardwareConcurrency || 2) - 1)) : 1; let paint = 0;
  for (let w = 0; w < k; w++) {
    const e = E.worker ? connect(WASM, WEIGHTS) : E; if (E.worker) pool.push(e);
    (async () => {
      if (e !== E) await e.call('restore', saved);
      while (todo.length && T.review === R) { const i = todo.shift(); try { R.r[i] = await e.call('look', { i, ...LOOK }); } catch (x) { R.r[i] = { i, chance: null }; if (x) R.fail = x.message; } if (T.review !== R) return; R.done++; if (performance.now() - paint > 350 || R.done > R.n) { paint = performance.now(); render(); } }
      if (T.review === R && R.done > R.n && !R.stored) { R.stored = 1; store.set(RKEY, JSON.stringify({ v: 3, key: key + PLAYER, r: R.r })); stopReview(); if (!R.touched) pickWorst(R); render(); }
    })();
  }
}
const costly = R => R.r.filter(r => r && r.cmp).map(r => ({ r, v: verdict(r) })).filter(x => !x.v.best && !x.v.close).sort((a, b) => b.v.d - a.v.d).slice(0, 8);
function pickWorst(R) { const c = costly(R)[0]; if (c) R.at = c.r.i; render(); }
function go(i, user = true) { const R = T.review; if (!R) return; R.at = Math.max(0, Math.min(R.n, i)); if (user) R.touched = 1; render(); }
function drawReviewBoard() {
  const R = T.review, i = R.at, v = views.get(i), f = T.log[i], r = R.r[i], o = { seat: T.seat }; if (!v) return;
  if (v.conflict) o.sides = { a: v.conflict.cellsA, d: v.conflict.cellsD };
  if (f && f.p === T.seat) { o.marks = []; const m = f.m, b = r && r.cmp && !r.same ? r.moves[1] : null, cellOf = m => m[0] === 2 ? v.lead[T.seat][m[1]] : at(m), one = b && cellOf(b) >= 0 && cellOf(b) === cellOf(m) && ![4, 5, 6, 8].includes(b[0]) && ![4, 5, 6, 8].includes(m[0]); const near = b && b[0] !== 4 && m[0] !== 4 && b[0] !== 5 && b[0] !== 6 && b[0] !== 8 && m[0] !== 8 && Math.abs(board.xy(cellOf(b))[1] - board.xy(cellOf(m))[1]) < 50 && Math.abs(board.xy(cellOf(b))[0] - board.xy(cellOf(m))[0]) < 250; if (b && !one) o.marks.push({ move: b, kind: 'alt', label: 'Program', below: near, cell: b[0] === 2 ? cellOf(b) : undefined }); if ([0, 1, 2, 3, 7, 9].includes(m[0])) o.marks.push({ move: m, kind: 'you', label: one ? 'Same square' : 'You', cell: m[0] === 2 ? cellOf(m) : undefined }); if (m[0] === 1 && f.from < 255) o.arrow = [f.from, m[2]]; }
  else if (f) { Object.assign(o, marksOf(f)); board.draw(views.get(i + 1), o); return; }
  board.draw(v, o);
}
function trayReview() {
  const R = T.review, i = R.at, f = T.log[i], r = R.r[i], b = (l, a, c = '', x = '') => `<button class="${c}" data-do="${a}" id="r-${a}" ${x}>${l}</button>`, nav = (say = '') => `<div class="acts">${say ? `<span class="pill">${say}</span>` : ''}${b('Back', 'rprev', '', i <= 0 ? 'disabled' : '')}${b('Next', 'rnext', '', i >= R.n ? 'disabled' : '')}${b('Close', 'leave', 'quiet')}</div>`;
  if (!f) { const w = T.view.over || T.over; return `<div class="rv"><h2>${w ? 'The end' : 'The game so far'}</h2><p>${w ? `You ${T.view.fin[T.seat].join(', ')}. Program ${T.view.fin[1 - T.seat].join(', ')}.` : ''}</p>${nav()}</div>`; }
  const e = effects(f, T.seat), bar = (cls, name, p, se) => `<div class="${cls}"><span>${name}</span><b>${pct(p)}${se ? ` ± ${Math.max(1, Math.round(196 * se))}` : ''}</b><u><i style="width:${pct(p)}"></i></u></div>`;
  let h = `<div class="rv"><h2>${headline(f, T.seat)}</h2>${e.length ? `<p class="ef">${e.join('. ')}.</p>` : ''}`, say = '';
  if (!r) h += '<p class="note">Still working on this move.</p>';
  else if (r.cmp) {
    const v = verdict(r), m = r.cmp[0], a = r.cmp[1];
    if (r.same) h += `<div class="bars">${bar('me', 'Your move, and the program’s choice', m.win, m.se)}</div>`, say = 'The program would play the same.';
    else h += `<div class="bars">${bar('me', 'You: ' + moveWords(r.moves[0]), m.win, m.se)}${bar('', 'Program: ' + moveWords(r.moves[1]), a.win, a.se)}</div>`, say = v.close ? 'Too close to call.' : v.best ? `Your move looks better, by ${gap(r)}%.` : `${v.sure ? 'Clearly' : 'Probably'} cost you ${gap(r)}%.`;
  } else if (r.chance) h += `<div class="bars">${bar('me', 'Your win chance', (odds(R.r[i + 1]) || r.chance)[0], 0)}</div>`;
  return h + nav(say) + whyHtml(r) + '</div>';
}
function whyHtml(r) { const l = r && r.cmp ? why(r) : []; return l.length ? `<div class="why">${l.map(s => `<p>${s}</p>`).join('')}</div>` : ''; }
function listReview() {
  const R = T.review, c = costly(R), all = R.done > R.n;
  return whyHtml(R.r[R.at]) + `<div class="sub">${c.length ? 'Moves that cost most' : all ? 'No move clearly cost you' : 'Looking for costly moves'}</div>` + c.map(({ r, v }) => `<button class="wm ${R.at === r.i ? 'at' : ''}" data-do="rgo" data-v="${r.i}" id="wm${r.i}"><b>${cap(moveWords(r.moves[0]))}</b><span>Turn ${T.log[r.i].turn + 1}. Program: ${moveWords(r.moves[1])}</span><em>−${gap(r)}</em></button>`).join('') + (c.length ? `<div class="tn foot">Points of win chance lost, as the program judges it. “Tries” are ${LOOK.cmp} simulated games of four turns after each move, from what you knew. The ± covers luck in them, not the program’s own misjudgement.</div>` : '');
}
let geo = null;
function drawChart() {
  const R = T.review, el = $('chart'); if (!el.firstChild) el.innerHTML = '<div class="hd"><b>Your win chance</b><span id="ctip"></span></div><svg id="line" role="img" aria-label="Your win chance through the game"></svg><progress id="prog" max="1"></progress>';
  const s = $('line'), W = s.clientWidth || 340, H = s.clientHeight || 130, L = 36, B = 6, n = R.n, X = i => L + (W - L - 10) * i / Math.max(1, n), Y = p => B + (H - 2 * B) * (1 - p); geo = { L, W, n };
  const p = []; for (let i = 0; i <= n; i++) if (odds(R.r[i])) p.push([i, ...odds(R.r[i])]);
  let h = ''; for (const [q, c] of [[1, 'ax'], [.5, 'mid'], [0, 'ax']]) h += `<path class="${c}" d="M${L} ${Y(q)}H${W - 10}"/><text x="${L - 6}" y="${Y(q) + (q === 1 ? 9 : q ? 4 : 0)}" text-anchor="end">${q * 100}</text>`;
  if (p.length > 1) h += `<path class="bd" d="M${p.map(a => X(a[0]).toFixed(1) + ' ' + Y(Math.min(1, a[1] + 1.96 * a[2])).toFixed(1)).join('L')}L${p.slice().reverse().map(a => X(a[0]).toFixed(1) + ' ' + Y(Math.max(0, a[1] - 1.96 * a[2])).toFixed(1)).join('L')}z"/><path class="ln" d="M${p.map(a => X(a[0]).toFixed(1) + ' ' + Y(a[1]).toFixed(1)).join('L')}"/>`;
  h += `<path class="ph" d="M${X(R.at).toFixed(1)} ${B}V${H - B}"/>`;
  for (const { r } of costly(R)) h += `<circle class="dot" cx="${X(r.i)}" cy="${Y(odds(r)[0])}" r="5"/>`;
  const cur = R.r[R.at]; if (odds(cur)) h += `<circle class="cur" cx="${X(R.at)}" cy="${Y(odds(cur)[0])}" r="5"/>`;
  s.innerHTML = h; tip(R.at); $('prog').hidden = R.done > n; $('prog').value = R.done / (n + 1);
}
function tip(i) { const R = T.review, r = R.r[i], f = T.log[i]; $('ctip').textContent = R.done <= R.n && i === R.at ? `Reviewing move ${Math.min(R.done, R.n)} of ${R.n}` : `${f ? 'Turn ' + (f.turn + 1) : 'End'}${odds(r) ? ', ' + pct(odds(r)[0]) : ''}`; }
const ix = e => { const r = $('line').getBoundingClientRect(); const i = Math.max(0, Math.min(geo.n, Math.round((e.clientX - r.left - geo.L) / (geo.W - geo.L - 10) * geo.n))), px = (geo.W - geo.L - 10) / Math.max(1, geo.n), c = costly(T.review).map(x => x.r.i).sort((a, b) => Math.abs(a - i) - Math.abs(b - i))[0]; return c !== undefined && Math.abs(c - i) * px < 9 ? c : i; };
$('chart').addEventListener('click', e => { if (e.target.closest('#line')) go(ix(e)); });
$('chart').addEventListener('pointermove', e => { if (T.review && e.target.closest('#line')) tip(ix(e)); }); $('chart').addEventListener('pointerleave', () => T.review && tip(T.review.at));

// ---------- windows
async function textBox(err = '', keep) {
  const can = T.view && T.over; let rec = can ? await E.call('record') : '';
  $('textbody').innerHTML = (can ? `<textarea id="rec" readonly aria-label="This game">${esc(rec)}</textarea><div class="acts"><button class="go" data-do="copy" id="b-copy">Copy</button><button data-do="paste" id="b-other">Read another game</button><button class="quiet" data-do="close" id="b-tx">Close</button></div>`
    : `<p>Paste a record copied from this page to review it. Your own record is here once the game ends.</p><textarea id="recin" aria-label="Game record" placeholder="Tigris &amp; Euphrates, two players&#10;Deal …"></textarea><p class="msg err" id="recerr" style="min-height:0">${err ? `<b>${esc(err)}</b>` : ''}</p><div class="acts"><button class="go" data-do="read" id="b-read">Review this game</button><button class="quiet" data-do="close" id="b-tx">Close</button></div>`);
  if (keep) $('recin').value = keep; if (!$('d-text').open) $('d-text').showModal();
}
$('helpbody').innerHTML = `<div class="kinds">${[0, 1, 2, 3].map(c => `<div>${ico('t' + c)}${ico('l0' + c)}<span><b>${cap(TN[c])}</b> and ${LN[c]}, ${CN[c]}</span></div>`).join('')}</div><div class="kinds"><div>${ico('l03')}<i></i><span><b>Horned, ivory:</b> your leaders</span></div><div>${ico('l13')}<i></i><span><b>Maned, gold:</b> Program’s leaders</span></div><div>${ico('gem')}<i></i><span><b>Treasure.</b> A ringed one must be taken first</span></div><div>${ico('cata')}<i></i><span><b>Catastrophe.</b> Two each</span></div><div><svg class="pic" viewBox="0 0 200 200">${monument(0, 0, 2)}</svg><i></i><span><b>Monument.</b> Pays its two colours</span></div><div><svg class="i" viewBox="0 0 100 100"><path d="M10 26h80" stroke="#14100c" stroke-width="16"/><path d="M10 26h80" stroke="#fffaf0" stroke-width="9"/><path d="M10 52h80" stroke="#14100c" stroke-width="16"/><path d="M10 52h80" stroke="#f3b62c" stroke-width="9"/><path d="M10 78h80" stroke="#14100c" stroke-width="16"/><path d="M10 78h80" stroke="#ff9d3f" stroke-width="9" stroke-dasharray="16 8"/></svg><i></i><span><b>Kingdoms:</b> yours, Program’s, shared</span></div></div><p class="note" style="margin-bottom:16px">Your score is your lowest colour, treasures counting as any colour. Points are won in the open, so both scores are shown. The program is never shown your hand, and you never see its hand.</p>`;
const live = () => { T.look = null; render(); };
async function replay() { const run = T.run, end = T.n; T.busy = 'show'; for (let i = T.last; i < end && run === T.run && T.busy; i++) await step(i, run); if (run !== T.run) return; T.busy = ''; live(); }
const acts = {
  new: () => { $('newnote').hidden = !(T.log.length && !T.over); $('d-new').showModal(); }, help: () => $('d-help').showModal(), text: () => textBox(), paste: async () => { $('d-new').close(); const o = T.over; T.over = false; await textBox(); T.over = o; }, close: (v, b) => b.closest('dialog').close(),
  start: async () => { store.set('tigris-seen', '1'); const on = n => document.querySelector(`#d-new input[name=${n}]:checked`).value, first = on('first'), seat = first === 'me' ? 0 : first === 'program' ? 1 : Math.random() < .5 ? 0 : 1; $('d-new').close(); T.last = undefined; T.run++; begin(await E.call('start', { seat, level: on('level') })); },
  copy: async (v, b) => { let ok = false; try { await navigator.clipboard.writeText($('rec').value); ok = true; } catch { $('rec').focus(); $('rec').select(); try { ok = document.execCommand('copy'); } catch { } } b.textContent = ok ? 'Copied' : 'Selected, now copy it'; },
  read: async () => { const t = $('recin').value, was = T.busy; T.run++; try { const s = await E.call('read', t); $('d-text').close(); T.last = undefined; T.review = null; T.look = null; T.busy = ''; stopReview(); views.clear(); T.log = await E.call('log', 0); await sync(s); if (T.over) openReview(); else { render(); drive(); } } catch (e) { const o = T.over; T.over = false; await textBox(e.message, t); T.over = o; if (was) { T.hold = null; T.log = await E.call('log', 0); T.look = null; T.busy = ''; await sync(); drive(); } } },
  tile: (v, b) => { if (T.sel && T.sel.k === 'swap') { const i = +b.dataset.i; T.swap.has(i) ? T.swap.delete(i) : T.swap.add(i); T.err = ''; render(); } else choose({ k: 'tile', c: v, i: +b.dataset.i }); }, lead: v => choose({ k: 'lead', c: v }), cata: () => choose({ k: 'cata' }), swap: () => choose({ k: 'swap' }),
  undo: () => { if (T.ghost && T.sel && T.ghost[0] !== 2) { T.ghost = T.pv = null; T.err = ''; } else clear(); render(); }, wd: () => propose([2, T.sel.c, 0, 0, 0]),
  ok: () => { if (T.sel && T.sel.k === 'swap') { const l = []; T.view.hand.forEach((n, c) => { for (let i = 0; i < n; i++) l.push(c); }); const n = [0, 0, 0, 0]; for (const i of T.swap) n[l[i]]++; commit([4, ...n]); } else if (T.ghost) commit(T.ghost); },
  sup: v => { T.sup = v; render(); }, support: () => commit([5, T.sup ?? 0, 0, 0, 0]), war: v => commit([6, v, 0, 0, 0]), mon: v => propose(T.legal.filter(m => m[0] === 7)[v]), nomon: () => commit([8, 0, 0, 0, 0]),
  cont: () => { if (T.hold) T.hold.go(); if (T.skip) T.skip.go(); }, look: async v => { if (T.busy) return; await viewAt(v + 1); T.look = v; render(); }, prev: () => acts.look(T.look - 1), next: () => acts.look(T.look + 1), live, replay,
  review: openReview, rprev: () => go(T.review.at - 1), rnext: () => go(T.review.at + 1), rgo: v => { go(v); $('side').scrollTop = 0; if (document.body.classList.contains('small')) scrollTo({ top: 0, behavior: 'smooth' }); }, leave: () => { T.review = null; stopReview(); logKey = ''; render(); }
};
document.addEventListener('click', e => { const b = e.target.closest('[data-do]'); if (b && !b.disabled) acts[b.dataset.do](+b.dataset.v, b); });
document.addEventListener('keydown', e => { if (document.querySelector('dialog[open]')) return; if (e.key === 'Escape' && T.sel) acts.undo(); if (e.key === 'Enter' && document.activeElement === document.body && T.ghost && T.pv && !T.busy) acts.ok(); if (T.review && document.activeElement !== $('board')) { if (e.key === 'ArrowLeft') go(T.review.at - 1); if (e.key === 'ArrowRight') go(T.review.at + 1); } });
for (const d of document.querySelectorAll('dialog')) d.addEventListener('click', e => { if (e.target === d && (d.id !== 'd-new' || T.n)) d.close(); });
new ResizeObserver(() => { if (T.review) drawChart(); }).observe($('main'));

// ---------- dragging a piece from the tray
let drag = null;
$('tray').addEventListener('pointerdown', e => { const b = e.target.closest('.pc'); if (b && !b.disabled && b.dataset.do !== 'swap' && !(T.sel && T.sel.k === 'swap')) drag = { b, x: e.clientX, y: e.clientY, id: e.pointerId, el: null }; });
addEventListener('pointermove', e => {
  if (!drag || e.pointerId !== drag.id) return;
  if (!drag.el) { if (Math.hypot(e.clientX - drag.x, e.clientY - drag.y) < 9) return; const d = drag.b.dataset, v = +d.v; clear(); T.sel = d.do === 'tile' ? { k: 'tile', c: v, i: +d.i } : d.do === 'lead' ? { k: 'lead', c: v } : { k: 'cata' }; drag.el = document.createElement('div'); drag.el.className = 'fly'; drag.el.innerHTML = ico(d.do === 'tile' ? 't' + v : d.do === 'lead' ? 'l0' + v : 'cata'); document.body.append(drag.el); render(); }
  drag.el.style.transform = `translate(${e.clientX}px,${e.clientY - (e.pointerType === 'touch' ? 44 : 0)}px)`; drag.c = board.at({ clientX: e.clientX, clientY: e.clientY - (e.pointerType === 'touch' ? 44 : 0) }); board.hover(drag.c);
});
const drop = e => { if (!drag) return; const d = drag; drag = null; if (!d.el) return; d.el.remove(); noClick = performance.now(); if (e.type === 'pointerup' && d.c >= 0) tap(d.c); else render(); };
let noClick = -1e9; addEventListener('pointerup', drop); addEventListener('pointercancel', drop);
addEventListener('click', e => { if (performance.now() - noClick < 60) { e.stopPropagation(); e.preventDefault(); } }, true);

// ---------- opening
async function boot(hot) {
  const s = hot && hot.save || store.get(KEY); layout();
  if (s) try { const st = await E.call('restore', s); await begin(st); if (hot && hot.review) openReview(); return; } catch { }
  try { await begin(await E.call('start', { seat: 0, level: 'strong' })); } catch (e) { $('tray').innerHTML = '<div class="msg err"><b>This browser cannot run the game’s engine.</b><span></span></div>'; $('tray').querySelector('span').textContent = e.message; return; } $('d-new').showModal();
}
const hot = window.claude && window.claude.hot; if (hot && hot.snapshot) hot.snapshot(() => ({ save: saved, review: !!T.review }));
if (hot && hot.ready) hot.ready(d => boot(d)); else boot(hot && hot.data);
if (/^#(test|slow)$/.test(location.hash)) window.tigris = { E, T, board };
}
