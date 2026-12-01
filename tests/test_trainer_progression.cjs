const assert = require('node:assert/strict');
const { readFileSync } = require('node:fs');
const path = require('node:path');
const test = require('node:test');
const vm = require('node:vm');

const scriptPath = path.join(__dirname, '../posts/scouting-my-dad-on-chess-com/trainer-progression.js');
const context = vm.createContext({});
vm.runInContext(readFileSync(scriptPath, 'utf8'), context, { filename: scriptPath });

function controlledClock() {
  let now = 0;
  const jobs = new Set();
  return {
    setTimeout(callback, delay) {
      const job = { callback, due: now + delay };
      jobs.add(job);
      return job;
    },
    clearTimeout(job) {
      jobs.delete(job);
    },
    advance(ms) {
      now += ms;
      for (const job of jobs) {
        if (job.due > now) continue;
        jobs.delete(job);
        job.callback();
      }
    },
    dequeueNext() {
      const job = jobs.values().next().value;
      jobs.delete(job);
      return job.callback;
    },
  };
}

function trainerHost(clock = controlledClock()) {
  const events = [];
  const trainer = context.createTrainerProgression(event => events.push(event), clock);
  return {
    clock, events, trainer,
    attempt(san) {
      const move = context.playSAN(trainer.snapshot().position, san);
      trainer.attempt(move.move, move.san);
    },
  };
}

function pieceAt({ position }, square) {
  const col = square.charCodeAt(0) - 'a'.charCodeAt(0);
  return position.board[8 - Number(square[1])][col];
}

test('a White opening starts at the initial board and finishes on Dad’s delayed reply', () => {
  const { clock, events, trainer, attempt } = trainerHost();
  const loaded = trainer.load({ playerSide: 'w', moves: ['d4', 'd5'] });
  assert.equal(loaded.openingSan, null);
  assert.equal(loaded.snapshot.ply, 0);
  assert.equal(loaded.snapshot.position.turn, 'w');
  assert.equal(pieceAt(loaded.snapshot, 'd2').t, 'P');
  assert.equal(pieceAt(loaded.snapshot, 'd4'), null);
  assert.equal(trainer.snapshot().expectedSan, 'd4');
  const hint = trainer.hint();
  assert.deepEqual(
    [hint.fromR, hint.fromC, hint.toR, hint.toC],
    [6, 3, 4, 3],
  );

  attempt('d4');
  assert.equal(events.length, 1);
  assert.equal(events[0].kind, 'player');
  assert.equal(events[0].snapshot.ply, 1);
  assert.equal(events[0].completion, null);
  assert.equal(pieceAt(events[0].snapshot, 'd4').c, 'w');
  assert.equal(trainer.hint(), null);
  attempt('d5');
  clock.advance(339);
  assert.equal(events.length, 1);
  assert.equal(pieceAt(trainer.snapshot(), 'd5'), null);

  clock.advance(1);
  assert.equal(events.length, 2);
  const reply = events[1];
  assert.equal(reply.kind, 'reply');
  assert.equal(reply.san, 'd5');
  assert.equal(reply.playerMove.ply, 0);
  assert.equal(reply.playerMove.san, 'd4');
  assert.equal(reply.snapshot.ply, 2);
  assert.equal(pieceAt(reply.snapshot, 'd5').c, 'b');
  assert.equal(reply.completion.masteryEligible, true);
  assert.equal(trainer.hint(), null);
  attempt('c4');
  clock.advance(340);
  assert.equal(events.length, 2);
});

test('a legal alternative counts a slip and an annotated match can finish without mastery', () => {
  const { clock, events, trainer, attempt } = trainerHost();
  trainer.load({ playerSide: 'w', moves: ['d4!?'] });
  const initial = trainer.snapshot();
  attempt('e4');
  const wrong = events[0];
  assert.equal(wrong.kind, 'wrong');
  assert.equal(wrong.san, 'e4');
  assert.equal(wrong.normalizedSan, 'e4');
  assert.equal(wrong.snapshot.slips, 1);
  assert.equal(wrong.snapshot.ply, 0);
  assert.equal(wrong.snapshot.expectedSan, 'd4!?');
  assert.deepEqual(wrong.snapshot.position, initial.position);

  attempt('d4');
  assert.equal(events[1].snapshot.ply, 1);
  assert.equal(events[1].snapshot.slips, 1);
  assert.equal(events[1].completion.masteryEligible, false);
  assert.equal(pieceAt(trainer.snapshot(), 'd4').c, 'w');
  clock.advance(340);
  assert.equal(events.length, 2);
});

