// =========================================================================
// 1. CHESS ENGINE & SAN PARSER (Full legal move generation + castling/EP)
// =========================================================================
const FILES = "abcdefgh";
const RANKS = "12345678";

function createInitialState() {
  const board = Array.from({ length: 8 }, () => Array(8).fill(null));
  const back = ["R", "N", "B", "Q", "K", "B", "N", "R"];
  for (let c = 0; c < 8; c++) {
    board[7][c] = { c: "w", t: back[c] };
    board[6][c] = { c: "w", t: "P" };
    board[1][c] = { c: "b", t: "P" };
    board[0][c] = { c: "b", t: back[c] };
  }
  return {
    board,
    turn: "w",
    castling: { K: true, Q: true, k: true, q: true },
    ep: null,
    lastMove: null,
  };
}

function cloneState(s) {
  return {
    board: s.board.map((row) => row.map((cell) => (cell ? { ...cell } : null))),
    turn: s.turn,
    castling: { ...s.castling },
    ep: s.ep ? { ...s.ep } : null,
    lastMove: s.lastMove ? { ...s.lastMove } : null,
  };
}

function sqName(r, c) {
  return FILES[c] + String(8 - r);
}

function parseSq(str) {
  return { r: 8 - Number(str[1]), c: FILES.indexOf(str[0]) };
}

function inBounds(r, c) {
  return r >= 0 && r < 8 && c >= 0 && c < 8;
}

function findKing(board, color) {
  for (let r = 0; r < 8; r++) {
    for (let c = 0; c < 8; c++) {
      const p = board[r][c];
      if (p && p.c === color && p.t === "K") return { r, c };
    }
  }
  return null;
}

function isSquareAttacked(board, r, c, byColor) {
  const pDir = byColor === "w" ? 1 : -1;
  for (const dc of [-1, 1]) {
    const pr = r + pDir, pc = c + dc;
    if (inBounds(pr, pc)) {
      const p = board[pr][pc];
      if (p && p.c === byColor && p.t === "P") return true;
    }
  }
  const kJumps = [[-2,-1],[-2,1],[-1,-2],[-1,2],[1,-2],[1,2],[2,-1],[2,1]];
  for (const [dr, dc] of kJumps) {
    const nr = r + dr, nc = c + dc;
    if (inBounds(nr, nc)) {
      const p = board[nr][nc];
      if (p && p.c === byColor && p.t === "N") return true;
    }
  }
  for (let dr = -1; dr <= 1; dr++) {
    for (let dc = -1; dc <= 1; dc++) {
      if (dr === 0 && dc === 0) continue;
      const nr = r + dr, nc = c + dc;
      if (inBounds(nr, nc)) {
        const p = board[nr][nc];
        if (p && p.c === byColor && p.t === "K") return true;
      }
    }
  }
  const diag = [[-1,-1],[-1,1],[1,-1],[1,1]];
  for (const [dr, dc] of diag) {
    let nr = r + dr, nc = c + dc;
    while (inBounds(nr, nc)) {
      const p = board[nr][nc];
      if (p) {
        if (p.c === byColor && (p.t === "B" || p.t === "Q")) return true;
        break;
      }
      nr += dr; nc += dc;
    }
  }
  const ortho = [[-1,0],[1,0],[0,-1],[0,1]];
  for (const [dr, dc] of ortho) {
    let nr = r + dr, nc = c + dc;
    while (inBounds(nr, nc)) {
      const p = board[nr][nc];
      if (p) {
        if (p.c === byColor && (p.t === "R" || p.t === "Q")) return true;
        break;
      }
      nr += dr; nc += dc;
    }
  }
  return false;
}

