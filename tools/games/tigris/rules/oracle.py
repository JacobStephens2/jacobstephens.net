#!/usr/bin/env python3
"""A slow, plain second engine for Tigris & Euphrates, 2 to 4 players.

Built from RULES.md alone; (n) in a comment is a rule number there, (Dn) a dispute.
It exists to disagree with engine.hpp, so it shares no code or tables with it.

State: a JSON object.
  np       number of players
  turn     whose turn it is           action   1 or 2
  phase    action | attack | defend | order | monument | treasure | over
  who      who must decide now
  board    176 characters, row by row: . empty, r b g k tiles, F face down, X catastrophe
  gold     cells with a treasure
  lead     {"r":[cell or -1 per player], "b":..., "g":..., "k":...}
  mon      [[top-left cell, color, color], ...] in the order built
  hand     [{"r":n,"b":n,"g":n,"k":n} per player]
  bag      the same shape: tiles not yet drawn
  cats     catastrophes left, per player
  pts      [{"r":..,"b":..,"g":..,"k":..,"*":treasures} per player]
  last     cell of the tile or leader just placed, -1 if none
  join     cell of a tile that is joining kingdoms, -1 if none
  fight    {"kind":"revolt"|"war","color":c,"att":p,"def":p,"add":n} or null
  gone     tiles out of the game, face down (for checking that none is lost)
Moves:
  ["leader",color,cell] ["withdraw",color] ["tile",color,cell] ["cat",cell]
  ["swap",r,b,g,k] ["support",n] ["war",color] ["monument",cell,c1,c2]
  ["nomonument"] ["treasure",cell] ["pass"]

Protocol, one JSON object per line on stdin, one answer per line on stdout:
  {"cmd":"new","np":2,"first":0,"hands":[...]}      -> {"state":...}
  {"cmd":"legal","state":S}                         -> {"moves":[...]}
  {"cmd":"apply","state":S,"move":M,"draws":[...]}  -> {"state":...}
      draws: tiles drawn per player, each like a hand. Leave it out to draw at random.
  {"cmd":"result","state":S}                        -> {"scores":[[low..high]..],"winners":[..]}
S may be left out: the state from the last answer is used.
"""
import json, random, sys

W, H = 16, 11
MAP = ["....~~~~~.T.~...",
       ".B..~.......~..B",
       "...~~T......~~..",
       "~~~~.........~~~",
       ".............T~~",
       "..............~.",
       "~~~~....T...~~~.",
       ".B.~~~~.....~...",
       "......~~~~~~~.B.",
       ".....T..........",
       "..........T....."]
FLAT = "".join(MAP)
RIVER = [c == "~" for c in FLAT]
BORDERED = [i for i, c in enumerate(FLAT) if c == "B"]
TEMPLES = [i for i, c in enumerate(FLAT) if c in "TB"]
COLORS = "rbgk"
TOTAL = {"r": 57, "b": 36, "g": 30, "k": 30}
MONUMENTS = [(a, b) for i, a in enumerate(COLORS) for b in COLORS[i + 1:]]


def touching(cell):
    row, col = divmod(cell, W)
    out = []
    if row > 0: out.append(cell - W)
    if row < H - 1: out.append(cell + W)
    if col > 0: out.append(cell - 1)
    if col < W - 1: out.append(cell + 1)
    return out


NEXT = [touching(c) for c in range(W * H)]


def count(tiles):
    return sum(tiles[c] for c in COLORS)


# ---------------------------------------------------------------- setup
def new_game(np, first=0, hands=None):
    bag = dict(TOTAL)
    bag["r"] -= 10
    s = dict(np=np, turn=first, action=1, phase="action", who=first,
             board="".join("r" if i in TEMPLES else "." for i in range(W * H)),
             gold=list(TEMPLES), lead={c: [-1] * np for c in COLORS}, mon=[],
             hand=[dict.fromkeys(COLORS, 0) for _ in range(np)], bag=bag,
             cats=[2] * np, pts=[dict.fromkeys("rbgk*", 0) for _ in range(np)],
             last=-1, join=-1, fight=None, gone=0)
    for p in range(np):
        draw(s, p, 6, hands and hands[p])
    return s


