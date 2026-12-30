#include "net_utils.h"
#include "protocol.h"
#include "storage.h"

#include <arpa/inet.h>
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <signal.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <unistd.h>
#include <string.h>


int main(int argc, char *argv[]) {
    signal(SIGPIPE, SIG_IGN);

    Connection connections_list[MAX_CONNECTIONS];
    for (int i = 0; i < MAX_CONNECTIONS; i++) {
        connections_list[i].fd = -1;
        close_connection(&connections_list[i]);
    }

    uint16_t coordinator_port;
    uint16_t storage_port;
    char storage_directory[MAX_DIRNAME_LENGTH];

    fd_set read_fds, write_fds;

    if (argc != 4) {
        fprintf(stderr, "Usage: %s <coordinator_port> <storage_port> <storage_directory>\n", argv[0]);
        return EXIT_FAILURE;
    }
    
    if (
        port_validation(argv[1], (uint16_t *)&coordinator_port) < 0 ||
        port_validation(argv[2], (uint16_t *)&storage_port) < 0
    ) {
        fprintf(stderr, "Numero di porta Coordinator/Storage non valido.\n");
        return EXIT_FAILURE;
    }

    if (validate_storage_dir(argv[3]) < 0) {
        fprintf(stderr, "<storage_directory> inesistente o non e' una directory.\n");
        return EXIT_FAILURE;
    }
    strncpy(storage_directory, argv[3], strlen(argv[3]));

    
    
    // Registrazione dello Storage
    int fd = -1;
    if ((fd = create_connected_socket(coordinator_port)) < 0) {
        fprintf(stderr, "Errore di connessione al Coordinator\n");
        return EXIT_FAILURE;
    }
    
    // Creazione socket di ascolto per i Client 
    int listening_socket = -1;
    if (listening_socket = create_listening_socket(storage_port, BACKLOG_COORDINATOR) < 0) {
        fprintf(stderr, "Errore nella creazione del socket di ascolto.\n");
        return EXIT_FAILURE;
    }

    if (listening_socket >= FD_SETSIZE) {
        fprintf(stderr, "Errore listening socket (%d) >= FD_SETSIZE (%d).\n", listening_socket, FD_SETSIZE);
        close(listening_socket);
        return EXIT_FAILURE;
    }

    printf("Storage in ascolto sulla porta %d\nDirectory %s", storage_port, storage_directory);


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


    return 0;
}