test('a wrong checking move supplies normalized SAN for authored warnings', () => {
  const { events, trainer, attempt } = trainerHost();
  trainer.load({ playerSide: 'w', setup: ['e4', 'e5', 'Bc4', 'Nc6'], moves: ['Qh5'] });
  attempt('Bxf7+');
  assert.equal(events[0].kind, 'wrong');
  assert.equal(events[0].san, 'Bxf7+');
  assert.equal(events[0].normalizedSan, 'Bxf7');
  assert.equal(pieceAt(events[0].snapshot, 'f7').c, 'b');
});

test('loading a Black opening plays Dad’s opener immediately and gives Black the turn', () => {
  const { clock, events, trainer, attempt } = trainerHost();
  const { snapshot, openingSan } = trainer.load({ playerSide: 'b', moves: ['e4!', 'c6', 'Bc4'] });
  assert.equal(openingSan, 'e4');
  assert.equal(snapshot.ply, 1);
  assert.equal(snapshot.playerSide, 'b');
  assert.equal(snapshot.position.turn, 'b');
  assert.equal(pieceAt(snapshot, 'e4').c, 'w');
  assert.equal(pieceAt(snapshot, 'e2'), null);
  assert.equal(snapshot.expectedSan, 'c6');
  assert.equal(events.length, 0);

  attempt('c6');
  clock.advance(340);
  assert.equal(events[1].san, 'Bc4');
  assert.equal(events[1].completion.masteryEligible, true);
});

test('loading a Black line that ends on Dad’s opener reports completion once', () => {
  const { clock, events, trainer } = trainerHost();
  const load = trainer.load({ playerSide: 'b', moves: ['e4'] });
  assert.equal(load.openingSan, 'e4');
  assert.equal(load.snapshot.complete, true);
  clock.advance(340);
  const completions = [load.completion, ...events.map(event => event.completion)].filter(Boolean);
  assert.equal(completions.length, 1, 'Dad’s final move must report completion exactly once');
  assert.equal(completions[0].masteryEligible, true);
});

test('setup replay keeps castling rights and starts the solution at ply zero', () => {
  const { events, trainer, attempt } = trainerHost();
  const { snapshot } = trainer.load({
    playerSide: 'w',
    setup: ['d4', 'd5', 'c4', 'dxc4', 'e3', 'Nf6', 'Bxc4', 'a6', 'Nf3', 'h6'],
    moves: ['O-O'],
  });
  assert.equal(snapshot.ply, 0);
  assert.equal(pieceAt(snapshot, 'c4').t, 'B');
  assert.equal(pieceAt(snapshot, 'f3').t, 'N');
  assert.equal(trainer.hint().toC, 6);

  attempt('O-O');
  assert.equal(pieceAt(trainer.snapshot(), 'g1').t, 'K');
  assert.equal(pieceAt(trainer.snapshot(), 'f1').t, 'R');
  assert.equal(pieceAt(snapshot, 'g1'), null);
  assert.equal(events[0].completion.masteryEligible, true);
});

test('restarting the same line ignores an already dequeued reply and resets slips', () => {
  const { clock, events, trainer, attempt } = trainerHost();
  const line = { playerSide: 'w', moves: ['d4', 'd5'] };
  trainer.load(line);
  attempt('e4');
  attempt('d4');
  const staleReply = clock.dequeueNext();

  const { snapshot } = trainer.load(line);
  assert.equal(snapshot.ply, 0);
  assert.equal(snapshot.slips, 0);
  attempt('d4');
  staleReply();
  assert.equal(events.length, 3);
  assert.equal(trainer.snapshot().ply, 1);
  assert.equal(pieceAt(trainer.snapshot(), 'd5'), null);

  clock.advance(340);
  assert.equal(events.length, 4);
  assert.equal(events[3].completion.masteryEligible, true);
});

test('replacing a line cancels its reply while another trainer on the same clock continues', () => {
  const clock = controlledClock();
  const opening = trainerHost(clock);
  const tactic = trainerHost(clock);
  opening.trainer.load({ playerSide: 'w', moves: ['d4', 'd5'] });
  tactic.trainer.load({ playerSide: 'w', setup: ['e4', 'e5'], moves: ['Nf3', 'Nc6', 'Bb5'] });
  opening.attempt('d4');
  tactic.attempt('Nf3');

  opening.trainer.load({ playerSide: 'w', moves: ['c4'] });
  clock.advance(340);

  assert.equal(opening.events.length, 1);
  assert.equal(opening.trainer.snapshot().ply, 0);
  assert.equal(opening.trainer.snapshot().expectedSan, 'c4');
  assert.equal(pieceAt(opening.trainer.snapshot(), 'd4'), null);
  assert.equal(tactic.events.length, 2);
  assert.equal(tactic.trainer.snapshot().ply, 2);
  assert.equal(pieceAt(tactic.trainer.snapshot(), 'c6').t, 'N');
  assert.equal(tactic.trainer.snapshot().expectedSan, 'Bb5');
});
