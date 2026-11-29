#ifndef NETGAME_H
#define NETGAME_H

/* Host a game: wait for an opponent on `port`. The host is Player A. */
void netgame_host(int port);

/* Join a game hosted at `ip`:`port`. The joiner is Player B. */
void netgame_join(const char *ip, int port);

#endif
