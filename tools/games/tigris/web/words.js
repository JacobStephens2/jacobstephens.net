// Plain sentences, each made only from facts the engine reported.
const TN = ['temple', 'farm', 'market', 'settlement'], LN = ['priest', 'farmer', 'trader', 'king'], CN = ['red', 'blue', 'green', 'black'], LEVEL = { easy: 'Easy', strong: 'Strong', strongest: 'Strongest' };
const sq = c => String.fromCharCode(65 + (c >> 4)) + ((c & 15) + 1), sum = a => a.reduce((x, y) => x + y, 0), and = l => l.length < 2 ? l.join('') : l.slice(0, -1).join(', ') + ' and ' + l[l.length - 1], cap = s => s[0].toUpperCase() + s.slice(1), pl = (n, w) => `${n} ${w}${n === 1 ? '' : 's'}`, pct = x => Math.round(100 * x) + '%';
const pts = g => and(g.map((n, c) => n ? `${n} ${CN[c]}` : '').filter(Boolean));
function moveWords(m, hidden) { // as an instruction, no subject
  const [t, a, b, c, d] = m;
  switch (t) {
    case 0: return `${TN[a]} at ${sq(b)}`; case 1: return `${LN[a]} to ${sq(b)}`; case 2: return `take the ${LN[a]} off the board`; case 3: return `catastrophe at ${sq(a)}`;
    case 4: return hidden ? `swap ${pl(a, 'tile')}` : `swap ${and([a, b, c, d].map((n, i) => n ? pl(n, TN[i]) : '').filter(Boolean))}`;
    case 5: return a ? `add ${a} in support` : 'add no support'; case 6: return `fight the ${CN[a]} war first`; case 7: return `${CN[PAIR[b][0]]} and ${CN[PAIR[b][1]]} monument at ${sq(a)}`; case 8: return 'no monument'; case 9: return `leave the treasure at ${sq(a)}`;
  }
}
const short = m => m[0] === 0 || m[0] === 1 ? cap(moveWords(m)) : cap(moveWords(m));
function headline(f, seat) { // what a side did
  const me = f.p === seat, W = me ? 'You' : 'Program', [t, a, b] = f.m;
  switch (t) {
    case 0: return `${W} placed a ${TN[a]} at ${sq(b)}`; case 1: return f.from < 255 ? `${W} moved the ${LN[a]} to ${sq(b)}` : `${W} placed the ${LN[a]} at ${sq(b)}`; case 2: return `${W} took the ${LN[a]} off the board`; case 3: return `${W} used a catastrophe at ${sq(a)}`;
    case 4: return `${W} ${f.hidden ? 'swapped ' + pl(a, 'tile') : 'swapped ' + moveWords(f.m).slice(5)}`; case 5: return `${W} added ${a ? a : 'no'} support`; case 6: return `${W} chose the ${CN[a]} war first`; case 7: return `${W} built the ${CN[PAIR[b][0]]} and ${CN[PAIR[b][1]]} monument at ${sq(a)}`; case 8: return `${W} built no monument`; case 9: return `${W} left the treasure at ${sq(a)}`;
  }
}
function fight(f) { const k = f.conflict; return { ...k, A: k.ba + (k.ca ?? 0), D: k.bd + (f.cd ?? 0) }; }
function effects(f, seat) { // consequences, as short sentences
  const o = [], N = p => p === seat ? 'You' : 'Program';
  if (f.won !== undefined) { const k = fight(f), w = f.won === k.att ? [k.A, k.D] : [k.D, k.A], tie = k.A === k.D; o.push(`${N(f.won)} won the ${k.war ? CN[k.col] + ' war' : 'revolt'}, ${w[0]} to ${w[1]}${tie ? ' (ties go to the defender)' : ''}`); }
  if (f.starts) o.push(f.starts[0].war ? `This starts ${f.starts.length > 1 ? f.starts.length + ' wars: ' : 'a war over '}${and(f.starts.map(k => CN[k.col]))}` : 'This starts a revolt');
  for (const p of [seat, 1 - seat]) if (sum(f.gain[p])) o.push(`${N(p)} scored ${pts(f.gain[p])}`);
  for (const p of [seat, 1 - seat]) if (f.tre[p]) o.push(`${N(p)} took ${pl(f.tre[p], 'treasure')}`);
  const lost = p => f.lost.filter(l => l[0] === p).map(l => LN[l[1]]);
  for (const p of [seat, 1 - seat]) if (lost(p).length) o.push(`${p === seat ? 'Your' : 'Program’s'} ${and(lost(p))} left the board`);
  if (f.won !== undefined && f.gone.length) o.push(`${pl(f.gone.length, 'tile')} removed`);
  if (sum(f.inc)) o.push(`${N(f.act)} drew ${pts(f.inc)} from monuments`);
  if (f.over) o.push('The game is over');
  return o;
}
function forecast(f, seat) { // before confirming; hidden things never appear here
  const o = [], N = p => p === seat ? 'You score' : 'Program scores';
  if (f.starts) for (const k of f.starts) { const mine = k.att === seat ? [k.ba, k.bd] : [k.bd, k.ba]; o.push(`${k.war ? cap(CN[k.col]) + ' war' : 'Revolt'}: you ${mine[0]}, Program ${mine[1]} before support`); }
  for (const p of [seat, 1 - seat]) if (sum(f.gain[p])) o.push(`${N(p)} ${pts(f.gain[p])}`);
  for (const p of [seat, 1 - seat]) if (f.tre[p]) o.push(`${p === seat ? 'You take' : 'Program takes'} ${pl(f.tre[p], 'treasure')}`);
  for (const p of [seat, 1 - seat]) { const l = f.lost.filter(l => l[0] === p).map(l => LN[l[1]]); if (l.length) o.push(`${p === seat ? 'Your' : 'Program’s'} ${and(l)} ${l.length > 1 ? 'leave' : 'leaves'} the board`); }
  if (f.mon) o.push('You may build a monument');
  if (sum(f.inc)) o.push(`Monuments pay you ${pts(f.inc)}`);
  if (f.over) o.push('This ends the game');
  if (!o.length && f.m[0] === 0) o.push('No one scores');
  return o;
}
function verdict(r) { // how sure the comparison is
  const alt = r.cmp[r.same ? 0 : 1], d = r.same ? 0 : alt.diff, noise = Math.max(2 * (alt.dse || 0), .02);
  return { d, close: Math.abs(d) < noise, sure: Math.abs(d) > 2 * noise, best: r.same || d <= 0 };
}
function why(r) { // one or two reasons, from the position and from playing both moves on in the same simulated futures; only what a strong player would use
  if (r.same || !r.cmp || r.cmp.length < 2) return [];
  const [a, b] = r.cmp, [fa, fb] = r.f, seat = fa.p, sgn = b.diff >= 0 ? 1 : -1, S = [], f1 = x => x.toFixed(1), tail = ' after the program’s move';
  const add = (w, about, text, x, y, f) => { if (f(x) !== f(y)) S.push({ w, about, s: `${text} ${f(x)}`, y: f(y), pc: f === pct }); };
  const rank = c => r.vp[0].filter(v => v < r.vp[0][c]).length, weak = c => rank(c) < 2 ? 1 : .35, m0 = r.moves[0][0], m1 = r.moves[1][0];
  // the conflict under way, or the one a move starts
  const odds = (m, f) => m.fight === null ? '' : m.fight > .985 ? 'which you win' : m.fight < .015 ? 'which you lose' : `which you win in ${pct(m.fight)} of tries`, start = f => and(f.starts.map(k => `a ${k.war ? CN[k.col] + ' war' : `revolt between ${LN[k.col]}s`}`));
  let first = '';
  if (m0 === 5 && a.fight !== null && b.fight !== null && sgn * (b.fight - a.fight) > .04) { const say = (m, x) => x > .985 ? 'wins' : x < .015 ? 'loses' : `wins ${pct(x)} of the time`, n = m => m[1] ? 'adding ' + m[1] : 'adding none'; first = `${cap(n(r.moves[0]))} ${say(0, a.fight)}; ${n(r.moves[1])} ${say(0, b.fight)}.`; }
  else if (fa.starts && !fb.starts && (sgn > 0 ? a.fight < .6 : a.fight > .5)) first = `Your move starts ${start(fa)}, ${odds(a)}.`;
  else if (fb.starts && !fa.starts && (sgn > 0 ? b.fight > .4 : b.fight < .5)) first = `The program’s move starts ${start(fb)}, ${odds(b)}.`;
  else if (fa.starts && fb.starts && sgn * (b.fight - a.fight) > .08) first = `Your move starts ${start(fa)}, ${odds(a)}; the program’s starts ${start(fb)}, ${odds(b)}.`;
  if (!first && fa.tre[seat] !== fb.tre[seat] && sgn * (fb.tre[seat] - fa.tre[seat]) > 0) first = fb.tre[seat] > fa.tre[seat] ? `The program’s move takes ${pl(fb.tre[seat], 'treasure')} at once; yours takes ${fa.tre[seat] || 'none'}.` : `Your move takes ${pl(fa.tre[seat], 'treasure')} at once; the program’s takes ${fb.tre[seat] || 'none'}.`;
  if (!first && m0 < 2 && sum(fa.gain[1 - seat]) > sum(fb.gain[1 - seat]) && sgn > 0) { const c = fa.gain[1 - seat].findIndex(x => x), low = r.vp[1][c] === Math.min(...r.vp[1]); first = `Your move gives Program ${pts(fa.gain[1 - seat])}${low ? ', its lowest colour' : ''}.`; }
  if (!first && sgn > 0) { const c = [0, 1, 2, 3].find(c => fb.gain[seat][c] > fa.gain[seat][c] && r.vp[0][c] === Math.min(...r.vp[0])); if (c !== undefined && sum(r.vp[0]) > 0) first = `The program’s move scores ${fb.gain[seat][c]} ${CN[c]} at once, your lowest colour.`; }
  for (let k = 0; k < 4; k++) {
    let d = a.lost[k] - b.lost[k]; if (sgn * d > .1) add((1 + weak(k)) * Math.abs(d), 'm' + k, `Your ${LN[k]} fell within four turns in`, a.lost[k], b.lost[k], pct);
    d = b.lost[4 + k] - a.lost[4 + k]; if (sgn * d > .1) add(1.7 * Math.abs(d), 't' + k, `Program’s ${LN[k]} fell within four turns in`, a.lost[4 + k], b.lost[4 + k], pct);
    d = b.on[k] - a.on[k]; if (sgn * d > .2) add(.9 * weak(k) * Math.abs(d), 'm' + k, `Four turns on, your ${LN[k]} was on the board in`, a.on[k], b.on[k], pct);
    d = a.on[4 + k] - b.on[4 + k]; if (sgn * d > .25) add(.8 * Math.abs(d), 't' + k, `Four turns on, Program’s ${LN[k]} was on the board in`, a.on[4 + k], b.on[4 + k], pct);
    d = b.vp[k] - a.vp[k]; if (sgn * d > .5) add(.5 * weak(k) * Math.abs(d), 'm' + k, `In four turns you scored on average`, a.vp[k], b.vp[k], x => f1(x) + ' ' + CN[k]);
    d = a.vp[4 + k] - b.vp[4 + k]; if (sgn * d > 1) add(.3 * Math.abs(d), 't' + k, `In four turns Program scored on average`, a.vp[4 + k], b.vp[4 + k], x => f1(x) + ' ' + CN[k]);
  }
  let d = b.low[0] - a.low[0]; if (sgn * d > .25) add(1.1 * Math.abs(d), 'low', 'Four turns on, your lowest colour averaged', a.low[0], b.low[0], f1);
  d = a.low[1] - b.low[1]; if (sgn * d > .25) add(Math.abs(d), 'tlow', 'Four turns on, Program’s lowest colour averaged', a.low[1], b.low[1], f1);
  d = b.tre[0] - a.tre[0]; if (sgn * d > .2) add(.9 * Math.abs(d), 'tre', 'In four turns you took on average', a.tre[0], b.tre[0], x => f1(x) + ' treasures');
  d = a.tre[1] - b.tre[1]; if (sgn * d > .2) add(.9 * Math.abs(d), 'ttre', 'In four turns Program took on average', a.tre[1], b.tre[1], x => f1(x) + ' treasures');
  d = b.inc[0] - a.inc[0]; if (sgn * d > .5) add(.6 * Math.abs(d), 'inc', 'In four turns monuments paid you on average', a.inc[0], b.inc[0], f1);
  d = a.inc[1] - b.inc[1]; if (sgn * d > .5) add(.5 * Math.abs(d), 'tinc', 'In four turns monuments paid Program on average', a.inc[1], b.inc[1], f1);
  S.sort((p, q) => q.w - p.w); const out = first ? [first] : [], used = new Set;
  for (const q of S) { if (out.length > 1 || q.w < .2) break; if (used.has(q.about)) continue; used.add(q.about); out.push(`${q.s}${q.pc ? ' of tries' : ''}, against ${q.y}${used.size > 1 ? '' : tail}.`); }
  if (!out.length && !verdict(r).close) out.push('No single fight, leader or colour explains the gap.');
  return out;
}
const gap = r => Math.abs(Math.round(100 * r.cmp[1].win) - Math.round(100 * r.cmp[0].win)) || 1; // as shown, so it agrees with the two figures beside it