function pseudoMoves(state) {
  const { board, turn, castling, ep } = state;
  const opp = turn === "w" ? "b" : "w";
  const moves = [];

  for (let r = 0; r < 8; r++) {
    for (let c = 0; c < 8; c++) {
      const p = board[r][c];
      if (!p || p.c !== turn) continue;

      if (p.t === "P") {
        const dir = turn === "w" ? -1 : 1;
        const startRank = turn === "w" ? 6 : 1;
        const promoRank = turn === "w" ? 0 : 7;

        if (inBounds(r + dir, c) && !board[r + dir][c]) {
          const promo = (r + dir === promoRank) ? "Q" : null;
          moves.push({ fromR: r, fromC: c, toR: r + dir, toC: c, piece: "P", promo });
          if (r === startRank && !board[r + 2 * dir][c]) {
            moves.push({ fromR: r, fromC: c, toR: r + 2 * dir, toC: c, piece: "P", doublePush: true });
          }
        }
        for (const dc of [-1, 1]) {
          const nr = r + dir, nc = c + dc;
          if (!inBounds(nr, nc)) continue;
          const target = board[nr][nc];
          if (target && target.c === opp) {
            const promo = (nr === promoRank) ? "Q" : null;
            moves.push({ fromR: r, fromC: c, toR: nr, toC: nc, piece: "P", capture: true, promo });
          } else if (ep && ep.r === nr && ep.c === nc) {
            moves.push({ fromR: r, fromC: c, toR: nr, toC: nc, piece: "P", capture: true, ep: true });
          }
        }
      } else if (p.t === "N") {
        for (const [dr, dc] of [[-2,-1],[-2,1],[-1,-2],[-1,2],[1,-2],[1,2],[2,-1],[2,1]]) {
          const nr = r + dr, nc = c + dc;
          if (!inBounds(nr, nc)) continue;
          const target = board[nr][nc];
          if (!target || target.c === opp) {
            moves.push({ fromR: r, fromC: c, toR: nr, toC: nc, piece: "N", capture: Boolean(target) });
          }
        }
      } else if (p.t === "K") {
        for (let dr = -1; dr <= 1; dr++) {
          for (let dc = -1; dc <= 1; dc++) {
            if (dr === 0 && dc === 0) continue;
            const nr = r + dr, nc = c + dc;
            if (!inBounds(nr, nc)) continue;
            const target = board[nr][nc];
            if (!target || target.c === opp) {
              moves.push({ fromR: r, fromC: c, toR: nr, toC: nc, piece: "K", capture: Boolean(target) });
            }
          }
        }
        const homeR = turn === "w" ? 7 : 0;
        if (r === homeR && c === 4 && !isSquareAttacked(board, homeR, 4, opp)) {
          const kRight = turn === "w" ? castling.K : castling.k;
          const qRight = turn === "w" ? castling.Q : castling.q;
          if (kRight && !board[homeR][5] && !board[homeR][6] &&
              board[homeR][7] && board[homeR][7].c === turn && board[homeR][7].t === "R" &&
              !isSquareAttacked(board, homeR, 5, opp) && !isSquareAttacked(board, homeR, 6, opp)) {
            moves.push({ fromR: homeR, fromC: 4, toR: homeR, toC: 6, piece: "K", castle: "O-O" });
          }
          if (qRight && !board[homeR][3] && !board[homeR][2] && !board[homeR][1] &&
              board[homeR][0] && board[homeR][0].c === turn && board[homeR][0].t === "R" &&
              !isSquareAttacked(board, homeR, 3, opp) && !isSquareAttacked(board, homeR, 2, opp)) {
            moves.push({ fromR: homeR, fromC: 4, toR: homeR, toC: 2, piece: "K", castle: "O-O-O" });
          }
        }
      } else {
        const dirs = p.t === "B"
          ? [[-1,-1],[-1,1],[1,-1],[1,1]]
          : p.t === "R"
            ? [[-1,0],[1,0],[0,-1],[0,1]]
            : [[-1,-1],[-1,1],[1,-1],[1,1],[-1,0],[1,0],[0,-1],[0,1]];
        for (const [dr, dc] of dirs) {
          let nr = r + dr, nc = c + dc;
          while (inBounds(nr, nc)) {
            const target = board[nr][nc];
            if (!target) {
              moves.push({ fromR: r, fromC: c, toR: nr, toC: nc, piece: p.t, capture: false });
            } else {
              if (target.c === opp) {
                moves.push({ fromR: r, fromC: c, toR: nr, toC: nc, piece: p.t, capture: true });
              }
              break;
            }
            nr += dr; nc += dc;
          }
        }
      }
    }
  }
  return moves;
}

