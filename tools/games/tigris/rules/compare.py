#!/usr/bin/env python3
"""Replays the games printed by diff.cpp on oracle.py and reports every difference.

Compared at each decision: the set of legal moves, then the whole state after the move
(board, treasures, leaders, hands, bag, points, monuments, whose decision), and at the end
the final scores and the winner. A game stops at its first difference.

One shape differs on purpose. The engine asks a trader which treasure to KEEP and answers
by itself when there is one choice; the oracle takes them one at a time. compare.py turns
one form into the other, and checks that the same treasures can be kept.
"""
import collections, json, sys
import oracle as o

VERBOSE = "-v" in sys.argv


def keepable(s):
    """Every treasure that can be the one left, playing the oracle's moves."""
    trader, take = o.treasure_choices(s)
    if trader is None:
        return None
    board = next(k for k in o.kingdoms(s)[0]
                 if "g" in k["leaders"] and k["leaders"]["g"][0][0] == trader)
    group = {c for c in s["gold"] if c in board["cells"]}
    if len(group) == 2:
        return {c for t in take for c in group - {t}}
    out = set()
    for t in take:
        out |= keepable(dict(s, gold=[c for c in s["gold"] if c != t]))
    return out


def keep(s, cell, draws):
    while s["phase"] == "treasure":
        # take one that is not kept and still lets `cell` be the last one
        for t in o.treasure_choices(s)[1]:
            if t == cell:
                continue
            left = keepable(dict(s, gold=[c for c in s["gold"] if c != t]))
            if left is None or cell in left:
                break
        s = o.apply(s, ["treasure", t], draws)
    return s


def settle(s, draws):
    while s["phase"] == "treasure" and len(keepable(s)) == 1:
        s = keep(s, next(iter(keepable(s))), draws)
    return s


def flat(tiles):
    return [tiles[c] for c in o.COLORS]


def differences(s, e):
    out = []

    def check(name, mine, theirs):
        if mine != theirs:
            out.append(f"{name}: oracle {mine}, engine {theirs}")
    over = s["phase"] == "over"
    check("phase", s["phase"], e["phase"])
    if not over:
        check("turn", s["turn"], e["turn"])
        check("who", s["who"], e["who"])
        check("action", s["action"], 3 - e["left"])
        check("hand", [flat(h) for h in s["hand"]], e["hand"])
        check("bag", flat(s["bag"]), e["bag"])
    check("board", s["board"], e["board"])
    check("treasures", sorted(s["gold"]), e["gold"])
    check("leaders", s["lead"], e["lead"])
    check("catastrophes", s["cats"], e["cats"])
    check("points", [flat(p) + [p["*"]] for p in s["pts"]], e["pts"])
    check("monuments", s["mon"], e["mon"])
    if s["fight"]:
        check("fight", (s["fight"]["kind"] == "war", s["fight"]["color"]), (e.get("war"), e.get("color")))
    if over and e["phase"] == "over":
        scores, winners = o.result(s)
        check("scores", scores, e["score"])
        share = [round(1 / len(winners), 4) if p in winners else 0 for p in range(s["np"])]
        check("winner", share, [round(x, 4) for x in e["result"]])
    return out


def read(np, e):
    """The oracle's state for a position the engine made up."""
    s = o.new_game(np)
    s.update(turn=e["turn"], who=e["turn"], action=3 - e["left"], board=e["board"], gold=e["gold"],
             lead=e["lead"], hand=[dict(zip(o.COLORS, h)) for h in e["hand"]],
             bag=dict(zip(o.COLORS, e["bag"])), cats=e["cats"],
             pts=[dict(zip("rbgk*", x)) for x in e["pts"]])
    return s


