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
        fprintf(stderr, "inet_pton failed\n");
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

    if (set_nonblocking(fd) < 0) {
        perror("set_nonblocking failed");
        close(fd);
        return -1;
    }

    return fd;
}


int create_connected_socket(uint16_t dest_port) {
    if (dest_port == 0) {
        fprintf(stderr, "Porta di destinazione non valida\n");
        return -1;
    }

    int fd = -1;
    if ((fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("socket creation failed");
        return -1;
    }

    struct sockaddr_in dest_address;
    memset(&dest_address, 0, sizeof(dest_address));
    dest_address.sin_family = AF_INET;
    dest_address.sin_port = htons(dest_port);
    if (inet_pton(AF_INET, ADDRESS_IP, &dest_address.sin_addr) <= 0) {
        fprintf(stderr, "inet_pton failed: indirizzo '%s:%u' non valido.\n", ADDRESS_IP, dest_port);
        close(fd);
        return -1;
    }

    if (connect(fd, (struct sockaddr *)&dest_address, sizeof(dest_address)) < 0) {
        perror("connection failed");
        close(fd);
        return -1;
    }

    return fd;
}