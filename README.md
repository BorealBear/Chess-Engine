
# AscendedBot

My attempt at creating a chess engine. Written in C++17, conforms to UCI. 

Hosted on Lichess: play it [here](https://lichess.org/@/AscendedBot)! Online intermittently. 

Estimated rating on Lichess (against other bots):
- 2192 Bullet, 14 games, W10, D0, L4
- 2073 Blitz, 30 games, W16, D5, L9

## Currently implemented (as of Dec 26, 2026)
- Bitboards for board/16 bit ints for moves
- (Iterative deepening) negamax search with alpha beta pruning and quiescence
- Transposition table (with Zobrist hashing)
- NNUE trained on Lichess Stockfish evaluations dataset (HalfKP, 40960 -> 256x2 -> 32 -> 32 -> 1, aka same architecture as Stockfish 12)
- UCI Loop

PREVIOUSLY USED
- Handcrafted eval function (aka AI generated). Has been replaced by NNUE

## In development (currently testing)
- Null move pruning
- Killer move, history heuristics for move ordering
- PVS, LMR
- Faster quiescence search
- Syzygy tablebase for endgames (currently testing with 3, 4, and 5 piece tables)
- Magic bitboards

## Next steps
- Clean up NNUE code
- Add 50 move rule detection (oops)
- Test different NNUE architectures