def draw(s, p, n, given=None):
    """Move n tiles from bag to hand. False if the bag holds too few."""
    if count(s["bag"]) < n:
        return False
    if given is None:
        pile = [c for c in COLORS for _ in range(s["bag"][c])]
        given = dict.fromkeys(COLORS, 0)
        for c in random.sample(pile, n):
            given[c] += 1
    assert count(given) == n, f"player {p} should draw {n}, was given {given}"
    for c in COLORS:
        assert 0 <= given[c] <= s["bag"][c], "that tile is not in the bag"
        s["bag"][c] -= given[c]
        s["hand"][p][c] += given[c]
    return True


# ---------------------------------------------------------------- the board
def leader_map(s, without=None):
    """cell -> (color, player) for every leader on the board."""
    return {cell: (c, p) for c in COLORS for p, cell in enumerate(s["lead"][c])
            if cell >= 0 and (c, p) != without}


def kingdoms(s, without=None):
    """(8)(9) Every kingdom as {"cells":set, "leaders":{color:(player,cell)}}, and
    a map from cell to kingdom. A joining tile is left out while wars go on (26)."""
    at = leader_map(s, without)
    board, found, where = s["board"], [], {}
    for start in at:
        if start in where:
            continue
        k = {"cells": set(), "leaders": {}}
        todo = [start]
        while todo:
            cell = todo.pop()
            if cell in k["cells"] or cell == s["join"]:
                continue
            if cell not in at and board[cell] in ".X":
                continue
            k["cells"].add(cell)
            where[cell] = k
            if cell in at:
                color, player = at[cell]
                # in a revolt two leaders of one color share a kingdom for a moment
                k["leaders"].setdefault(color, []).append((player, cell))
            todo += NEXT[cell]
        found.append(k)
    return found, where


def neighbours(cell, where):
    """The different kingdoms that touch a cell."""
    out = []
    for n in NEXT[cell]:
        k = where.get(n)
        if k is not None and not any(k is o for o in out):
            out.append(k)
    return out


def temples_next_to(s, cell):
    return sum(s["board"][n] == "r" for n in NEXT[cell])


def squares(s, cell):
    """(33) Top-left cells of the one-color 2x2 squares that hold this cell."""
    row, col = divmod(cell, W)
    out = []
    for r in (row - 1, row):
        for c in (col - 1, col):
            if 0 <= r < H - 1 and 0 <= c < W - 1:
                tl = r * W + c
                kinds = {s["board"][x] for x in (tl, tl + 1, tl + W, tl + W + 1)}
                if len(kinds) == 1 and kinds <= set(COLORS):
                    out.append(tl)
    return out


# ---------------------------------------------------------------- legal moves
def legal(s):
    phase, p = s["phase"], s["who"]
    if phase == "over":
        return []
    if phase in ("attack", "defend"):                       # (24)(29)
        color = "r" if s["fight"]["kind"] == "revolt" else s["fight"]["color"]
        return [["support", n] for n in range(s["hand"][p][color] + 1)]
    if phase == "order":                                    # (27)
        return [["war", c] for c in quarrels(s)]
    if phase == "monument":                                 # (33)
        return [["nomonument"]] + monument_choices(s)
    if phase == "treasure":                                 # (39)(40)
        return [["treasure", cell] for cell in treasure_choices(s)[1]]

    moves = []
    board, hand = s["board"], s["hand"][p]
    at = leader_map(s)
    _, where = kingdoms(s)
    touched = [neighbours(cell, where) for cell in range(W * H)]
    for color in COLORS:                                    # (13)(14)
        home = s["lead"][color][p]
        if home >= 0:
            moves.append(["withdraw", color])
        lifted = kingdoms(s, without=(color, p))[1] if home >= 0 else where
        for cell in range(W * H):
            if board[cell] == "." and cell not in at and not RIVER[cell] \
                    and temples_next_to(s, cell) > 0 \
                    and len(neighbours(cell, lifted)) <= 1:
                moves.append(["leader", color, cell])
    for color in COLORS:                                    # (16)(17)
        if hand[color] > 0:
            for cell in range(W * H):
                if board[cell] == "." and cell not in at \
                        and RIVER[cell] == (color == "b") and len(touched[cell]) <= 2:
                    moves.append(["tile", color, cell])
    if s["cats"][p] > 0:                                    # (20)(D5)
        for cell in range(W * H):
            if board[cell] not in "FX" and cell not in at and cell not in s["gold"]:
                moves.append(["cat", cell])
    for r in range(hand["r"] + 1):                          # (22)
        for b in range(hand["b"] + 1):
            for g in range(hand["g"] + 1):
                for k in range(hand["k"] + 1):
                    if r + b + g + k > 0:
                        moves.append(["swap", r, b, g, k])
    return moves or [["pass"]]                              # (D3)


