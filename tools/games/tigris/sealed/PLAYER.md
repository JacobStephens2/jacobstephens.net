# Player, frozen copy in sealed/frozen, version 7b5b32ea545b (copied 05:05:13 UTC, 31 Dec 2026), totals only

    e4e2c973b089248b290ec8625d9a2a25db6b9a03741472653dab94729991d917  search.hpp
    a275f2ed0914e6e9cb72e03d6d9dd99132119e4868da1c1856c2e3545a8f2ac0  net.hpp
    e35f191c57a95814ad089e3cecebdc84063caf3153a5192759803fcea7a03d16  weights.bin
    bb82a907b1235f7055d1637d0d2e7266bc159012d6ff8c741cc2cebd869a2f01  engine.hpp

```
sealed tests, 2026-12-31T05:08Z, program version 7b5b32ea545b
program: Player (search.hpp, weights.bin 1417058 bytes)
RULES: certain 112 of 112 right; disputed 6 of 6 as we read them
HIDDEN HAND: 330 positions x 12 reshuffles (8 extreme, 4 random): move list changed in 0, win chances in 0, choice in 0; positions with any leak 0
  win() called on the real position differs with hidden tiles in 0 of 330 (for information: harmless only if callers hide the tiles first)
  planted leakers caught: 7 of 7 (7 caught); clean control wrongly flagged in 0 positions
  verdict: no leak found
CLEAR BEST MOVE: solved 24 of 40 = 60% at budget 600; greedy 15.6 of 40 = 39%; a random move 1%
  of these won through a conflict: solved 9 of 16, greedy 7
STRENGTH: program at budget 600, paired seats
  v greedy       : 40-0-0 (won-drawn-lost) in 40 games = 1.000 (se 0.000); ms per decision 151.1 v 0.2
  v SearchBot 80 : 39-0-3 (won-drawn-lost) in 42 games = 0.929 (se 0.039); ms per decision 131.6 v 5.7
  v SearchBot 600: 30-0-6 (won-drawn-lost) in 36 games = 0.833 (se 0.057); ms per decision 111.5 v 56.4
Setting used to play positions out (budget 0, evaluation alone):
  v greedy       : 98-0-2 (won-drawn-lost) in 100 games = 0.980 (se 0.014); ms per decision 0.1 v 0.2
  v SearchBot 80 : 88-0-12 (won-drawn-lost) in 100 games = 0.880 (se 0.031); ms per decision 0.2 v 6.0
WIN CHANCES: 400 of 400 positions done, 40 games each (stated at budget 600, played at budget 0)
  stated  0- 10%: n= 59 stated 0.015 won 0.013 gap +0.002 (se 0.005)
  stated 10- 20%: n= 21 stated 0.145 won 0.113 gap +0.032 (se 0.020)
  stated 20- 30%: n= 30 stated 0.252 won 0.236 gap +0.017 (se 0.021)
  stated 30- 40%: n= 33 stated 0.353 won 0.340 gap +0.013 (se 0.022)
  stated 40- 50%: n= 51 stated 0.456 won 0.444 gap +0.012 (se 0.018)
  stated 50- 60%: n= 54 stated 0.551 won 0.532 gap +0.019 (se 0.017)
  stated 60- 70%: n= 49 stated 0.646 won 0.595 gap +0.051 (se 0.017)
  stated 70- 80%: n= 21 stated 0.750 won 0.687 gap +0.062 (se 0.032)
  stated 80- 90%: n= 18 stated 0.837 won 0.832 gap +0.005 (se 0.033)
  stated 90-100%: n= 64 stated 0.980 won 0.958 gap +0.022 (se 0.008)
  overall: mean gap (stated-won) +0.022 (se 0.005); average size of bin gap 0.022; typical error per position 0.089 (sampling noise removed)
```

Notes
- Rules: 118 questions (112 certain, 6 disputed). Sources are search summaries of rulebooks, rules pages and forums plus our own reading; the pages themselves could not be opened, and few came from a named question-and-answer thread. Five rules broken on purpose in a private copy were each noticed. The disputed score only says whether the engine reads the rule as we do.
- Hidden hand: "win chances" means every number returned for every move. win() on an unmasked position uses the opponent's real tiles; that is by design of SearchBot but callers must hide them.
- Clear best move: the winning move forces a finished, won game this turn against every hidden hand, proved by trying everything; the (up to two) best other moves found by search won at most 80% of 20 play-outs. Boards come from self-play; the opponent's points were set to make the finish close, so these are partly composed positions.
- Win chances: one position per self-play game, secret seeds; hidden tiles are redrawn before each play-out. Each program is compared with its own play at a cheap setting, so this does not show how its numbers would hold against people or other programs, and the two programs' figures rest on different play-outs.
- Strength: standard errors are over pairs of games with seats exchanged. SearchBot v SearchBot 600 is the same program twice, so its true value is 0.5; the baseline matches are few because the machine was shared (ms per decision is inflated for the same reason).

## Check of the "clear best move" answers (rule fixed beforehand, applied to all 40)
- 29 of 40 labels hold. In the other 11 another move wins as often, or nearly (92% to 100% in 120 play-outs by generation 2).
- Two faults in the proof program were found and mended: it missed that exchanging tiles twice can empty the bag and end the game (4 positions had more winning moves than listed), and it miscounted hidden tiles when one turn has two conflicts (no answer changed). After that the proof was played 35,600 times without a loss.
- Solved, all 40 with corrected answers: generation 2 at 1,600: 28; generation 1 at 600: 28; SearchBot 600: 28; greedy 15.6. (Before: 24, 24, 25, 15.6.)
- Solved, the 29 that hold: generation 2: 19; generation 1: 20; SearchBot 600: 22; greedy 13.2.
- In 2 of generation 2's 19 it then failed to carry out the win in the same turn.
- Generation 2's 10 misses: 4 are finishes through a conflict (SearchBot found all 4), 6 are quiet two-action finishes (SearchBot found none). In 6 of the 10 the winning move was not among the 12 moves it looked ahead on.
- The set holds only finishes this turn, by construction, so it says nothing about defence or the middle game. Results above in this file from before the check use the old answers.
