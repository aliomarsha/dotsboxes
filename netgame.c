#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <pthread.h>
#include "board.h"
#include "game.h"
#include "net.h"
#include "msgqueue.h"
#include "netgame.h"

#define LINE_BUF 128

/* stdout is shared by the main thread and the receiver thread. */
static pthread_mutex_t print_lock = PTHREAD_MUTEX_INITIALIZER;

#define PRINT_BEGIN() pthread_mutex_lock(&print_lock)
#define PRINT_END()   do { fflush(stdout); pthread_mutex_unlock(&print_lock); } while (0)

typedef struct {
    int fd;
    MsgQueue *queue;
} RecvArgs;

/* Receiver thread: reads lines from the socket while the main thread talks to the user.
   MOVE lines are put in the shared queue; CHAT lines are printed immediately. */
static void *receiver_thread(void *arg)
{
    RecvArgs *a = (RecvArgs *)arg;
    char line[LINE_BUF];
    Move m;

    while (net_recv_line(a->fd, line, sizeof line) >= 0) {
        if (strncmp(line, "MOVE ", 5) == 0) {
            if (sscanf(line + 5, "%d %d %d %d", &m.r1, &m.c1, &m.r2, &m.c2) == 4)
                mq_push(a->queue, MSG_MOVE, &m);
        } else if (strncmp(line, "CHAT ", 5) == 0) {
            PRINT_BEGIN();
            printf("\n[Opponent] %s\n", line + 5);
            PRINT_END();
        }
    }
    mq_push(a->queue, MSG_QUIT, NULL);          /* connection closed */
    return NULL;
}

/* My turn: read from the keyboard until a valid move is typed.
   "/say text" sends a chat message instead. Returns 1 on success, -1 on EOF. */
static int local_turn(const Board *b, int me, int fd, Move *m)
{
    char line[LINE_BUF];

    while (1) {
        PRINT_BEGIN();
        printf("Player %c (you), enter your move: row1 col1 row2 col2 "
               "(or /say message):\n", me == 0 ? 'A' : 'B');
        PRINT_END();

        /* the lock is NOT held here: the opponent's chat can still print while you type */
        int rc = game_read_line(line, sizeof line);
        if (rc < 0)
            return -1;
        if (rc == 0) {
            PRINT_BEGIN();
            printf("Invalid input. Type four numbers: row1 col1 row2 col2.\n");
            PRINT_END();
            continue;
        }

        line[strcspn(line, "\n")] = '\0';
        if (strncmp(line, "/say ", 5) == 0) {
            char msg[LINE_BUF + 8];
            snprintf(msg, sizeof msg, "CHAT %s", line + 5);
            net_send_line(fd, msg);
            continue;
        }

        if (!game_parse_move(line, m)) {
            PRINT_BEGIN();
            printf("Invalid input. Type four numbers: row1 col1 row2 col2.\n");
            PRINT_END();
            continue;
        }

        MoveStatus st = board_validate_move(b, m->r1, m->c1, m->r2, m->c2);
        if (st == MOVE_OK)
            return 1;
        PRINT_BEGIN();
        game_print_move_error(st);
        PRINT_END();
    }
}

/* The game loop for both machines. `me` is 0 for the host (A) and 1 for the joiner (B).
   Both machines keep their own Board and apply the same moves in the same order. */
static void netgame_run(int fd, int me)
{
    Board board;
    MsgQueue queue;
    RecvArgs args;
    pthread_t receiver;
    int player = 0;
    int running = 1;

    mq_init(&queue);
    args.fd = fd;
    args.queue = &queue;
    if (pthread_create(&receiver, NULL, receiver_thread, &args) != 0) {
        printf("Could not start the receiver thread.\n");   /* no thread yet: no lock needed */
        mq_destroy(&queue);
        close(fd);
        return;
    }

    board_init(&board);
    PRINT_BEGIN();
    printf("Connected! You are Player %c.\n", me == 0 ? 'A' : 'B');
    game_print_scores(&board);
    board_print(&board);
    PRINT_END();

    while (running && !board_is_full(&board)) {
        Move m;

        if (player == me) {
            char msg[64];
            if (local_turn(&board, me, fd, &m) < 0) {
                PRINT_BEGIN();
                printf("\nInput closed. Leaving the game.\n");
                PRINT_END();
                running = 0;
                break;
            }
            snprintf(msg, sizeof msg, "MOVE %d %d %d %d", m.r1, m.c1, m.r2, m.c2);
            if (net_send_line(fd, msg) < 0) {
                PRINT_BEGIN();
                printf("Connection lost.\n");
                PRINT_END();
                running = 0;
                break;
            }
        } else {
            MsgType type;
            int got = 0;

            PRINT_BEGIN();
            printf("Waiting for the opponent's move...\n");
            PRINT_END();

            while (!got) {
                if (mq_pop(&queue, &type, &m)) {
                    got = 1;
                } else {
                    usleep(100000);             /* nothing yet: wait 0.1 s and look again */
                }
            }
            if (type == MSG_QUIT) {
                PRINT_BEGIN();
                printf("The opponent disconnected.\n");
                PRINT_END();
                running = 0;
                break;
            }
            if (board_validate_move(&board, m.r1, m.c1, m.r2, m.c2) != MOVE_OK) {
                PRINT_BEGIN();
                printf("The opponent sent an invalid move. Ending the game.\n");
                PRINT_END();
                running = 0;
                break;
            }
            PRINT_BEGIN();
            printf("Opponent (Player %c) plays: %d %d %d %d\n",
                   player == 0 ? 'A' : 'B', m.r1, m.c1, m.r2, m.c2);
            PRINT_END();
        }

        int completed = board_apply_move(&board, m.r1, m.c1, m.r2, m.c2, player);

        PRINT_BEGIN();
        game_print_scores(&board);
        board_print(&board);
        if (completed > 0 && !board_is_full(&board))
            printf("Player %c completed %d box%s and plays again.\n",
                   player == 0 ? 'A' : 'B', completed, completed == 1 ? "" : "es");
        PRINT_END();

        if (completed == 0)
            player = 1 - player;
    }

    if (board_is_full(&board)) {
        PRINT_BEGIN();
        game_print_result(&board);
        PRINT_END();
    }

    shutdown(fd, SHUT_RDWR);                    /* wakes the receiver thread if it is still reading */
    pthread_join(receiver, NULL);
    close(fd);
    mq_destroy(&queue);
}

void netgame_host(int port)
{
    int fd;

    printf("Waiting for an opponent on port %d ...\n", port);
    printf("(Tell them your IP address, e.g. from the command: ip addr)\n");
    fflush(stdout);

    fd = net_host(port);
    if (fd < 0) {
        printf("Could not host the game.\n");
        return;
    }
    netgame_run(fd, 0);
}

void netgame_join(const char *ip, int port)
{
    int fd;

    printf("Connecting to %s:%d ...\n", ip, port);
    fflush(stdout);

    fd = net_join(ip, port);
    if (fd < 0) {
        printf("Could not connect to the host.\n");
        return;
    }
    netgame_run(fd, 1);
}