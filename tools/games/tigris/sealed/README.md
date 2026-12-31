# Sealed tests

Whoever trains or changes the player should not read `src/`, `data/` or `fixed/`: a player tuned to these positions would make them worthless. Run them and use the totals only.

`./run.sh quick` runs all five parts (rules, hidden-hand leaks, clear best moves, matches, win chances); `./run.sh leak` runs one. Settings are listed at the top of `run.sh`. Past totals are in the `.md` files, for versions named by checksum.

The clear-best-move set is used up: the player's finish check now works the same way as the proof behind its answers.
