# Player with wide search and win-this-turn check, frozen from disk 06:55:36 UTC 31 Dec 2026 (sealed/frozen3), 1,600 playouts with early stop, totals only

    2239ffab36a122e9797b080dd4b6d42a  search.hpp
    dae483fe7dbc6e4dbfa4004e89f10418  net.hpp
    929ece6e66cd49957af9237dc2a61989  weights.bin
    15102e8b3d9c34651579c08e83eac78a  engine.hpp

- Clear best moves: 40 of 40; 29 of the 29 that hold; win carried through the same turn in 400 of 400 tries (10 per position, opponent replying at random).
- First run said 39 of 40: the answer list had missed one winning exchange, now mended. Other programs' scores did not change (28, 28, 28; on the 29: 19, 20, 22); greedy 16.6 of 40.
- Hidden hand: 0 leaks in 330 positions and in 79 late positions (40 finishes, 32 decisions after them, 7 where the hidden hand decides the turn), 12 reshuffles each. Planted leakers caught: 7 of 7 on the 330, 8 of 8 on the late ones, including a win-this-turn check that trusts the real hand (it cannot show on the 330).
- The Player's check now works the same way as the proof behind the answers, so this set no longer measures anything beyond that check.
