#include "protocol.h"
#include "net_utils.h"
#include "coordinator.h"

#include <arpa/inet.h>
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <signal.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <unistd.h>
#include <sys/select.h>



Storage *storages_list = NULL; // Lista di Storage registrati
int index_storages = 0;   // Indice dell'ultimo Storage registrato
File *files_list = NULL; // Lista dei file (indice) in ordine alfabetico
int num_files = 0; // Numero dei file nell'indice



int main(int argc, char *argv[]) {
    signal(SIGPIPE, SIG_IGN);
    
    Connection connections_list[MAX_CONNECTIONS];
    for (int i = 0; i < MAX_CONNECTIONS; i++) {
        connections_list[i].fd = -1;
        close_connection(&connections_list[i]);
    }

    fd_set read_fds, write_fds;

    uint16_t coordinator_port = 0;

    if (argc != 2) {
        fprintf(stderr, "Usage: %s <coordinator_port>\n", argv[0]);
        return EXIT_FAILURE;
    }
    
    if(port_validation(argv[1], &coordinator_port) < 0) {
        fprintf(stderr, "Numero di porta del Coordinator non valido.\n");
        return EXIT_FAILURE;
    }

    int listening_socket = -1;

    if ((listening_socket = create_listening_socket(coordinator_port, BACKLOG_COORDINATOR)) < 0) {
        fprintf(stderr, "Errore nella creazione del socket di ascolto.\n");
        return EXIT_FAILURE;
    }

    if (listening_socket >= FD_SETSIZE) {
        fprintf(stderr, "Errore listening socket (%d) >= FD_SETSIZE (%d).\n", listening_socket, FD_SETSIZE);
        close(listening_socket);
        return EXIT_FAILURE;
    }

    printf("Coordinator in ascolto sulla porta %u\n", coordinator_port);

    
    
    
    while (1) {
        FD_ZERO(&read_fds);
        FD_ZERO(&write_fds);
        
        int max_fd = listening_socket;
        
        FD_SET(listening_socket, &read_fds);
        
        for (int i = 0; i < MAX_CONNECTIONS; i++) {
            int fd = connections_list[i].fd;
            if (fd < 0) continue;
            if (connections_list[i].out_len > 0) FD_SET(fd, &write_fds);
            else if (connections_list[i].status == CLOSING) {
                close_connection(&connections_list[i]);
                continue;
            }
            else FD_SET(fd, &read_fds);

            if (fd > max_fd) max_fd = fd;
        }

        int ready = select(max_fd + 1, &read_fds, &write_fds, NULL, NULL);
        if (ready < 0) {
            if (errno == EINTR) continue;
            perror("select failed");
            break;
        }

        if (FD_ISSET(listening_socket, &read_fds)) accept_pending_connection(listening_socket, connections_list);

        for (int i = 0; i < MAX_CONNECTIONS; i++) {
            if (connections_list[i].fd >= 0 && FD_ISSET(connections_list[i].fd, &write_fds)) handle_write(&connections_list[i]);
            if (connections_list[i].fd >= 0 && FD_ISSET(connections_list[i].fd, &read_fds)) handle_read(&connections_list[i]);
        }
    }

    close(listening_socket);
    free_storages_list();
    free_files_list();


    return 0;
}