def quarrels(s):
    """(27) Colors with a leader on both sides of the joining tile."""
    seen = {}
    for k in neighbours(s["join"], kingdoms(s)[1]):
        for color in k["leaders"]:
            seen[color] = seen.get(color, 0) + 1
    return [c for c in COLORS if seen.get(c, 0) == 2]


def monument_choices(s):
    if s["last"] < 0 or s["board"][s["last"]] not in COLORS:
        return []
    color = s["board"][s["last"]]
    built = [(a, b) for _, a, b in s["mon"]]
    return [["monument", tl, a, b] for tl in squares(s, s["last"])
            for a, b in MONUMENTS if color in (a, b) and (a, b) not in built]


def treasure_choices(s):
    """(39)(40) Who must take a treasure now, and from which cells."""
    for k in kingdoms(s)[0]:
        gold = [cell for cell in sorted(s["gold"]) if cell in k["cells"]]
        if len(gold) >= 2 and "g" in k["leaders"]:
            first = [cell for cell in gold if cell in BORDERED]
            return k["leaders"]["g"][0][0], first or gold
    return None, []


# ---------------------------------------------------------------- making a move
def put(s, cell, what):
    s["board"] = s["board"][:cell] + what + s["board"][cell + 1:]


def send_home_lost_leaders(s):                              # (15)
    for color in COLORS:
        for p, cell in enumerate(s["lead"][color]):
            if cell >= 0 and temples_next_to(s, cell) == 0:
                s["lead"][color][p] = -1


def apply(s, move, draws=None):
    s = json.loads(json.dumps(s))
    assert move in legal(s), f"not legal: {move}"
    kind, p = move[0], s["who"]
    if s["phase"] == "action":
        s["last"] = -1

    if kind == "leader":
        color, cell = move[1], move[2]
        s["lead"][color][p] = cell
        s["last"] = cell
        rivals = [q for q, _ in kingdoms(s)[1][cell]["leaders"][color] if q != p]
        if rivals:                                          # (23)
            s["fight"] = dict(kind="revolt", color=color, att=p, add=0)
            s["fight"]["def"] = rivals[0]
            s["phase"] = "attack"
            return s
    elif kind == "withdraw":
        s["lead"][move[1]][p] = -1
    elif kind == "tile":
        color, cell = move[1], move[2]
        near = neighbours(cell, kingdoms(s)[1])
        s["hand"][p][color] -= 1
        put(s, cell, color)
        s["last"] = cell
        if len(near) == 1:                                  # (18)
            heirs = near[0]["leaders"].get(color) or near[0]["leaders"].get("k")
            if heirs:
                s["pts"][heirs[0][0]][color] += 1
        elif len(near) == 2:                                # (19)(26)
            s["join"] = cell
            return next_war(s, draws)
        return after_wars(s, draws)
    elif kind == "cat":                                     # (20)
        s["cats"][p] -= 1
        if s["board"][move[1]] != ".":
            s["gone"] += 1
        put(s, move[1], "X")
        send_home_lost_leaders(s)
    elif kind == "swap":                                    # (22)
        for color, n in zip(COLORS, move[1:]):
            s["hand"][p][color] -= n
            s["gone"] += n
        if not draw(s, p, sum(move[1:]), draws and draws[p]):
            return game_over(s)                             # (42)(D1)
        draws = draws and [None if q == p else d for q, d in enumerate(draws)]
    elif kind == "support":
        return support(s, move[1], draws)
    elif kind == "war":
        return start_war(s, move[1])
    elif kind == "monument":                                # (33)(36)(37)
        tl = move[1]
        for cell in (tl, tl + 1, tl + W, tl + W + 1):
            put(s, cell, "F")
        s["mon"].append(move[1:])
        send_home_lost_leaders(s)
    elif kind == "treasure":
        s["gold"].remove(move[1])
        s["pts"][p]["*"] += 1
    return finish_action(s, draws)


