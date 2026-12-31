# Baseline: SearchBot (bots.hpp + weights.txt, 31 Dec 2026), totals only

```
RULES: certain 112 of 112 right; disputed 6 of 6 as we read them
sealed tests, 2026-12-31T04:38Z, program version 06b834161970
program: SearchBot (bots.hpp, weights.txt)
HIDDEN HAND: 330 positions x 12 reshuffles (8 extreme, 4 random): move list changed in 0, win chances in 0, choice in 0; positions with any leak 0
  win() called on the real position differs with hidden tiles in 330 of 330 (for information: harmless only if callers hide the tiles first)
  planted leakers caught: 7 of 7 (7 caught); clean control wrongly flagged in 0 positions
  verdict: no leak found
CLEAR BEST MOVE: solved 25 of 40 = 62% at budget 600; greedy 15.6 of 40 = 39%; a random move 1%
  of these won through a conflict: solved 13 of 16, greedy 7
STRENGTH: program at budget 600, paired seats
  v greedy       : 29-0-1 (won-drawn-lost) in 30 games = 0.967 (se 0.033); ms per decision 100.6 v 0.3
  v SearchBot 80 : 13-0-5 (won-drawn-lost) in 18 games = 0.722 (se 0.147); ms per decision 150.3 v 13.1
  v SearchBot 600: 5-0-7 (won-drawn-lost) in 12 games = 0.417 (se 0.154); ms per decision 136.2 v 139.2
Setting used to play positions out (budget 20), against greedy:
  v greedy       : 84-0-16 (won-drawn-lost) in 100 games = 0.840 (se 0.039); ms per decision 2.1 v 0.4
WIN CHANCES: 400 of 400 positions done, 40 games each (stated at budget 600, played at budget 20)
  stated  0- 10%: n= 73 stated 0.022 won 0.027 gap -0.005 (se 0.005)
  stated 10- 20%: n= 14 stated 0.141 won 0.204 gap -0.063 (se 0.035)
  stated 20- 30%: n= 21 stated 0.249 won 0.237 gap +0.012 (se 0.034)
  stated 30- 40%: n= 17 stated 0.352 won 0.316 gap +0.035 (se 0.041)
  stated 40- 50%: n= 49 stated 0.457 won 0.431 gap +0.026 (se 0.021)
  stated 50- 60%: n= 83 stated 0.549 won 0.507 gap +0.042 (se 0.017)
  stated 60- 70%: n= 38 stated 0.636 won 0.558 gap +0.078 (se 0.027)
  stated 70- 80%: n= 24 stated 0.739 won 0.720 gap +0.019 (se 0.031)
  stated 80- 90%: n= 19 stated 0.850 won 0.817 gap +0.033 (se 0.034)
  stated 90-100%: n= 62 stated 0.982 won 0.950 gap +0.032 (se 0.011)
  overall: mean gap (stated-won) +0.026 (se 0.007); average size of bin gap 0.032; typical error per position 0.120 (sampling noise removed)
```

Notes
- Rules: 118 questions (112 certain, 6 disputed). Sources are search summaries of rulebooks, rules pages and forums plus our own reading; the pages themselves could not be opened, and few came from a named question-and-answer thread. Five rules broken on purpose in a private copy were each noticed. The disputed score only says whether the engine reads the rule as we do.
- Hidden hand: "win chances" means every number returned for every move. win() on an unmasked position uses the opponent's real tiles; that is by design of SearchBot but callers must hide them.
- Clear best move: the winning move forces a finished, won game this turn against every hidden hand, proved by trying everything; the (up to two) best other moves found by search won at most 80% of 20 play-outs. Boards come from self-play; the opponent's points were set to make the finish close, so these are partly composed positions.
- Win chances: one position per self-play game, secret seeds; hidden tiles are redrawn before each play-out. Each program is compared with its own play at a cheap setting, so this does not show how its numbers would hold against people or other programs, and the two programs' figures rest on different play-outs.
- Strength: standard errors are over pairs of games with seats exchanged. SearchBot v SearchBot 600 is the same program twice, so its true value is 0.5; the baseline matches are few because the machine was shared (ms per decision is inflated for the same reason).

Run: `sealed/run.sh` (all parts), or name parts: `run.sh rules leak tactics match calib`; `PROGRAM=searchbot` repeats this baseline. Settings are listed at the top of run.sh. Win-chance and match results are kept per program version and resumed.

## Check of the "clear best move" answers (rule fixed beforehand, applied to all 40)
- 29 of 40 labels hold. In the other 11 another move wins as often, or nearly (92% to 100% in 120 play-outs by generation 2).
- Two faults in the proof program were found and mended: it missed that exchanging tiles twice can empty the bag and end the game (4 positions had more winning moves than listed), and it miscounted hidden tiles when one turn has two conflicts (no answer changed). After that the proof was played 35,600 times without a loss.
- Solved, all 40 with corrected answers: generation 2 at 1,600: 28; generation 1 at 600: 28; SearchBot 600: 28; greedy 15.6. (Before: 24, 24, 25, 15.6.)
- Solved, the 29 that hold: generation 2: 19; generation 1: 20; SearchBot 600: 22; greedy 13.2.
- In 2 of generation 2's 19 it then failed to carry out the win in the same turn.
- Generation 2's 10 misses: 4 are finishes through a conflict (SearchBot found all 4), 6 are quiet two-action finishes (SearchBot found none). In 6 of the 10 the winning move was not among the 12 moves it looked ahead on.
- The set holds only finishes this turn, by construction, so it says nothing about defence or the middle game. Results above in this file from before the check use the old answers.
