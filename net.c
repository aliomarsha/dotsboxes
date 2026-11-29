#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "net.h"

int net_host(int port)
{
    int server, client, yes = 1;
    struct sockaddr_in addr;

    server = socket(AF_INET, SOCK_STREAM, 0);
    if (server < 0) {
        perror("socket");
        return -1;
    }
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);

    memset(&addr, 0, sizeof addr);
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons((unsigned short)port);

    if (bind(server, (struct sockaddr *)&addr, sizeof addr) < 0) {
        perror("bind");
        close(server);
        return -1;
    }
    if (listen(server, 1) < 0) {
        perror("listen");
        close(server);
        return -1;
    }

    client = accept(server, NULL, NULL);
    if (client < 0)
        perror("accept");
    close(server);                              /* only one opponent is accepted */
    return client;
}

int net_join(const char *ip, int port)
{
    int fd;
    struct sockaddr_in addr;

    fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        perror("socket");
        return -1;
    }

    memset(&addr, 0, sizeof addr);
    addr.sin_family = AF_INET;
    addr.sin_port = htons((unsigned short)port);
    if (inet_pton(AF_INET, ip, &addr.sin_addr) != 1) {
        printf("Invalid IP address: %s\n", ip);
        close(fd);
        return -1;
    }

    if (connect(fd, (struct sockaddr *)&addr, sizeof addr) < 0) {
        perror("connect");
        close(fd);
        return -1;
    }
    return fd;
}

int net_send_line(int fd, const char *text)
{
    char buf[256];
    size_t len, sent = 0;

    snprintf(buf, sizeof buf, "%s\n", text);
    len = strlen(buf);

    while (sent < len) {
        ssize_t n = send(fd, buf + sent, len - sent, MSG_NOSIGNAL);
        if (n <= 0)
            return -1;
        sent += (size_t)n;
    }
    return 0;
}

int net_recv_line(int fd, char *buf, size_t size)
{
    size_t len = 0;
    char ch;

    while (1) {
        ssize_t n = recv(fd, &ch, 1, 0);
        if (n <= 0)
            return -1;                          /* closed or error */
        if (ch == '\n')
            break;
        if (ch != '\r' && len < size - 1)
            buf[len++] = ch;
    }
    buf[len] = '\0';
    return (int)len;
}
