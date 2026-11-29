#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "game.h"
#include "net.h"
#include "netgame.h"

int main(void)
{
    char line[64];
    char ip[64];
    int choice = 0;

    srand((unsigned int)time(NULL));            /* the bot picks randomly among equal moves */

    while (choice < 1 || choice > 4) {
        printf("Dots and Boxes\n");
        printf("1) Two players (same computer)\n");
        printf("2) Play against the bot (you are Player A)\n");
        printf("3) Network game: host (you are Player A)\n");
        printf("4) Network game: join (you are Player B)\n");
        printf("Choose: ");
        fflush(stdout);

        if (fgets(line, sizeof line, stdin) == NULL)
            return 0;                           /* EOF: exit cleanly */
        if (sscanf(line, "%d", &choice) != 1)
            choice = 0;
    }

    if (choice == 1) {
        game_run(HUMAN, HUMAN);
    } else if (choice == 2) {
        game_run(HUMAN, BOT);
    } else if (choice == 3) {
        netgame_host(NET_PORT);
    } else {
        printf("Enter the host's IP address: ");
        fflush(stdout);
        if (fgets(line, sizeof line, stdin) == NULL || sscanf(line, "%63s", ip) != 1) {
            printf("No IP address given.\n");
            return 0;
        }
        netgame_join(ip, NET_PORT);
    }
    return 0;
}