function applyMoveRaw(state, mv) {
  const next = cloneState(state);
  const b = next.board;
  const moving = b[mv.fromR][mv.fromC];
  const opp = state.turn === "w" ? "b" : "w";

  b[mv.fromR][mv.fromC] = null;
  if (mv.ep) {
    b[mv.fromR][mv.toC] = null;
  }
  b[mv.toR][mv.toC] = { c: moving.c, t: mv.promo || moving.t };

  if (mv.castle === "O-O") {
    b[mv.fromR][5] = b[mv.fromR][7];
    b[mv.fromR][7] = null;
  } else if (mv.castle === "O-O-O") {
    b[mv.fromR][3] = b[mv.fromR][0];
    b[mv.fromR][0] = null;
  }

  if (moving.t === "K") {
    if (moving.c === "w") { next.castling.K = false; next.castling.Q = false; }
    else { next.castling.k = false; next.castling.q = false; }
  }
  if (moving.t === "R") {
    if (mv.fromR === 7 && mv.fromC === 0) next.castling.Q = false;
    if (mv.fromR === 7 && mv.fromC === 7) next.castling.K = false;
    if (mv.fromR === 0 && mv.fromC === 0) next.castling.q = false;
    if (mv.fromR === 0 && mv.fromC === 7) next.castling.k = false;
  }
  if (mv.toR === 7 && mv.toC === 0) next.castling.Q = false;
  if (mv.toR === 7 && mv.toC === 7) next.castling.K = false;
  if (mv.toR === 0 && mv.toC === 0) next.castling.q = false;
  if (mv.toR === 0 && mv.toC === 7) next.castling.k = false;

  next.ep = mv.doublePush ? { r: (mv.fromR + mv.toR) / 2, c: mv.fromC } : null;
  next.turn = opp;
  next.lastMove = { fromR: mv.fromR, fromC: mv.fromC, toR: mv.toR, toC: mv.toC };
  return next;
}

function getLegalMoves(state) {
  const opp = state.turn === "w" ? "b" : "w";
  return pseudoMoves(state).filter((mv) => {
    const after = applyMoveRaw(state, mv);
    const kPos = findKing(after.board, state.turn);
    return kPos && !isSquareAttacked(after.board, kPos.r, kPos.c, opp);
  });
}

function formatSAN(state, mv, allLegal) {
  if (mv.castle) {
    const after = applyMoveRaw(state, mv);
    const oppK = findKing(after.board, after.turn);
    const inChk = oppK && isSquareAttacked(after.board, oppK.r, oppK.c, state.turn);
    const mate = inChk && getLegalMoves(after).length === 0;
    return mv.castle + (mate ? "#" : inChk ? "+" : "");
  }
  let out = "";
  if (mv.piece === "P") {
    if (mv.capture) out += FILES[mv.fromC] + "x";
    out += sqName(mv.toR, mv.toC);
    if (mv.promo) out += "=" + mv.promo;
  } else {
    out += mv.piece;
    const peers = allLegal.filter((other) =>
      (other.fromR !== mv.fromR || other.fromC !== mv.fromC) && other.piece === mv.piece && other.toR === mv.toR && other.toC === mv.toC
    );
    if (peers.length > 0) {
      const sameFile = peers.some((p) => p.fromC === mv.fromC);
      const sameRank = peers.some((p) => p.fromR === mv.fromR);
      if (!sameFile) out += FILES[mv.fromC];
      else if (!sameRank) out += String(8 - mv.fromR);
      else out += FILES[mv.fromC] + String(8 - mv.fromR);
    }
    if (mv.capture) out += "x";
    out += sqName(mv.toR, mv.toC);
  }
  const after = applyMoveRaw(state, mv);
  const oppK = findKing(after.board, after.turn);
  const inChk = oppK && isSquareAttacked(after.board, oppK.r, oppK.c, state.turn);
  const mate = inChk && getLegalMoves(after).length === 0;
  return out + (mate ? "#" : inChk ? "+" : "");
}

