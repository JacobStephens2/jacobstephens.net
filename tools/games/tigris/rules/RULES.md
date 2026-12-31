# Tigris & Euphrates: the rules this program plays, for 2 to 4 players

Written before the C++ engine was read, so that `oracle.py` (built only from this file) is a real second opinion.

**Sources.** Nobody here has the printed book open. Each rule names what supports it:

- **Z**: the 2015 Fantasy Flight / Z-Man rulebook (code KN25), known only through quoted lines in search results and in our own post on the scoring rule. Page numbers appear where a quote gave one.
- **B**: the source of Board Game Arena's version by its author (public repo `utecht/BGA_tigriseuphrates`). This decides ties between readings, because it is what most ranked players play. The live site may have changed since.
- **M**: Craig Moffitt's older Java program (public repo `leonatkinson/tigrisgame`), a separate reading of the Mayfair rules.
- **S**: other rules summaries seen in search results (ultraboardgames, gamerules.com, board-game-rules.com, de.wikipedia, FAQ pages).

**Sure** = two or more sources agree and none disagrees. **Likely** = one good source, or a small conflict. **Open** = sources conflict; see the list at the end.

## Pieces and setup

1. The board is 16 columns by 11 rows; 41 spaces are river, the rest land. (B, M: sure)
2. 153 tiles: 57 red temples, 36 blue farms, 30 green markets, 30 black settlements. (Z p. 3, B, M: sure)
3. Ten temples start on the board, each with a treasure. The other 143 tiles go in the bag. (Z, B, M: sure)
4. Each player has four leaders (king black, priest red, farmer blue, trader green), two catastrophe tiles, and six tiles drawn from the bag, kept secret. This is the same for 2, 3 and 4 players. (Z, B, M: sure)
5. Six monuments, one for each pair of colors. (Z, B, M: sure)
6. The map, written column,row from 0 at the top left. Three programs with separate histories (B, M and `tonifj/Tigris-and-Euphrates`) have the same map. (sure)

```
     0123456789012345      ~ river   T temple with treasure
  0  ....~~~~~.T.~...      B temple with treasure on a bordered space
  1  .B..~.......~..B
  2  ...~~T......~~..
  3  ~~~~.........~~~
  4  .............T~~
  5  ..............~.
  6  ~~~~....T...~~~.
  7  .B.~~~~.....~...
  8  ......~~~~~~~.B.
  9  .....T..........
 10  ..........T.....
```

   The bordered ones are (1,1), (15,1), (1,7) and (14,8). (B and M agree: sure)

## Words

7. Two spaces touch if they share an edge. Never diagonally. (sure)
8. A **region** is a group of touching tiles and leaders. Face-down (monument) tiles belong to a region; catastrophes never do. Two leaders that touch are in the same region. (B, M: sure)
9. A **kingdom** is a region with at least one leader. (Z, B: sure)

## A turn

10. Players take turns clockwise. The active player takes two actions, the same kind twice if wanted. Each is one of: move a leader, place a tile, play a catastrophe, swap tiles. (Z, B, M: sure; stopping early is dispute D2)
11. After each action, in this order: revolt or wars, then the choice of a monument, then treasures. (B, M: sure)
12. After the second action, in this order: monument points for the active player; every player with fewer than six tiles draws up to six; check the end of the game. (Z, B: sure)

## Leaders

13. A leader comes from the player's supply or from its space on the board, and goes to an empty land space touching at least one face-up temple. Taking a leader back to the supply is also an action. (Z, B, M: sure)
14. A leader may not be placed where it would join two or more kingdoms. A leader that moves is lifted first, and kingdoms are judged without it. It may join regions that have no leader. (B, M: sure)
15. A leader that touches no face-up temple goes back to its owner at once. This can follow a catastrophe or a monument. (Z, B, M: sure)

## Tiles

16. Farms go only on empty river spaces; the other three colors only on empty land. (sure)
17. A tile may not join three or more kingdoms. Regions without leaders do not count. (Z, B, M: sure)
18. If the tile touches exactly one kingdom, one point of the tile's color goes to the owner of that kingdom's leader of the same color; if there is none, to the owner of its king; if neither, to nobody. The owner may be any player. (sure)
19. A tile that joins two kingdoms scores nothing, war or no war. (B, M: sure)

## Catastrophes

20. A catastrophe goes on any space, land or river, empty or on a face-up tile, which leaves the game. Not on a leader, a treasure, or a monument. (Z, B, M, S: sure. On another catastrophe: D5)
21. It stays for the whole game, belongs to no region, and nothing can be placed there. (S: sure)

## Swap

22. The player discards one to six tiles from hand out of the game, face down, and draws the same number. Catastrophes cannot be swapped. (Z p. 9, B, M: sure)

## Revolt (two leaders of one color after a leader is placed)

