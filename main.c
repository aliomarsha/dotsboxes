#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "game.h"

int main(void)
{
    char line[16];
    int choice = 0;

    srand((unsigned int)time(NULL));            /* the bot picks randomly among equal moves */

    while (choice != 1 && choice != 2) {
        printf("Dots and Boxes\n");
        printf("1) Two players\n");
        printf("2) Play against the bot (you are Player A)\n");
        printf("Choose: ");
        fflush(stdout);

        if (fgets(line, sizeof line, stdin) == NULL)
            return 0;                           /* EOF: exit cleanly */
        if (sscanf(line, "%d", &choice) != 1)
            choice = 0;
    }

    if (choice == 1)
        game_run(HUMAN, HUMAN);
    else
        game_run(HUMAN, BOT);
    return 0;
}
