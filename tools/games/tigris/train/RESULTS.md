# Results, two-player Tigris & Euphrates
Matches are paired: each deal is played twice with seats swapped. Win rate is for the first-named player; se = standard error over pairs. Times are on one loaded core.
"net" = best move by the evaluation alone. "think N" = search with N playouts, 12 candidate moves, playouts to the end of the opponent's reply.
Fixed opponents: greedy (`learned`), SearchBot 80, SearchBot 600 (bots.hpp).

| weights | match | games | win rate | se | ms per move |
|---|---|---|---|---|---|
| gen 1 (56,000 games) | net v SearchBot 80 | 100 | 82.0% | 3.4 | 0.1 v 5 |
| gen 1 | think 40 without move chooser or mixing v SearchBot 80 | 100 | 57.0% | 4.9 | 7 |
| gen 1b (68,000 games) | think 100 v net, same weights | 120 | 83.3% | 3.3 | 37 |
| gen 1b | net, 8 candidates v 12 candidates | 600 | 51.3% | 1.7 | 0.1 |
| gen 1c (92,000 games) | net v gen 1b net | 600 | 58.2% | 2.0 | 0.1 |
| gen 1c | think 240 v SearchBot 600 (run stopped at 60 of 200) | 60 | 91.7% | 3.4 | 56 v ~55 |
| gen 2 (TD on 66,000 more games + 1,800 searched games) | net v gen 1c net | 400 | 64.0% | 2.4 | 0.05 |
| gen 2 | think 200 v think 200 with gen 1c weights | 80 | 63.7% | 5.0 | 33 |
| gen 2 | net, chooser weight 0.6 v 0.3 | 600 | 44.2% | 1.7 | 0.05 |
| gen 2 | think 240, old search, v SearchBot 600 (stopped at 60 of 200) | 60 | 83.3% | 4.3 | 45 |
| gen 2b (same run, 114,000 games) | net v gen 2 net | 1000 | 53.4% | 1.4 | 0.05 |
| gen 2b | new search v old search, both 240 playouts (first 60 games gave 83%; the full run is the figure to use) | 200 | 70.0% | 3.3 | 39 |
| gen 2b | new search, 1,600 v 240 playouts (stopped at 100) | 100 | 51.0% | 4.4 | 247 v ~40 |
| gen 3 (60,000 more games with some random moves + 2,000 games with wide search) | net v gen 2b net | 1000 | 63.5% | 1.4 | 0.05 |
| gen 3 | think 240 v think 240 with gen 2 weights, new search | 200 | 64.5% | 3.2 | 41 |
| gen 2b | reply tree (`tree=.3`, 480 playouts) v plain 480 playouts | 200 | 62.0% | 3.4 | 87, about equal |
| gen 2b | look-ahead of 4 turns, 240 playouts, v 2 turns, 480 playouts | 200 | 58.0% | 3.4 | 92, about equal |
| gen 3 | reply tree and 4 turns together, 240 playouts, v plain 480 playouts (planned 300 in two runs, cut off at 140 and 40) | 180 | 51.7% | about 4 | 94, about equal |

## The candidate list (gen 2 weights)
On 40 self-play positions with the win chance between 12% and 88%, the best move by look-ahead over all legal moves was outside the 12 candidates in 20, costing more than 2 points in 13. In 21 positions where the search's own choice looked worse by more than 2 points (mean gap 6.6), playing both moves to the end of the game (300 games each) gave a mean gap of 6.5, so the gap is not an artefact of the evaluation.
Fix: score every legal move, give a wide list a few playouts first, trust the evaluation less against playouts.
Win chance given up per decision against the best known move, 60 fixed positions, same net (`tune.cpp`, reference = 800 fresh playouts of the best five):

| playouts | old search | new search |
|---|---|---|
| 0 | 6.1 (se 1.1) | |
| 400 | 3.7 (0.5) | 1.4 (0.3) |
| 1,600 | 2.6 (0.4) | 0.6 (0.2) |
The reference in this table uses the same net at the end of the opponent's reply, so it shares the search's own errors: games show no gain from 240 to 1,600 playouts. Judge search changes by games, not by this table.

## Finish check (exact win this turn)
Against brute force without its shortcuts: 1,259 positions from self-play, 102 wins, 0 disagreements. Proven wins played out 9,160 times against shuffled hidden tiles: all won that turn. Cost 0.4 microseconds when no finish is possible, 3 to 7 ms on average when it may be, worst seen 0.9 s on a loaded core.

## Where this stopped
The shipped player is generation 3 with plain look-ahead of 2 turns. The reply tree won its match, but on generation 2b weights only, and it is off by default (`Player::tree`). It has not been measured with generation 3 weights, and doing both changes at once showed no gain. Generation 3 has had no calibration and no sealed test.
