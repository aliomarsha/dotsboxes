#ifndef GAME_H
#define GAME_H

typedef enum { HUMAN, BOT } PlayerType;

/* Runs a complete game. Player A is controlled by `a`, Player B by `b`.
   game_run(HUMAN, HUMAN) is the two-player game (Sprint 1);
   game_run(HUMAN, BOT) is human vs. the hard-level bot (Sprint 2). */
void game_run(PlayerType a, PlayerType b);

#endif
