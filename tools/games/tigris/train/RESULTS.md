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
