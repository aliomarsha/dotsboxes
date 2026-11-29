#ifndef GAME_H
#define GAME_H

#include <stddef.h>
#include "board.h"

typedef enum { HUMAN, BOT } PlayerType;

/* Runs a complete game on one machine. Player A is controlled by `a`, Player B by `b`.
   game_run(HUMAN, HUMAN) is the two-player game (Sprint 1);
   game_run(HUMAN, BOT) is human vs. the hard-level bot (Sprint 2). */
void game_run(PlayerType a, PlayerType b);

/* Helpers shared with netgame.c (Sprint 3) */
void game_print_scores(const Board *b);
void game_print_result(const Board *b);
int  game_read_line(char *line, size_t size);   /* 1 ok, 0 line too long (discarded), -1 EOF */
int  game_parse_move(const char *line, Move *m);/* 1 if "r1 c1 r2 c2", else 0 */
void game_print_move_error(MoveStatus st);

#endif
