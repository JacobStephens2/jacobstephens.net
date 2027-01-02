// Runs in a worker (or on the page if workers are refused). Holds the whole truth of the game; hands out only what the person may see.
function Engine(bytes, weights) {
  const TN = ['temple', 'farm', 'market', 'settlement'], LN = ['priest', 'farmer', 'trader', 'king'], CN = ['red', 'blue', 'green', 'black'];
  const PAIR = [[0, 1], [0, 2], [0, 3], [1, 2], [1, 3], [2, 3]];
  let x, G = null, ready = (async () => {
    const wasi = new Proxy({}, { get: (_, k) => k === 'clock_time_get' ? (a, b, p) => { new DataView(x.memory.buffer).setBigUint64(p, BigInt(Date.now()) * 1000000n, true); return 0; } : () => 0 });
    x = (await WebAssembly.instantiate(bytes, { wasi_snapshot_preview1: wasi })).instance.exports;
    x._initialize && x._initialize();
    if (weights && weights.length) { put(weights); if (!x.load(weights.length)) throw Error('weights'); }
  })();
  const put = a => { const p = x.inbuf(a.length); new Uint8Array(x.memory.buffer, p, a.length).set(a); };
  const S = p => { const u = new Uint8Array(x.memory.buffer); let e = p; while (u[e]) e++; return JSON.parse(new TextDecoder().decode(u.slice(p, e))); };
  const rnd = () => (Math.random() * 4294967296) >>> 0;
  const sq = c => String.fromCharCode(65 + (c >> 4)) + ((c & 15) + 1);
  const cell = s => { const m = /^([A-K])(\d+)$/i.exec(s); if (!m || +m[2] < 1 || +m[2] > 16) throw Error('No square ' + s); return (m[1].toUpperCase().charCodeAt(0) - 65) * 16 + +m[2] - 1; };
  const code = s => ((BigInt(s[1]) << 32n) | BigInt(s[0])).toString(36);
  const uncode = t => { let v = 0n; for (const ch of t.toLowerCase()) { const d = parseInt(ch, 36); if (isNaN(d)) throw Error('Bad deal code'); v = v * 36n + BigInt(d); } return [Number(v & 0xffffffffn), Number((v >> 32n) & 0xffffffffn)]; };
  function say(m) {
    const [t, a, b, c, d] = m;
    switch (t) {
      case 0: return TN[a] + ' ' + sq(b); case 1: return LN[a] + ' ' + sq(b); case 2: return 'withdraw ' + LN[a]; case 3: return 'catastrophe ' + sq(a);
      case 4: return 'swap ' + [a, b, c, d].map((n, i) => n ? n + ' ' + TN[i] : '').filter(Boolean).join(' + ');
      case 5: return 'support ' + a; case 6: return CN[a] + ' war first'; case 7: return 'monument ' + CN[PAIR[b][0]] + '-' + CN[PAIR[b][1]] + ' ' + sq(a); case 8: return 'no monument'; case 9: return 'keep ' + sq(a);
    }
  }
  function unsay(s) {
    s = s.trim().toLowerCase().replace(/s\b(?=\s|$|\+)/g, m => m); let m;
    if (s === 'no monument') return [8, 0, 0, 0, 0];
    if ((m = /^withdraw (\w+)$/.exec(s)) && LN.includes(m[1])) return [2, LN.indexOf(m[1]), 0, 0, 0];
    if ((m = /^catastrophe (\w+)$/.exec(s))) return [3, cell(m[1]), 0, 0, 0];
    if (s.startsWith('swap ')) { const n = [0, 0, 0, 0]; for (const q of s.matchAll(/(\d+) (temple|farm|market|settlement)/g)) n[TN.indexOf(q[2])] += +q[1]; return [4, ...n]; }
    if ((m = /^support (\d+)$/.exec(s))) return [5, +m[1], 0, 0, 0];
    if ((m = /^(red|blue|green|black) war first$/.exec(s))) return [6, CN.indexOf(m[1]), 0, 0, 0];
    if ((m = /^monument (\w+)-(\w+) (\w+)$/.exec(s))) return [7, cell(m[3]), PAIR.findIndex(p => CN[p[0]] === m[1] && CN[p[1]] === m[2]), 0, 0];
    if ((m = /^keep (\w+)$/.exec(s))) return [9, cell(m[1]), 0, 0, 0];
    if ((m = /^(\w+) (\w+)$/.exec(s))) { if (TN.includes(m[1])) return [0, TN.indexOf(m[1]), cell(m[2]), 0, 0]; if (LN.includes(m[1])) return [1, LN.indexOf(m[1]), cell(m[2]), 0, 0]; }
    throw Error('I can’t read “' + s + '”');
  }
  function open(g) {
    x.newgame(g.seed[0], g.seed[1]); const mv = g.moves; G = { ...g, moves: [] };
    for (const m of mv) { if (!x.play(...m)) throw Error('Move ' + (G.moves.length + 1) + ' (' + say(m) + ') is not allowed'); G.moves.push(m); }
    return A.state();
  }
  const KEY = 'tigris euphrates';
  const scramble = s => [...s].map((c, i) => String.fromCharCode(c.charCodeAt(0) ^ KEY.charCodeAt(i % KEY.length))).join('');
  const over = () => { if (S(x.view(x.len(), -1)).ph !== 6) throw Error('Not until the game is over'); };
  const names = () => G.seat ? ['Lion', 'Bull'] : ['Bull', 'Lion'];
  const A = {
    ping: () => 1,
    start: ({ seat, level }) => open({ seed: [rnd(), rnd()], seat, level, moves: [] }),
    state: () => { const n = x.len(), v = S(x.view(n, G.seat)); return { n, seat: G.seat, level: G.level, over: v.ph === 6, view: v, legal: v.p === G.seat ? S(x.legal(n)) : null }; },
    view: i => S(x.view(i, G.seat)),
    facts: i => S(x.facts(i, G.seat)),
    log: from => { const o = []; for (let i = from || 0; i < x.len(); i++) o.push(S(x.facts(i, G.seat))); return o; },
    preview: m => { const n = x.len(); return S(x.view(n, -1)).p === G.seat ? S(x.preview(n, ...m)) : null; },
    play: m => { const n = x.len(); if (S(x.view(n, -1)).p !== G.seat) throw Error('Not your turn'); if (!x.play(...m)) throw Error('That move is not allowed'); G.moves.push(m); return S(x.facts(n, G.seat)); },
    ask: ({ budget, seed }) => S(x.think(x.len(), budget, seed ?? rnd())),
    reply: ({ level, budget, move }) => {
      const n = x.len(); if (S(x.view(n, -1)).p === G.seat) throw Error('Not the program’s turn');
      let m = move || (level === 'easy' ? S(x.easy(n, rnd())) : S(x.think(n, budget, rnd()))[0][0]);
      if (!x.play(...m)) { m = S(x.legal(n))[0]; x.play(...m); }
      G.moves.push(m); return S(x.facts(n, G.seat));
    },
    save: () => btoa(scramble(JSON.stringify(G))),
    restore: s => open(JSON.parse(scramble(atob(s)))),
    record: () => {
      over();
      const n = names(), v = S(x.view(x.len(), G.seat)), L = ['Tigris & Euphrates, two players', 'Deal ' + code(G.seed), 'You: Bull, ' + (G.seat ? 'second' : 'first'), 'Program: Lion, ' + G.level];
      let turn = -1, line = '';
      G.moves.forEach((m, i) => { const f = S(x.facts(i, -1)); if (f.turn !== turn) { if (line) L.push(line); turn = f.turn; line = (turn + 1) + '. ' + n[f.act] + ': '; } else line += ', '; line += f.p === f.act ? say(m) : '(' + say(m) + ')'; });
      if (line) L.push(line);
      if (v.ph === 6) L.push('Final: Bull ' + v.fin[G.seat].join(' ') + ', Lion ' + v.fin[1 - G.seat].join(' '));
      return L.join('\n');
    },
    read: text => {
      const d = /^\s*Deal\s+([0-9a-z]+)\s*$/im.exec(text); if (!d) throw Error('This needs the line that starts with “Deal”.');
      const moves = []; for (const l of text.split(/\r?\n/)) { const m = /^\s*\d+\.\s*\w+:\s*(.*)$/.exec(l); if (m) for (const t of m[1].split(',')) if (t.trim()) moves.push(unsay(t.replace(/[()]/g, ''))); }
      const lv = /Lion,\s*(\w+)/i.exec(text), old = G;
      try { return open({ seed: uncode(d[1]), seat: /You:\s*Bull,\s*second/i.test(text) ? 1 : 0, level: lv && ['easy', 'strong', 'strongest'].includes(lv[1]) ? lv[1] : 'strong', moves }); }
      catch (e) { if (old) open(old); throw e; }
    },
    // review of one position, from what the person could know then
    look: ({ i, n, cmp, budget, depth }) => {
      const v = S(x.view(i, G.seat)), r = { i, chance: S(x.chance(i, G.seat, n, i + 1, depth)) };
      if (v.p !== G.seat || i >= G.moves.length) return r;
      const played = G.moves[i], lines = S(x.think(i, budget, i + 11)), same = (a, b) => a.every((q, k) => q === b[k]);
      if (lines.length < 2) return r;
      const alt = lines[0][0], list = [played, ...lines.slice(0, 2).map(l => l[0]).filter(m => !same(m, played)).slice(0, 1)]; if (same(alt, played)) r.same = 1;
      put(Uint8Array.from(list.flat())); r.moves = list; r.vp = [v.vp[G.seat], v.vp[1 - G.seat]]; if (v.conflict) r.k = v.conflict; r.cmp = S(x.compare(i, list.length, cmp, i + 101, depth)); r.f = list.map(m => { const p = S(x.preview(i, ...m)); if (p) delete p.after; return p; });
      return r;
    },
    moves: () => { over(); return G.moves; }, seed: () => { over(); return G.seed; }
  };
  return { async call(fn, arg) { await ready; return A[fn](arg); } };
}
function connect(bytes, weights, forceMain) {
  let id = 0; const wait = new Map();
  if (!forceMain) try {
    const w = new Worker(URL.createObjectURL(new Blob([Engine.toString() + ';let e;onmessage=async m=>{const d=m.data;if(d.bytes){e=Engine(d.bytes,d.weights);return}try{postMessage({id:d.id,ok:await e.call(d.fn,d.arg)})}catch(r){postMessage({id:d.id,err:String(r&&r.message||r)})}}'], { type: 'text/javascript' })));
    const api = { worker: true, close: () => w.terminate(), call: (fn, arg) => api.alt ? api.alt.call(fn, arg) : new Promise((res, rej) => { wait.set(++id, { res, rej, fn, arg }); w.postMessage({ id, fn, arg }); }) };
    w.onmessage = m => { const q = wait.get(m.data.id); wait.delete(m.data.id); if (q) m.data.err !== undefined ? q.rej(Error(m.data.err)) : q.res(m.data.ok); };
    const give = () => { if (api.alt) return; api.worker = false; api.alt = connect(bytes, weights, true); for (const q of wait.values()) api.alt.call(q.fn, q.arg).then(q.res, q.rej); wait.clear(); }; // workers refused: run on the page
    w.onerror = give; w.postMessage({ bytes, weights }); w.postMessage({ id: -1, fn: 'ping' });
    const plain = w.onmessage; w.onmessage = m => { if (m.data.id === -1) { if (m.data.err !== undefined) give(); } else if (!api.alt) plain(m); };
    return api;
  } catch { }
  const e = Engine(bytes, weights);
  return { worker: false, call: (fn, arg) => new Promise((res, rej) => setTimeout(() => e.call(fn, arg).then(res, rej), 20)), close() { } };
}
