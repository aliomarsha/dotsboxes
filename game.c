#include <stdio.h>
#include <string.h>
#include "board.h"
#include "bot.h"
#include "game.h"

#define LINE_BUF 128

static void print_stars(void)
{
    for (int i = 0; i < 78; i++) putchar('*');
    putchar('\n');
}

void game_print_scores(const Board *b)
{
    print_stars();
    printf("Player A score: %d\n", b->score[0]);
    printf("Player B score: %d\n", b->score[1]);
    print_stars();
}

void game_print_result(const Board *b)
{
    printf("\n");
    print_stars();
    printf("GAME OVER\n");
    printf("Final score -> Player A: %d | Player B: %d\n", b->score[0], b->score[1]);
    if (b->score[0] > b->score[1])
        printf("Player A wins!\n");
    else if (b->score[1] > b->score[0])
        printf("Player B wins!\n");
    else
        printf("It's a tie!\n");
    print_stars();
}

/* Reads one line from the keyboard. Returns 1 on success, 0 if the line was
   too long (the rest is discarded), -1 on EOF. */
int game_read_line(char *line, size_t size)
{
    size_t len;

    if (fgets(line, (int)size, stdin) == NULL)
        return -1;

    len = strlen(line);
    if (len > 0 && line[len - 1] != '\n' && len == size - 1) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF)
            ;
        return 0;
    }
    return 1;
}

/* Parses "r1 c1 r2 c2" (and nothing else). Returns 1 on success. */
int game_parse_move(const char *line, Move *m)
{
    char extra;
    return sscanf(line, "%d %d %d %d %c", &m->r1, &m->c1, &m->r2, &m->c2, &extra) == 4;
}

void game_print_move_error(MoveStatus st)
{
    if (st == MOVE_OUT_OF_RANGE)
        printf("Out of range. Rows are 0-%d and columns are 0-%d.\n", ROWS, COLS);
    else if (st == MOVE_NOT_ADJACENT)
        printf("Dots must be directly next to each other (horizontally or vertically).\n");
    else if (st == MOVE_ALREADY_DRAWN)
        printf("That line has already been drawn. Try another.\n");
}

/* Asks the human until a valid move is typed. Returns 1 on success, -1 on EOF. */
static int human_move(const Board *b, int player, Move *m)
{
    char line[LINE_BUF];

    while (1) {
        printf("Player %c's turn. Enter the row and column of the first dot "
               "and of the second dot (e.g., 0 0 0 1):\n", player == 0 ? 'A' : 'B');
        fflush(stdout);

        int rc = game_read_line(line, sizeof line);
        if (rc < 0)
            return -1;
        if (rc == 0 || !game_parse_move(line, m)) {
            printf("Invalid input. Type four numbers: row1 col1 row2 col2.\n");
            continue;
        }

        MoveStatus st = board_validate_move(b, m->r1, m->c1, m->r2, m->c2);
        if (st == MOVE_OK)
            return 1;
        game_print_move_error(st);
    }
}

void game_run(PlayerType a, PlayerType b)
{
    Board board;
    PlayerType type[2];
    int player = 0;                            /* 0 = A, 1 = B */

    type[0] = a;
    type[1] = b;

    board_init(&board);
    game_print_scores(&board);
    board_print(&board);

    while (!board_is_full(&board)) {
        Move m;

        if (type[player] == HUMAN) {
            if (human_move(&board, player, &m) < 0) {
                printf("\nInput closed. Exiting game.\n");
                return;
            }
        } else {
            bot_choose_move(&board, player, &m);
            if (board_validate_move(&board, m.r1, m.c1, m.r2, m.c2) != MOVE_OK) {
                printf("Internal error: the bot chose an invalid move.\n");
                return;
            }
            printf("Bot (Player %c) plays: %d %d %d %d\n",
                   player == 0 ? 'A' : 'B', m.r1, m.c1, m.r2, m.c2);
        }

        int completed = board_apply_move(&board, m.r1, m.c1, m.r2, m.c2, player);

        game_print_scores(&board);
        board_print(&board);

        if (completed == 0)
            player = 1 - player;               /* extra turn only if a box was completed */
        else if (!board_is_full(&board))
            printf("Player %c completed %d box%s and plays again.\n",
                   player == 0 ? 'A' : 'B', completed, completed == 1 ? "" : "es");
    }

    game_print_result(&board);
}
