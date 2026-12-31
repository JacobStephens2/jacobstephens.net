# Games

Computer players and game reviews for modern board games. Nothing here is served by the site: the root `.htaccess` denies `tools/`.

## Tigris & Euphrates (`tigris/`)

| Path | What it is |
|---|---|
| `engine.hpp`, `test.cpp` | The rules, for 2 to 4 players, and their tests |
| `rules/` | The rules in words with sources and open questions, a slow second engine in Python written from them, and the comparison of the two |
| `net.hpp`, `search.hpp`, `weights.bin` | The player: an evaluation learned from games against itself, and look-ahead over what the player cannot see |
| `bots.hpp`, `main.cpp`, `weights.txt` | Fixed simple opponents and the match runner |
| `train/` | Self-play training and results |
| `web/` | The page to play it and have a finished game reviewed; `web/build.py` makes one self-contained file |

Not shown yet: how it does against strong people, and agreement with the printed rulebook (see the open questions in `rules/RULES.md`). Review finished games only; never use it for advice during a live game.

### Run it

```
cd tools/games/tigris
g++ -O3 -march=native -std=c++20 test.cpp -o /tmp/test && /tmp/test                      # rules
g++ -O3 -march=native -std=c++20 -pthread main.cpp -o /tmp/tigris
/tmp/tigris match best:240:weights.bin search:10:600 100 1                                # 100 pairs = 200 games; prints win rate and standard error
pip install ziglang                                                                      # compiler for the page
ZIG="$(python3 -c 'import ziglang,os;print(os.path.dirname(ziglang.__file__))')/zig" python3 web/build.py /tmp/page/index.html
node web/sandbox-test.mjs /tmp/page/index.html                                           # a whole game and its review; needs Playwright
```
