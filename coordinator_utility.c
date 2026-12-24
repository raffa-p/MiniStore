#include "coordinator.h"
#include <errno.h>
#include "net_utils.h"
#include <stdio.h>

static void close_connection(Connection *conns) {
    if(conns->fd >= 0) {
        close(conns->fd);
    }
    conns->fd = -1;
    conns->in_len = 0;
    conns->out_len = 0;
    conns->out_sent = 0;
    conns->persistent = false;
}

static void accept_pending_connection (int listen_fd, Connection conns[MAX_CONNECTIONS]) {
    while (1) {
        int temp_fd = accept(listen_fd, NULL, NULL);
        if (temp_fd < 0) {
            if (errno == EAGAIN) break;
            if (errno == EINTR) continue;

            perror("accept failed");
            break;
        }

        if(temp_fd >= __FD_SETSIZE || set_nonblocking(temp_fd) < 0) {
            close(temp_fd);
            continue;
        }

        int index = -1;
        for(int i = 0; i < MAX_CONNECTIONS; i++) {
            if (conns[i].fd < 0) {
                index = i;
                break;
            }
        }
        if (index < 0) {
            fprintf(stderr, "Limite di connessioni raggiunto\n");
            close(temp_fd);
            continue;
        }

        conns[index].fd = temp_fd;
        conns[index].in_len = 0;
        conns[index].out_len = 0;
        conns[index].out_sent = 0;
        conns[index].persistent = false;  
    }
}