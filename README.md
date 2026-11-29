# Dots and Boxes – Sprint 1 (two players) + Sprint 2 (hard-level bot) + Sprint 3 (network + threads)

Board: 4x5 boxes (5x6 dots). Enter a move as `row1 col1 row2 col2`, e.g. `0 4 0 3`.
Completing a box gives you the box (A/B appears inside) and an extra turn.

At start-up choose a mode:
1. Two players on the same computer (Player A vs Player B)
2. Human (Player A) vs the hard-level bot (Player B)
3. Network game: host (you are Player A, port 5555)
4. Network game: join (you are Player B, type the host's IP address)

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
- net.h / net.c     : TCP sockets (host, join, send a line, receive a line)
- msgqueue.h / .c   : thread-safe queue (linked list + mutex) of opponent messages
- netgame.h / .c    : network game loop + receiver thread (Sprint 3)
- main.c            : mode menu and entry point
- Makefile, startgame.sh, .gitignore

## Sprint 3: network play and multithreading
Two players on two machines (or two VMs) play over TCP.
- **Host** (menu option 3) waits for a connection on port 5555 and is Player A.
- **Joiner** (option 4) types the host's IP and is Player B. Find the IP on the host with `ip addr`.
  For two Alpine VMs, set both network adapters to *Bridged* (or put them on the same host-only network).
- Protocol (plain text lines): `MOVE r1 c1 r2 c2` and `CHAT text`.
- Both machines keep their own `Board` and apply the same moves in the same order. The receiver
  validates every incoming move with `board_validate_move`, so a bad message cannot corrupt the game.
- The extra-turn rule is the same as in the local game.
- On your turn you can type `/say hello` to send a chat message instead of a move.

**Multithreading:** a *receiver thread* reads the socket while the main thread talks to the user.
It puts opponent moves in a queue (Lecture 6 linked-list queue) that both threads use, so every
access to the queue is protected by a `pthread_mutex_t` (`pthread_mutex_lock/unlock` in
`mq_push` / `mq_pop`). The main thread checks the queue every 0.1 s while waiting for the opponent.
At the end, `shutdown()` wakes the receiver, `pthread_join` waits for it, and `mq_destroy` frees the
queue, so Valgrind reports no leaks.

Quick test on one computer: open two terminals, run `./dotsboxes` in both; choose 3 in the first,
then 4 with IP `127.0.0.1` in the second.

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
