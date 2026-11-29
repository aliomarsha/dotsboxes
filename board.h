#ifndef BOARD_H
#define BOARD_H

#define ROWS 4              /* boxes per column  (dots: ROWS+1) */
#define COLS 5              /* boxes per row     (dots: COLS+1) */
#define TOTAL_BOXES (ROWS * COLS)
#define TOTAL_EDGES (((ROWS + 1) * COLS) + (ROWS * (COLS + 1)))

typedef struct {
    char h[ROWS + 1][COLS];     /* horizontal edges: h[r][c] joins dot (r,c)-(r,c+1) */
    char v[ROWS][COLS + 1];     /* vertical edges:   v[r][c] joins dot (r,c)-(r+1,c) */
    char owner[ROWS][COLS];     /* 'A', 'B' or ' ' */
    int  score[2];              /* score[0] = A, score[1] = B */
    int  boxes_claimed;
    int  edges_drawn;
} Board;

/* A move = a line between two adjacent dots */
typedef struct {
    int r1, c1, r2, c2;
} Move;

/* Result codes for board_validate_move */
typedef enum {
    MOVE_OK = 0,
    MOVE_OUT_OF_RANGE,
    MOVE_NOT_ADJACENT,
    MOVE_ALREADY_DRAWN
} MoveStatus;

void       board_init(Board *b);
void       board_print(const Board *b);
MoveStatus board_validate_move(const Board *b, int r1, int c1, int r2, int c2);
/* Draws the line (must be valid). Returns the number of boxes it completed (0-2). */
int        board_apply_move(Board *b, int r1, int c1, int r2, int c2, int player);
int        board_is_full(const Board *b);

/* Used by the bot */
int        board_sides(const Board *b, int r, int c);      /* edges drawn around a box: 0-4 */
int        board_list_moves(const Board *b, Move out[]);   /* fills out[] with all undrawn edges, returns count */

#endif
