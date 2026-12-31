# Continue from generation 3

`gen3.f32` is the full-precision net behind `weights.bin`. The optimizer's state was not kept, so start with a low learning rate. Run from `tools/games/tigris`.

## Train
```
g++ -O3 -march=native -std=c++20 -pthread train/train.cpp -o /tmp/train
g++ -O3 -march=native -std=c++20 -pthread main.cpp -o /tmp/tigris
# out, seconds, threads, seed, start, learning rate, lambda, games a round, searched games a round, playouts, share of searched samples, file for searched games
/tmp/train /tmp/gen4.f32 7200 3 40 train/gen3.f32 3e-4 0.95 5000 200 110 0.2 /tmp/gen4.dat
/tmp/tigris match net:/tmp/gen4.f32 net:train/gen3.f32 500 1     # 1,000 games in seconds
/tmp/tigris pack /tmp/gen4.f32 weights.bin
```
Generation 3 took about 50 minutes on 2 threads. The searched games of generation 3 (250 MB) were not kept.

## Look-ahead to settle
Fix the number of games before starting; early leads shrank twice.
```
/tmp/tigris match tree:480:2:0.3:weights.bin best:480:weights.bin 100 201    # reply tree, 2 turns
/tmp/tigris match tree:480:4:0.3:weights.bin best:960:weights.bin 100 301    # with 4 turns, at a larger budget
```
If the reply tree also wins with these weights, set `Player::tree` to 0.3 in `search.hpp`, rebuild the page, and measure the time per move in the browser.