function normalizeSAN(s) {
  return s.replace(/[+#!?]+$/g, "");
}

function playSAN(state, san) {
  const legal = getLegalMoves(state);
  const targetNorm = normalizeSAN(san);
  for (const mv of legal) {
    const formatted = normalizeSAN(formatSAN(state, mv, legal));
    if (formatted === targetNorm) {
      return { move: mv, san: formatSAN(state, mv, legal), next: applyMoveRaw(state, mv) };
    }
  }
  throw new Error(`Illegal SAN "${san}" on turn ${state.turn}`);
}

// Each practice panel owns one progression. The board supplies legal attempts,
// and snapshots give the panel its own copy of the engine position to render.
function createTrainerProgression(onProgress, { setTimeout: schedule = setTimeout, clearTimeout: cancel = clearTimeout } = {}) {
  let position = createInitialState();
  let playerSide = "w";
  let moves = [];
  let ply = 0;
  let slips = 0;
  let replyTimer = null;
  let loadVersion = 0;

  function expectedSan() {
    return position.turn === playerSide ? moves[ply] ?? null : null;
  }

  function snapshot() {
    return {
      position: cloneState(position),
      playerSide,
      ply,
      slips,
      expectedSan: expectedSan(),
      complete: ply === moves.length,
    };
  }

  function completionResult() {
    return ply > 0 && ply === moves.length ? { masteryEligible: slips === 0 } : null;
  }

  function load({ playerSide: side, setup = [], moves: line }) {
    loadVersion++;
    if (replyTimer !== null) cancel(replyTimer);
    replyTimer = null;
    position = createInitialState();
    for (const san of setup) position = playSAN(position, san).next;
    playerSide = side;
    moves = [...line];
    ply = 0;
    slips = 0;
    let openingSan = null;
    if (moves.length && position.turn !== playerSide) {
      const opener = playSAN(position, moves[ply]);
      position = opener.next;
      ply++;
      openingSan = opener.san;
    }
    return { snapshot: snapshot(), openingSan, completion: completionResult() };
  }

  function reportMove(kind, san, playerMove) {
    onProgress({ kind, san, playerMove, snapshot: snapshot(), completion: completionResult() });
  }

  function attempt(move, san) {
    const expected = expectedSan();
    if (expected === null) return;
    const normalizedSan = normalizeSAN(san);
    if (normalizedSan !== normalizeSAN(expected)) {
      slips++;
      onProgress({ kind: "wrong", san, normalizedSan, snapshot: snapshot(), completion: null });
      return;
    }

    const playerMove = Object.freeze({ ply, san });
    position = applyMoveRaw(position, move);
    ply++;
    if (ply < moves.length) {
      const version = loadVersion;
      replyTimer = schedule(() => {
        if (version !== loadVersion) return;
        replyTimer = null;
        const reply = playSAN(position, moves[ply]);
        position = reply.next;
        ply++;
        reportMove("reply", reply.san, playerMove);
      }, 340);
    }
    reportMove("player", san, playerMove);
  }

  function hint() {
    const expected = expectedSan();
    return expected === null ? null : playSAN(position, expected).move;
  }

  return { load, snapshot, attempt, hint };
}