def drawn(s, move, e):
    """What the engine drew in this move, worked out from the two hands."""
    out = []
    for p, h in enumerate(s["hand"]):
        before = flat(h)
        if move[0] == "tile" and p == s["who"]:
            before[o.COLORS.index(move[1])] -= 1
        if move[0] == "swap" and p == s["who"]:
            before = [a - b for a, b in zip(before, move[1:])]
        if move[0] == "support" and p == s["who"]:
            c = "r" if s["fight"]["kind"] == "revolt" else s["fight"]["color"]
            before[o.COLORS.index(c)] -= move[1]
        out.append(dict(zip(o.COLORS, [a - b for a, b in zip(e["hand"][p], before)])))
    return out


def step(s, move, e):
    draws = drawn(s, move, e)
    if e["phase"] == "over":
        draws = None                    # last hands do not matter
    elif move[0] == "swap" and s["action"] == 2:
        # two draws in one move: the swap, then the refill. Any split gives the same hand.
        d, n = draws[s["who"]], sum(move[1:])
        first = dict.fromkeys(o.COLORS, 0)
        for c in o.COLORS:
            first[c] = min(d[c], n - o.count(first))
        after = [dict(x) for x in draws]
        after[s["who"]] = {c: d[c] - first[c] for c in o.COLORS}
        return apply_swap(s, move, first, after)
    if move[0] == "keep":
        return settle(keep(s, move[1], draws), draws)
    return settle(o.apply(s, move, draws), draws)


def apply_swap(s, move, first, after):
    real, calls = o.draw, []

    def scripted(state, p, n, given=None):
        calls.append(p)
        return real(state, p, n, first if len(calls) == 1 else after[p])
    o.draw = scripted
    try:
        return settle(o.apply(s, move), None)
    finally:
        o.draw = real


def main():
    games = bad = decisions = 0
    seen, kinds, s, skip, name = collections.Counter(), collections.Counter(), None, False, ""
    ends = collections.Counter()
    for line in sys.stdin:
        q = json.loads(line)
        if "game" in q:
            games += 1
            name, skip = f"{q['style']} {q['np']}p game {q['game']}", False
            s = o.new_game(q["np"], q["state"]["turn"],
                           [dict(zip(o.COLORS, h)) for h in q["state"]["hand"]])
            if q["style"] == "dense":
                s = read(q["np"], q["state"])
            found, n = differences(s, q["state"]), 0
        elif skip:
            continue
        else:
            n += 1
            decisions += 1
            mine = o.legal(s)
            if s["phase"] == "treasure":
                mine = [["keep", c] for c in keepable(s)]
            mine, theirs = {tuple(m) for m in mine}, [tuple(m) for m in q["moves"]]
            found = []
            if len(theirs) != len(set(theirs)):
                found.append("moves: the engine lists one twice")
            if mine != set(theirs):
                found.append(f"moves: only oracle {sorted(mine - set(theirs), key=str)[:4]}, "
                             f"only engine {sorted(set(theirs) - mine, key=str)[:4]}")
            if not found and "move" in q:
                before, move = s, q["move"]
                kinds[s["phase"] + (":" + s["fight"]["kind"] if s["fight"] else "")] += 1
                try:
                    s = step(s, move, q["state"])
                    found = differences(s, q["state"])
                except AssertionError as e:
                    found = [f"draws: {e}"]
                if s["phase"] == "over":
                    ends["treasures" if len(s["gold"]) <= 2 else "swap" if move[0] == "swap"
                         and s["action"] == 1 or move[0] == "swap" and
                         o.count(before["bag"]) < sum(move[1:]) else "bag"] += 1
        if found:
            bad += 1
            skip = True
            for f in found:
                seen[f.split(":")[0]] += 1
            if bad <= 5 or VERBOSE:
                print(f"DIFF {name}, decision {n}, move {q.get('move')}")
                for f in found:
                    print("   ", f)
    print(f"{games} games, {decisions} decisions, {bad} games with a difference {dict(seen) or ''}")
    print("  phases met:", dict(kinds), " ends:", dict(ends))
    return bad > 0


if __name__ == "__main__":
    sys.exit(main())
