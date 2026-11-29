#ifndef BOT_H
#define BOT_H

#include "board.h"

/* Chooses a valid move for `player` (0 = A, 1 = B) on board b.
   The board is not modified. */
void bot_choose_move(const Board *b, int player, Move *m);

#endif
