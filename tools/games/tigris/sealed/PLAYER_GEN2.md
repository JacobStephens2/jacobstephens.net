# Player generation 2, commit 2a8efed (weights.bin md5 929ece6e), 1,600 playouts with early stop, totals only

```
sealed tests, 2026-12-31T05:58Z, program version 393dd31cd4e1
program: Player (search.hpp, weights.bin 1417108 bytes)
RULES: certain 112 of 112 right; disputed 6 of 6 as we read them
HIDDEN HAND: 330 positions x 12 reshuffles (8 extreme, 4 random): move list changed in 0, win chances in 0, choice in 0; positions with any leak 0
  win() called on the real position differs with hidden tiles in 0 of 330 (for information: harmless only if callers hide the tiles first)
  planted leakers caught: 7 of 7 (7 caught); clean control wrongly flagged in 0 positions
  verdict: no leak found
CLEAR BEST MOVE: solved 24 of 40 = 60% at budget 1600; greedy 15.6 of 40 = 39%; a random move 1%
  of these won through a conflict: solved 10 of 16, greedy 7
same leak test, 40 positions, at 1,600 playouts:
HIDDEN HAND: 40 positions x 12 reshuffles (8 extreme, 4 random): move list changed in 0, win chances in 0, choice in 0; positions with any leak 0
WIN CHANCES: 400 of 400 positions done, 40 games each (stated at budget 1600, played at budget 0)
  stated  0- 10%: n= 75 stated 0.023 won 0.037 gap -0.014 (se 0.007)
  stated 10- 20%: n= 20 stated 0.144 won 0.167 gap -0.024 (se 0.029)
  stated 20- 30%: n= 28 stated 0.240 won 0.309 gap -0.069 (se 0.031)
  stated 30- 40%: n= 26 stated 0.351 won 0.390 gap -0.039 (se 0.035)
  stated 40- 50%: n= 49 stated 0.455 won 0.448 gap +0.007 (se 0.022)
  stated 50- 60%: n= 58 stated 0.553 won 0.520 gap +0.032 (se 0.018)
  stated 60- 70%: n= 38 stated 0.654 won 0.637 gap +0.017 (se 0.017)
  stated 70- 80%: n= 24 stated 0.745 won 0.751 gap -0.006 (se 0.031)
  stated 80- 90%: n= 13 stated 0.845 won 0.801 gap +0.044 (se 0.034)
  stated 90-100%: n= 69 stated 0.980 won 0.958 gap +0.021 (se 0.007)
  overall: mean gap (stated-won) +0.001 (se 0.006); average size of bin gap 0.024; typical error per position 0.108 (sampling noise removed)
STRENGTH: program at budget 1600, paired seats
  v greedy       : 15-0-1 (won-drawn-lost) in 16 games = 0.938 (se 0.062); ms per decision 275.1 v 0.2
  v SearchBot 80 : 29-0-1 (won-drawn-lost) in 30 games = 0.967 (se 0.033); ms per decision 255.9 v 5.7
  v SearchBot 600: 36-0-4 (won-drawn-lost) in 40 games = 0.900 (se 0.046); ms per decision 228.3 v 57.3
```

## Check of the "clear best move" answers (rule fixed beforehand, applied to all 40)
- 29 of 40 labels hold. In the other 11 another move wins as often, or nearly (92% to 100% in 120 play-outs by generation 2).
- Two faults in the proof program were found and mended: it missed that exchanging tiles twice can empty the bag and end the game (4 positions had more winning moves than listed), and it miscounted hidden tiles when one turn has two conflicts (no answer changed). After that the proof was played 35,600 times without a loss.
- Solved, all 40 with corrected answers: generation 2 at 1,600: 28; generation 1 at 600: 28; SearchBot 600: 28; greedy 15.6. (Before: 24, 24, 25, 15.6.)
- Solved, the 29 that hold: generation 2: 19; generation 1: 20; SearchBot 600: 22; greedy 13.2.
- In 2 of generation 2's 19 it then failed to carry out the win in the same turn.
- Generation 2's 10 misses: 4 are finishes through a conflict (SearchBot found all 4), 6 are quiet two-action finishes (SearchBot found none). In 6 of the 10 the winning move was not among the 12 moves it looked ahead on.
- The set holds only finishes this turn, by construction, so it says nothing about defence or the middle game. Results above in this file from before the check use the old answers.
