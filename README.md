# Dots and Boxes – Sprint 1 (two players) + Sprint 2 (hard-level bot)

Board: 4x5 boxes (5x6 dots). Enter a move as `row1 col1 row2 col2`, e.g. `0 4 0 3`.
Completing a box gives you the box (A/B appears inside) and an extra turn.

At start-up choose a mode:
1. Two players (Player A vs Player B)
2. Human (Player A) vs the hard-level bot (Player B)

## Build / run
    make
    ./dotsboxes

## Debugging
    make valgrind                 # valgrind --leak-check=full
    gdb ./dotsboxes               # built with -g
    (gdb) break board_apply_move
    (gdb) run
    (gdb) print *b

## Alpine Linux VM: auto-start game with no login
1. Install tools: `apk add build-base git valgrind gdb`
2. `git clone <your repo> && cd DotsAndBoxes && make && make install`   (as root)
3. Edit `/etc/inittab`, replace the tty1 line with:

       tty1::respawn:/sbin/getty -n -l /usr/local/bin/startgame 38400 tty1 linux

4. `reboot` – the game appears immediately, no username/password.
   (Serial console: apply the same change to the ttyS0 line. Keep tty2 as a normal login.)

## Files
- board.h / board.c : board state, drawing, validation, box completion (O(1) check), move listing
- game.h / game.c   : turn loop, human input validation, bot turns, scores, winner
- bot.h / bot.c     : hard-level bot (4 layers + alpha-beta endgame search)
- main.c            : mode menu and entry point
- Makefile, startgame.sh, .gitignore

## The hard-level bot (bot.c)
Each turn the bot goes through these layers in order:
1. **Endgame (<= 12 undrawn edges):** exact minimax with alpha-beta pruning to the end of the game.
   It handles extra turns (the side to move does not change after a capture), and finds
   sacrifices that win more boxes later (e.g. giving away 2 boxes to keep control of a long chain).
2. **Capture:** if some box has 3 sides, complete it.
3. **Safe move:** otherwise play a random edge that does not create a 3rd side on any box.
4. **Forced sacrifice:** if every move gives something away, simulate each move on a copy of the
   board and pick the one after which a greedy opponent captures the fewest boxes (shortest chain).

Moves come only from `board_list_moves` (undrawn edges) and are re-checked with
`board_validate_move` before being played, so the bot never repeats or plays an invalid line.

## Complexity (for the report)
Let E = 49 (number of edges), B = 20 (number of boxes), n = number of undrawn edges.

| Operation | Cost |
|---|---|
| Is a box complete? (`board_sides`) | O(1) – four array lookups |
| Apply a move (`board_apply_move`) | O(1) – touches at most 2 boxes |
| List legal moves (`board_list_moves`) | O(E) |
| Classify a move (capture/safe/sacrifice) | O(1) |
| Layer 2 and 3 (capture / safe move) | O(n) |
| Layer 4 (forced sacrifice) | O(n) moves x O(n^2) greedy simulation = O(n^3) worst case, tiny since n is small |
| Layer 1 (alpha-beta, depth n) | O(n!) worst case without pruning; with pruning and good ordering (captures first, sacrifices last) about O(b^(n/2)) where b is the branching factor, at most n |

The endgame threshold keeps the search small (n <= 12), so every bot move is instant. Memory:
the search uses small fixed arrays and struct copies on the stack (depth <= 12, each `Board` is
about 100 bytes), and the candidate list in layer 3 is a malloc'd linked list that is freed
before the function returns (no leaks).
