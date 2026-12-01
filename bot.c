#include <stdlib.h>
#include "bot.h"

/* When this many (or fewer) edges remain, the bot searches the whole game. */

#define ENDGAME_EDGES 10
#define INF 1000000

/* Linked list of candidate moves (Lecture 6) */
typedef struct moveNode {
    Move mv;
    struct moveNode *next;
} MoveNode;

static void list_push(MoveNode **head, Move m)
{
    MoveNode *n = (MoveNode *)malloc(sizeof(MoveNode));
    if (n == NULL)
        return;
    n->mv = m;
    n->next = *head;
    *head = n;
}

static int list_size(const MoveNode *head)
{
    int n = 0;
    while (head != NULL) {
        n++;
        head = head->next;
    }
    return n;
}

static Move list_get(const MoveNode *head, int idx)
{
    while (idx-- > 0)
        head = head->next;
    return head->mv;
}

static void list_free(MoveNode **head)
{
    while (*head != NULL) {
        MoveNode *temp = *head;
        *head = (*head)->next;
        free(temp);
    }
}

/* O(1): the largest number of sides among the (1 or 2) boxes the edge touches,
   measured BEFORE the edge is drawn.
   3 -> the move completes a box (capture)
   2 -> the move gives the opponent a box (creates a 3rd side)
   0/1 -> safe move */
static int touched_max_sides(const Board *b, const Move *m)
{
    int best = 0, s;
    if (m->r1 == m->r2) {                               /* horizontal */
        int r = m->r1;
        int c = m->c1 < m->c2 ? m->c1 : m->c2;
        if (r > 0)    { s = board_sides(b, r - 1, c); if (s > best) best = s; }
        if (r < ROWS) { s = board_sides(b, r, c);     if (s > best) best = s; }
    } else {                                            /* vertical */
        int r = m->r1 < m->r2 ? m->r1 : m->r2;
        int c = m->c1;
        if (c > 0)    { s = board_sides(b, r, c - 1); if (s > best) best = s; }
        if (c < COLS) { s = board_sides(b, r, c);     if (s > best) best = s; }
    }
    return best;
}

/* 0 = capture first, 1 = safe, 2 = sacrifice last */
static int move_class(const Board *b, const Move *m)
{
    int s = touched_max_sides(b, m);
    if (s == 3) return 0;
    if (s == 2) return 2;
    return 1;
}

/* Insertion sort on move_class so alpha-beta sees the best moves first. */
static void order_moves(const Board *b, Move moves[], int n)
{
    int key[TOTAL_EDGES];
    for (int i = 0; i < n; i++)
        key[i] = move_class(b, &moves[i]);

    for (int i = 1; i < n; i++) {
        Move m = moves[i];
        int k = key[i];
        int j = i - 1;
        while (j >= 0 && key[j] > k) {
            moves[j + 1] = moves[j];
            key[j + 1] = key[j];
            j--;
        }
        moves[j + 1] = m;
        key[j + 1] = k;
    }
}

/* Minimax with alpha-beta pruning.
   Returns (score of `me`) - (score of opponent) at the end of the search.
   A player who completes a box moves again, so the side to move may not change. */
static int search(const Board *b, int player, int me, int depth, int alpha, int beta)
{
    Move moves[TOTAL_EDGES];
    int n, best;

    if (board_is_full(b) || depth == 0)
        return b->score[me] - b->score[1 - me];

    n = board_list_moves(b, moves);
    order_moves(b, moves, n);

    best = (player == me) ? -INF : INF;
    for (int i = 0; i < n; i++) {
        Board next = *b;                         /* struct copy (Lecture 5) */
        int done = board_apply_move(&next, moves[i].r1, moves[i].c1,
                                    moves[i].r2, moves[i].c2, player);
        int nextPlayer = done ? player : 1 - player;
        int val = search(&next, nextPlayer, me, depth - 1, alpha, beta);

        if (player == me) {
            if (val > best) best = val;
            if (best > alpha) alpha = best;
        } else {
            if (val < best) best = val;
            if (best < beta) beta = best;
        }
        if (alpha >= beta)
            break;                               /* prune */
    }
    return best;
}

/* Layer 1: full alpha-beta search of the endgame. */
static Move endgame_move(const Board *b, int player, const Move moves[], int n)
{
    Move ordered[TOTAL_EDGES];
    Move bestMove;
    int best = -INF;

    for (int i = 0; i < n; i++)
        ordered[i] = moves[i];
    order_moves(b, ordered, n);
    bestMove = ordered[0];

    for (int i = 0; i < n; i++) {
        Board next = *b;
        int done = board_apply_move(&next, ordered[i].r1, ordered[i].c1,
                                    ordered[i].r2, ordered[i].c2, player);
        int nextPlayer = done ? player : 1 - player;
        int val = search(&next, nextPlayer, player, n - 1, best, INF);
        if (val > best) {
            best = val;
            bestMove = ordered[i];
        }
    }
    return bestMove;
}

/* How many boxes would the opponent grab if it greedily took everything
   available after we play move m? */
static int boxes_given_away(const Board *b, int player, const Move *m)
{
    Board next = *b;
    int given = 0;
    int found = 1;

    board_apply_move(&next, m->r1, m->c1, m->r2, m->c2, player);

    while (found) {
        Move moves[TOTAL_EDGES];
        int n = board_list_moves(&next, moves);
        found = 0;
        for (int i = 0; i < n && !found; i++) {
            if (touched_max_sides(&next, &moves[i]) == 3) {
                given += board_apply_move(&next, moves[i].r1, moves[i].c1,
                                          moves[i].r2, moves[i].c2, 1 - player);
                found = 1;
            }
        }
    }
    return given;
}

void bot_choose_move(const Board *b, int player, Move *m)
{
    Move moves[TOTAL_EDGES];
    int n = board_list_moves(b, moves);        /* n >= 1 while the game is not over */

    /* Layer 1: endgame -> exact search */
    if (n <= ENDGAME_EDGES) {
        *m = endgame_move(b, player, moves, n);
        return;
    }

    /* Layer 2: take a box if one can be completed */
    for (int i = 0; i < n; i++) {
        if (move_class(b, &moves[i]) == 0) {
            *m = moves[i];
            return;
        }
    }

    /* Layer 3: pick a random safe move (one that does not create a 3rd side) */
    MoveNode *safe = NULL;
    Move firstSafe = moves[0];
    int haveSafe = 0;
    for (int i = 0; i < n; i++) {
        if (move_class(b, &moves[i]) == 1) {
            if (!haveSafe) {
                firstSafe = moves[i];
                haveSafe = 1;
            }
            list_push(&safe, moves[i]);
        }
    }
    if (haveSafe) {
        int size = list_size(safe);
        *m = (size > 0) ? list_get(safe, rand() % size) : firstSafe;
        list_free(&safe);
        return;
    }

    /* Layer 4: every move gives something away -> give away the fewest boxes */
    int bestGiven = INF;
    *m = moves[0];
    for (int i = 0; i < n; i++) {
        int given = boxes_given_away(b, player, &moves[i]);
        if (given < bestGiven) {
            bestGiven = given;
            *m = moves[i];
        }
    }
}
