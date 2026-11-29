#ifndef NET_H
#define NET_H

#include <stddef.h>

#define NET_PORT 5555

/* Wait for one player to connect. Returns the connected socket, or -1 on error. */
int net_host(int port);

/* Connect to a host. Returns the connected socket, or -1 on error. */
int net_join(const char *ip, int port);

/* Sends `text` followed by '\n'. Returns 0 on success, -1 on error. */
int net_send_line(int fd, const char *text);

/* Receives one line (without '\n'). Returns its length, or -1 if the connection closed. */
int net_recv_line(int fd, char *buf, size_t size);

#endif
