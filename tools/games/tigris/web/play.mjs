// Plays whole games through the page itself and compares what is drawn with the native engine. usage: node play.mjs PAGE REPLAY OUTDIR games phone|laptop light|dark [level]
import { createRequire } from 'module'; import { execFileSync } from 'child_process'; import fs from 'fs';
const { chromium } = createRequire('/opt/node22/lib/node_modules/')('playwright');
const [, , page, replay, out, games, size, scheme, level = 'easy'] = process.argv;
const b = await chromium.launch(), ctx = await b.newContext({ viewport: size === 'phone' ? { width: 375, height: 740 } : { width: 1366, height: 768 }, hasTouch: size === 'phone', colorScheme: scheme, deviceScaleFactor: size === 'phone' ? 2 : 1 });
const p = await ctx.newPage(); let errs = 0; p.on('pageerror', e => { errs++; console.log('PAGE ERROR', e.message, e.stack?.split('\n')[1]); });
await p.goto('file://' + page + '#test'); const kinds = {}; let bad = 0, shots = {};
const shot = async n => { if (!shots[n]) { shots[n] = 1; await p.screenshot({ path: `${out}/${size}-${scheme}-${n}.png` }); } };
const click = async s => { await p.locator(s).click({ timeout: 5000 }); };
const tap = async c => { await p.evaluate(c => { const r = document.getElementById('board').getBoundingClientRect(), [X, Y] = tigris.board.xy(c), k = r.width / (tigris.board.rot ? 1190 : 1690), y = r.top + (Y + 110) * k, lim = document.getElementById('tray').getBoundingClientRect().top; if (y < 5) scrollBy(0, y - 60); else if (innerWidth < 800 && y > Math.min(innerHeight, lim) - 5) scrollBy(0, y - lim + 60); }, c); const q = await p.evaluate(c => { const r = document.getElementById('board').getBoundingClientRect(), [X, Y] = tigris.board.xy(c), k = r.width / (tigris.board.rot ? 1190 : 1690); return [r.left + (X + 110) * k, r.top + (Y + 110) * k]; }, c); await (size === 'phone' ? p.touchscreen.tap(...q) : p.mouse.click(...q)); };
const drawn = () => p.evaluate(() => { const T = tigris.T, o = { tiles: [[], [], [], []], lead: [[255, 255, 255, 255], [255, 255, 255, 255]], cat: [], tr: 0, mon: 0 }, B = tigris.board; for (const u of document.querySelectorAll('#board .play > use')) { const id = u.getAttribute('href').slice(1), X = +u.getAttribute('x'), Y = +u.getAttribute('y'), a = Math.floor(X / 100), b = Math.floor(Y / 100), c = B.rot ? (10 - a) * 16 + b : b * 16 + a, c2 = () => B.rot ? b * 16 + 10 - a : 0; void c2; const cell = B.rot ? (10 - a) * 16 + b : c; if (id[0] === 't') o.tiles[+id[1]].push(cell); else if (id[0] === 'l') o.lead[id[1] === '0' ? T.seat : 1 - T.seat][+id[2]] = cell; else if (id === 'cata') o.cat.push(cell); else if (id === 'gem') o.tr++; } o.mon = document.querySelectorAll('#board .play > g').length; const S = [...document.querySelectorAll('.sc')].map(e => [...e.querySelectorAll('.cs span')].map(x => +x.firstChild.nextSibling.textContent)); o.vp = T.seat ? [S[1], S[0]] : S; o.hand = [0, 0, 0, 0]; for (const h of document.querySelectorAll('.hand [data-do=tile]')) o.hand[+h.dataset.v]++; for (const l of o.tiles) l.sort((x, y) => x - y); return o; });
const R = Math.random, pick = l => l[Math.floor(R() * l.length)];
await p.locator('#d-new[open]').waitFor(); // the page opens this itself at the start
for (let g = 0; g < +games; g++) {
  if (!await p.locator('#d-new').evaluate(d => d.open)) await click('#b-new'); await p.locator('#lv-' + (level === 'strongest' ? 'best' : level)).check({ force: true }); await p.locator(g % 2 ? '#fs-pr' : '#fs-me').check({ force: true }); await click('#b-start'); await p.waitForTimeout(150);
  for (let k = 0; k < 4000; k++) {
    const s = await p.evaluate(() => { const T = tigris.T; return { n: T.n, over: T.over, busy: T.busy, look: T.look, hold: !!T.hold, ph: T.view.ph, p: T.view.p, seat: T.seat, legal: T.legal, hand: T.view.hand, conflict: T.view.conflict }; });
    if (s.over && !s.busy && s.look === null) break;
    if (s.hold) await shot('result');
    if (s.busy || s.look !== null) { const c = p.locator('#t-cont'); if (await c.count()) { if (R() < .05) await shot('program' + (s.hold ? 'war' : '')); await c.click({ timeout: 1000 }).catch(() => { }); } else await p.waitForTimeout(30); continue; }
    if (s.p !== s.seat || !s.legal) { await p.waitForTimeout(30); continue; }
    if (s.ph === 0 && R() < .25) { const d = await drawn(), v = await p.evaluate(() => tigris.T.view), bad1 = ['tiles', 'lead', 'cat', 'vp', 'hand'].filter(q => JSON.stringify(q === 'vp' ? d.vp.map((x, i) => x.slice(0, 4)) : d[q]) !== JSON.stringify(v[q])); if (bad1.length || d.tr !== v.tr.length || d.mon !== v.mon.length) { bad++; console.log('DRAWN DIFFERS', bad1, d.tr, v.tr.length); } }
    if (s.ph === 0) {
      let m, ty = [...new Set(s.legal.map(m => m[0]))].flatMap(t => t === 0 ? Array(12).fill(0) : t === 1 ? [1, 1, 1] : t === 2 ? (R() < .06 ? [2] : []) : t === 3 ? (R() < .15 ? [3] : []) : []), t = R() < .06 || !ty.length ? 4 : pick(ty);
      if (t === 4) { await click('#swap1'); const n = s.hand.reduce((a, c) => a + c), j = Math.floor(R() * n); await click('#h' + j); if (n > 1) await click('#h' + (j + 1) % n); await shot('swap'); await click('#t-ok'); kinds[4] = (kinds[4] || 0) + 1; continue; }
      const l = s.legal.filter(m => m[0] === t);
      if (t === 0) { let best = null; for (let q = 0; q < 14; q++) { const c = pick(l), f = await p.evaluate(m => tigris.E.call('preview', m), c), v = f.gain[s.seat].reduce((a, x) => a + x, 0) + (f.starts ? 1.5 : 0) + (f.mon ? 3 : 0) + R(); if (!best || v > best[0]) best = [v, c]; } m = best[1]; } else m = pick(l);
      if (t === 2) { await click('#ld' + m[1]); await click('#t-wd'); }
      else { if (t === 0) await p.locator(`.hand [data-do=tile][data-v="${m[1]}"]`).first().click(); else if (t === 1) await click('#ld' + m[1]); else await click('#cata1'); if (k > 90) await shot('legal' + t); await tap(t === 3 ? m[1] : m[2]); }
      await p.waitForTimeout(25); if (k > 90) await shot('ghost' + t); const gh = await p.evaluate(() => tigris.T.ghost); if (JSON.stringify(gh) !== JSON.stringify(m)) { bad++; console.log('TAP MISSED', m, gh); await p.screenshot({ path: out + '/missed.png' }); if (bad > 5) process.exit(1); continue; }
      if (R() < .05) { await click('#t-undo'); await click('#t-undo').catch(() => { }); continue; }
      await click('#t-ok'); kinds[t] = (kinds[t] || 0) + 1;
    } else if (s.ph === 1 || s.ph === 2) { const h = s.hand[s.conflict.war ? s.conflict.col : 0], n = Math.floor(R() * (h + 1)); await click('#sup' + n); await shot(s.ph === 1 ? 'attack' : 'defend'); await click('#t-support'); kinds[5] = (kinds[5] || 0) + 1; }
    else if (s.ph === 3) { await shot('wars'); await p.locator('[data-do=war]').first().click(); kinds[6] = (kinds[6] || 0) + 1; }
    else if (s.ph === 4) { if (R() < .8) { await p.locator('[data-do=mon]').first().click(); await p.waitForTimeout(40); await shot('monument'); await click('#t-ok'); kinds[7] = (kinds[7] || 0) + 1; } else { await click('#t-nomon'); kinds[8] = (kinds[8] || 0) + 1; } }
    else if (s.ph === 5) { await tap(pick(s.legal)[1]); await p.waitForTimeout(40); await shot('treasure'); await click('#t-ok'); kinds[9] = (kinds[9] || 0) + 1; }
    if (k === 60) { await p.reload(); await p.waitForTimeout(300); const n2 = await p.evaluate(() => tigris.T.n); if (n2 < s.n) { bad++; console.log('RELOAD LOST MOVES', s.n, n2); } }
  }
  await shot('over'); const f = await p.evaluate(async () => ({ seat: tigris.T.seat, seed: await tigris.E.call('seed'), moves: await tigris.E.call('moves'), v: tigris.T.view, rec: await tigris.E.call('record') }));
  const nat = execFileSync(replay, { input: [f.seat, ...f.seed, f.moves.length, ...f.moves.flat()].join(' ') }).toString().trim().split('\n'), last = JSON.parse(nat.at(-1)); const okv = JSON.stringify(last) === JSON.stringify(f.v); if (!okv) bad++;
  const back = await p.evaluate(async r => { const s = await tigris.E.call('read', r); return JSON.stringify([s.n, s.view]); }, f.rec); const okr = back === JSON.stringify([f.moves.length, f.v]); if (!okr) bad++;
  fs.writeFileSync(`${out}/record-${size}-${scheme}-${g}.txt`, f.rec); console.log(`game ${g + 1}: ${f.moves.length} moves, final ${JSON.stringify(f.v.fin)}, same as native ${okv}, record reads back ${okr}`);
}
console.log('kinds played', JSON.stringify(kinds), 'problems', bad, 'page errors', errs); await b.close();
