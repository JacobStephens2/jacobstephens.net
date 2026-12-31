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
function why(r) { // one or two sentences from the position and from playing both moves forward in the same simulated futures
  if (r.same || !r.cmp || r.cmp.length < 2) return [];
  const a = r.cmp[0], b = r.cmp[1], fa = r.f[0], fb = r.f[1], n = a.n, seat = fa.p, sgn = b.diff >= 0 ? 1 : -1, c = [];
  const ga = sum(fa.gain[seat]), gb = sum(fb.gain[seat]), oa = sum(fa.gain[1 - seat]), ob = sum(fb.gain[1 - seat]);
  if (fa.starts || fb.starts) { const st = f => f.starts.map(k => { const m = k.att === seat ? [k.ba, k.bd] : [k.bd, k.ba]; return `a ${k.war ? CN[k.col] + ' war' : 'revolt'} at ${m[0]} to ${m[1]} before support`; }); if (fa.starts && !fb.starts) c.push([.7, `Your move starts ${and(st(fa))}; the program’s starts none.`]); else if (fb.starts && !fa.starts) c.push([.7, `The program’s move starts ${and(st(fb))}.`]); }
  if (sgn * (gb - ga) > 0) c.push([.4 + .1 * Math.abs(gb - ga), ga ? `At once your move scores ${pts(fa.gain[seat])}${gb ? `, the program’s ${pts(fb.gain[seat])}` : ', the program’s nothing'}.` : `Your move scores nothing at once; the program’s scores ${pts(fb.gain[seat])}.`]);
  if (sgn * (oa - ob) > 0 && oa) c.push([.6, `Your move gives Program ${pts(fa.gain[1 - seat])} at once.`]);
  if (fb.tre[seat] !== fa.tre[seat]) c.push([.8, `At once your move takes ${pl(fa.tre[seat], 'treasure')}, the program’s ${pl(fb.tre[seat], 'treasure')}.`]);
  const S = [], f1 = x => x.toFixed(1), add = (w, text, x, y, f) => S.push([w, `${text} ${f(x)}, against ${f(y)}`]);
  for (let k = 0; k < 4; k++) {
    let d = a.lost[k] - b.lost[k]; if (sgn * d > .08) add(2.2 * Math.abs(d), `your ${LN[k]} was knocked off in`, a.lost[k], b.lost[k], pct);
    d = b.lost[4 + k] - a.lost[4 + k]; if (sgn * d > .08) add(2 * Math.abs(d), `Program’s ${LN[k]} was knocked off in`, a.lost[4 + k], b.lost[4 + k], pct);
    d = b.on[k] - a.on[k]; if (sgn * d > .12) add(1.5 * Math.abs(d), `you ended with your ${LN[k]} in play in`, a.on[k], b.on[k], pct);
    d = a.on[4 + k] - b.on[4 + k]; if (sgn * d > .12) add(1.4 * Math.abs(d), `Program ended with its ${LN[k]} in play in`, a.on[4 + k], b.on[4 + k], pct);
    d = b.vp[k] - a.vp[k]; if (sgn * d > .2) add(.45 * Math.abs(d), `your ${CN[k]} points averaged`, a.vp[k], b.vp[k], f1);
    d = a.vp[4 + k] - b.vp[4 + k]; if (sgn * d > .2) add(.4 * Math.abs(d), `Program’s ${CN[k]} points averaged`, a.vp[4 + k], b.vp[4 + k], f1);
  }
  let d = b.low[0] - a.low[0]; if (sgn * d > .1) add(1.1 * Math.abs(d), 'your lowest colour averaged', a.low[0], b.low[0], f1);
  d = a.low[1] - b.low[1]; if (sgn * d > .1) add(Math.abs(d), 'Program’s lowest colour averaged', a.low[1], b.low[1], f1);
  d = b.tre[0] - a.tre[0]; if (sgn * d > .15) add(Math.abs(d), 'your treasures won averaged', a.tre[0], b.tre[0], f1);
  S.sort((p, q) => q[0] - p[0]); c.sort((p, q) => q[0] - p[0]);
  const out = []; if (c[0]) out.push(c[0][1]);
  if (S[0]) out.push(`Played on for four turns, ${n} times each: ${S[0][1]} after the program’s move.${!c[0] && S[1] ? ' ' + cap(S[1][1]) + '.' : ''}`);
  if (!out.length && !verdict(r).close) out.push('No single point, leader or treasure explains the gap. It is how the program judges the positions reached four turns on.');
  return out;
}
const gap = r => Math.abs(Math.round(100 * r.cmp[1].win) - Math.round(100 * r.cmp[0].win)) || 1; // as shown, so it agrees with the two figures beside it