23. The player who placed the leader attacks. Strength is the number of face-up temples touching the leader, plus temples (red, whatever the leaders' color) added from hand. One temple can count for both sides. (Z, B, M, S: sure)
24. The attacker adds any number, once and openly; then the defender does. The defender wins ties. (sure)
25. The loser's leader goes back to its owner. The winner scores one red point. All added tiles leave the game. (sure)

## War (two leaders of one color after a tile joins two kingdoms)

26. The joining tile counts for neither kingdom until all wars are over: it adds no strength and cannot be removed. (Z "unification tile", B, M: sure)
27. If leaders of more than one color meet, the active player picks which color fights next. After each war the kingdoms are worked out again, still without the joining tile. A pair fights only while both leaders' kingdoms still touch the joining tile. (B, M, S: sure)
28. The attacker is the active player if one of the two leaders is theirs. If not, it is the first player clockwise from them who owns one. The other owner defends. (B, M, S: sure)
29. Strength is the number of tiles of the leader's color in its own kingdom (face-up only), plus tiles of that color added from hand, attacker first, then defender. The defender wins ties. (sure)
30. The loser's leader is removed. So are all tiles of that color in the losing kingdom, except:
    - a tile with a treasure, and
    - in a red war, a temple that touches any other leader.
    (Z p. 10 "priest rule", B, M: sure)
31. The winner scores one point of that color for the leader and one for each tile removed from the board. Added tiles score nothing and leave the game. (Z p. 10, B, M: sure)
32. When the wars are over the joining tile is an ordinary tile. (B, M: sure)

## Monuments

33. If the tile just placed is part of a 2 by 2 square of four face-up tiles of its color, the active player may turn those four face down and build an unused monument that has that color as one of its two. If there are several such squares, the player picks one. With no unused monument of that color, nothing is built. (Z, B, M, S: sure)
34. The joining tile of a war can complete a square too, if the square still stands after the wars. (S quoting the rulebook, B, M: sure)
35. The choice exists only at that moment. An unused square can be used later only by placing another tile that makes a square. (Z, S: sure)
36. Face-down tiles have no color. They do not support leaders or count as strength, and they are never removed. They still connect. (Z, B, M: sure)
37. A treasure on a temple turned face down stays, still counts, and can still be taken. (Z, S, B, M: sure)
38. At the end of their own turn, a player scores one point for each monument color for which their leader of that color is in the monument's kingdom. This includes the turn it was built. (Z, B, M: sure)

## Treasures

39. At the end of an action, if a kingdom holds two or more treasures and a trader, the trader's owner (any player) must take treasures from it until one is left. (Z, B, M: sure)
40. The owner picks which, but treasures on bordered spaces must go first. (B, M: sure; the rulebook line is quoted in a third program)

## End and winner

41. The game ends at the end of a turn with two or fewer treasures on the board. A turn in which that happens after the first action is played to its end. (Z, B, M: sure)
42. The game also ends when a player must draw a tile and the bag does not hold enough. Taking exactly the last tile does not end it. (Z, B, S: sure. Timing in a swap: D1)
43. Each treasure becomes a point of any color; the best use is always to raise the lowest color. (Z p. 12: sure)
44. Compare lowest colors; the higher wins. If equal compare the second lowest, then the third and the fourth. If all four are equal the players tie. (Z p. 14, B: sure)

## Disputes, and what we do

- **D1. A swap that finds too few tiles: end at once, or finish the turn?** B ends at once, with no monument points; so does the wording of the English rulebook as players quote it. One club's rules sheet (gcbgb.ca) also says "immediately". The Lawson FAQ, the German rules as quoted by players, and M finish the turn. A strong players' thread says the editions differ. *We end at once, like B.* Open: needs the printed book, and a check that the live site still does this.
- **D2. May a player take fewer than two actions?** The Z rulebook says yes, as quoted in search results: "up to two actions", and a turn also ends if the player "chooses to end his turn before taking both available actions". B gives no way to stop early in its state machine. *We follow B: two actions,* with a pass only when nothing else is legal. So this is a known difference from the printed rules. It is small, because a player with a tile can swap one instead, but it is not nothing: a swap uses up the bag.
- **D3. Nothing legal to do.** This needs an empty hand (a big war), no catastrophe left, and no leader move. No source covers it. *The player passes.* Very rare.
- **D4. Which temples survive a red war?** One summary limits the exception to wars "between two priests", which is the same thing: a red war always is. B and M both keep temples that touch any leader except the loser's, and temples with treasures. Settled.
- **D5. A catastrophe on top of a catastrophe.** M forbids it. B's server code has no check against it. It would be a free "do nothing". *We forbid it.* Likely.
- **D6. Who refills, and when?** B: all players, only at the end of a turn, so tiles spent in the first action's war are missing in the second. Z is quoted the same way. Settled.
- **D7. Monument before treasures?** Moffitt's notes say the rules are silent. Both B and M build first, so a trader who loses its last temple to a monument takes nothing. Likely.
- **D8. Does the joining tile ever score or count?** No (rules 19 and 26). Settled.
- **D9. "One or two" or "two or fewer" treasures.** The same in practice, since no kingdom gives up its last one, but we test two or fewer. Settled.
- **D10. Fewer than six tiles in the bag.** One summary (gamerules.com) ends the game then. All others need a draw that fails. *We follow the others.* Settled.
- **D11. Tiles added in a conflict that cannot win ("dumping").** Allowed in the standard rules; B has an "English variant" option against it, off by default. *Allowed.* Likely.
- **D12. A full tie.** B gives both players the same place. *A tie.* Likely.
- **D13. A leader "moved" to the space it is on.** B forbids it. *Not a move.* Settled.

## How this is checked

`oracle.py` plays these rules slowly and plainly. `diff.cpp` plays games on `engine.hpp` and prints every decision; `compare.py` replays them on the oracle and compares the legal moves, the whole state after each move, the points, the end and the winner.

```
g++ -O2 -std=c++20 -o /tmp/diff diff.cpp
/tmp/diff 2 1 100 dense | python3 compare.py      # players, first seed, games, style
```

Agreement shows that the engine plays the rules on this page. It cannot show that this page matches the printed book: the disputes above are the places to check.