def support(s, n, draws):
    f = s["fight"]
    color = "r" if f["kind"] == "revolt" else f["color"]
    s["hand"][s["who"]][color] -= n
    s["gone"] += n
    if s["phase"] == "attack":
        f["add"] = n
        s["phase"], s["who"] = "defend", f["def"]
        return s

    att, dfn, lead = f["att"], f["def"], s["lead"][f["color"]]
    where = kingdoms(s)[1]

    def strength(player):
        if f["kind"] == "revolt":                           # (23)
            return temples_next_to(s, lead[player])
        return sum(s["board"][cell] == color for cell in where[lead[player]]["cells"])

    attack, defence = strength(att) + f["add"], strength(dfn) + n
    winner, loser = (att, dfn) if attack > defence else (dfn, att)  # defender wins ties
    home, lead[loser] = lead[loser], -1
    s["fight"], s["who"] = None, s["turn"]
    if f["kind"] == "revolt":                               # (25)
        s["pts"][winner]["r"] += 1
        return finish_action(s, draws)

    others = leader_map(s)
    points = 1                                              # (30)(31)
    for cell in where[home]["cells"]:
        if s["board"][cell] != color or cell in s["gold"]:
            continue
        if color == "r" and any(x in others for x in NEXT[cell]):
            continue
        put(s, cell, ".")
        s["gone"] += 1
        points += 1
    s["pts"][winner][color] += points
    return next_war(s, draws)


def next_war(s, draws):                                     # (27)
    s["who"] = s["turn"]
    left = quarrels(s)
    if not left:
        s["join"] = -1                                      # (32)
        return after_wars(s, draws)
    if len(left) == 1:
        return start_war(s, left[0])
    s["phase"] = "order"
    return s


def start_war(s, color):                                    # (28)
    sides = [k["leaders"][color][0][0] for k in neighbours(s["join"], kingdoms(s)[1])
             if color in k["leaders"]]
    att = next(q % s["np"] for q in range(s["turn"], s["turn"] + s["np"])
               if q % s["np"] in sides)
    dfn = sides[0] if sides[1] == att else sides[1]
    s["fight"] = {"kind": "war", "color": color, "att": att, "def": dfn, "add": 0}
    s["phase"], s["who"] = "attack", att
    return s


def after_wars(s, draws):                                   # (33)(34)
    if monument_choices(s):
        s["phase"], s["who"] = "monument", s["turn"]
        return s
    return finish_action(s, draws)


def finish_action(s, draws):
    trader, _ = treasure_choices(s)                         # (39)
    if trader is not None:
        s["phase"], s["who"] = "treasure", trader
        return s
    s["phase"], s["who"], s["last"] = "action", s["turn"], -1
    if s["action"] == 1:
        s["action"] = 2
        return s
    where = kingdoms(s)[1]                                  # (38)
    for tl, a, b in s["mon"]:
        for color in (a, b):
            cell = s["lead"][color][s["turn"]]
            if cell >= 0 and where.get(tl) is where[cell]:
                s["pts"][s["turn"]][color] += 1
    for i in range(s["np"]):                                # (12)(42)
        q = (s["turn"] + i) % s["np"]
        need = 6 - count(s["hand"][q])
        if need > 0 and not draw(s, q, need, draws and draws[q]):
            return game_over(s)
    if len(s["gold"]) <= 2:                                 # (41)
        return game_over(s)
    s["turn"] = s["who"] = (s["turn"] + 1) % s["np"]
    s["action"] = 1
    return s


def game_over(s):
    s["phase"], s["who"], s["last"] = "over", -1, -1
    return s


def result(s):                                              # (43)(44)
    scores = []
    for pts in s["pts"]:
        four = sorted(pts[c] for c in COLORS)
        for _ in range(pts["*"]):
            four[0] += 1
            four.sort()
        scores.append(four)
    best = max(scores)
    return scores, [p for p, x in enumerate(scores) if x == best]


def main():
    s = None
    for line in sys.stdin:
        q = json.loads(line)
        s = q.get("state", s)
        try:
            if q["cmd"] == "new":
                s = new_game(q["np"], q.get("first", 0), q.get("hands"))
                out = {"state": s}
            elif q["cmd"] == "legal":
                out = {"moves": legal(s)}
            elif q["cmd"] == "apply":
                s = apply(s, q["move"], q.get("draws"))
                out = {"state": s}
            elif q["cmd"] == "result":
                scores, winners = result(s)
                out = {"scores": scores, "winners": winners}
            else:
                out = {"error": "unknown cmd"}
        except AssertionError as e:
            out = {"error": str(e)}
        print(json.dumps(out), flush=True)


if __name__ == "__main__":
    main()
