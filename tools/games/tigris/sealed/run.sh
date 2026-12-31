#!/bin/bash
# Sealed tests. Prints totals only. Usage: run.sh [quick|full|rules|leak|calib|tactics|match ...]
#   quick (default): all five parts, one thread; the win-chance part stops after CAL_SECONDS (1100) and goes on next time
#   full: same with more games and a stronger setting for playing positions out
# Program: search.hpp + weights.bin from the repo if search.hpp is there, else SearchBot in bots.hpp. PROGRAM=searchbot forces SearchBot.
# REPO=<folder> tests another copy.
# Settings (environment): STATE_BUDGET PLAY_BUDGET CAL_POS CAL_GAMES CAL_SECONDS LEAK_BUDGET TAC_BUDGET MATCH_BUDGET PAIRS_GREEDY PAIRS_80 PAIRS_600 MATCH_SECONDS (per opponent)
set -u
D="$(cd "$(dirname "$0")" && pwd)"; REPO="${REPO:-$D/..}"
[ $# -eq 0 ] && set -- quick
[ -n "${AUTOGROUP:-}" ] && echo "$AUTOGROUP" > /proc/self/autogroup # AUTOGROUP=15 yields to the other agents' runs (affects the calling shell's session)
PB=0; { [ ! -f "$REPO/search.hpp" ] || [ "${PROGRAM:-}" = searchbot ]; } && PB=20 # cheap setting for playing positions out: the Player's evaluation alone, or a small SearchBot
case "$1" in
 full) export PLAY_BUDGET="${PLAY_BUDGET:-100}" CAL_SECONDS="${CAL_SECONDS:-100000}" MATCH_SECONDS="${MATCH_SECONDS:-100000}" PAIRS_GREEDY="${PAIRS_GREEDY:-100}" PAIRS_80="${PAIRS_80:-200}" PAIRS_600="${PAIRS_600:-200}"; set -- rules leak tactics match calib;;
 quick) export PLAY_BUDGET="${PLAY_BUDGET:-$PB}" MATCH_SECONDS="${MATCH_SECONDS:-300}" PAIRS_GREEDY="${PAIRS_GREEDY:-20}" PAIRS_80="${PAIRS_80:-50}" PAIRS_600="${PAIRS_600:-30}"; set -- rules leak tactics match calib;;
 *) export PLAY_BUDGET="${PLAY_BUDGET:-$PB}";;
esac
DEF=""; FILES="engine.hpp bots.hpp weights.txt"
if [ -f "$REPO/search.hpp" ] && [ "${PROGRAM:-}" != searchbot ]; then DEF="-DHAVE_SEARCH"; FILES="engine.hpp net.hpp search.hpp weights.bin"; fi
B="$D/build/$$"; mkdir -p "$B/repo" "$D/results" "$D/private"; trap 'rm -rf "$B"' EXIT
cp "$REPO"/*.hpp "$B/repo/" 2>/dev/null; cp "$REPO"/weights.* "$B/repo/" 2>/dev/null # one snapshot, so edits during a run do no harm
export TAG="$(cd "$B/repo"; { cat $FILES 2>/dev/null; cat "$D/src/prog.cpp"; echo "$DEF"; } | sha256sum | cut -c1-12)"
BIN="$D/build/sealed-$TAG-$(cat "$D"/src/* "$D"/fixed/* | sha256sum | cut -c1-8)" # built once per version
if [ ! -x "$BIN" ]; then
 if ! nice -n 15 g++ -O3 -march=native -std=c++20 -w $DEF -I"$D/src" -I"$B/repo" "$D"/src/{main,prog,rules,leak,calib,tactics,match}.cpp -o "$B/sealed" 2> "$D/private/compile.log"; then echo "does not compile against the current repo files (first message below)"; grep -m1 error "$D/private/compile.log" | sed "s#$D/##g"; exit 1; fi
 mv "$B/sealed" "$BIN"; fi
echo "sealed tests, $(date -u +%FT%RZ), program version $TAG"; nice -n 15 "$BIN" "$D" "$B/repo" name || { echo "program did not load"; exit 1; }
for p in "$@"; do nice -n 15 "$BIN" "$D" "$B/repo" "$p" || echo "$p: stopped with an error (code $?)"
 [ "$p" = leak ] && [ -z "${LEAK_SET:-}" ] && { echo "late positions, where a check for a win this turn is at work:"; LEAK_SET=leak_end.txt nice -n 15 "$BIN" "$D" "$B/repo" leak; }; done
