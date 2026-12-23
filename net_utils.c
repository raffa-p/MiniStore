#include "net_utils.h"

#include <arpa/inet.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <string.h>
#include <unistd.h>

int set_nonblocking(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags < 0) {
        return -1;
    }
    return fcntl(fd, F_SETFL, flags | O_NONBLOCK);
}

int create_listening_socket(uint16_t port, int backlog) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        perror("listen socket creation failed");
        return -1;
    }

    // Imposta l'opzione SO_REUSEADDR per riutilizzare l'indirizzo
    int optval = 1;
    if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &optval, sizeof(optval)) < 0) {
        perror("setsockopt failed");
        close(fd);
        return -1;
    }

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    int res = inet_pton(AF_INET, ADDRESS_IP, &addr.sin_addr);
    if(res == 0) {
        fprintf(stderr, "inet_pton failed");
        close(fd);
        return -1;
    }
    if(res < 0) {
        perror("inet_pton failed");
        close(fd);
        return -1;
    }

    if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind failed");
        close(fd);
        return -1;
    }

    if (listen(fd, backlog) < 0) {
        perror("listen failed");
        close(fd);
        return -1;
    }

    return fd;
}