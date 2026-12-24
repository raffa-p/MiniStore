#include "net_utils.h"
#include "protocol.h"

#include <arpa/inet.h>
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <signal.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <unistd.h>
#include <string.h>

typedef struct {
    uint16_t coordinator_port;
    uint16_t storage_port;
    char storage_directory[MAX_DIRNAME_LENGTH];
} Storage_st;


int main(int argc, char *argv[]) {

    Storage_st store;

    if (argc != 4) {
        fprintf(stderr, "Usage: %s <coordinator_port> <storage_port> <storage_directory>\n", argv[0]);
        return EXIT_FAILURE;
    }
    
    if (
        port_validation(argv[1], (uint16_t *)&store.coordinator_port) < 0 ||
        port_validation(argv[2], (uint16_t *)&store.storage_port) < 0
    ) {
        fprintf(stderr, "Numero di porta Coordinator/Storage non valido.\n");
        return EXIT_FAILURE;
    }

    if (validate_storage_dir(argv[3]) < 0) {
        fprintf(stderr, "<storage_directory> inesistente o non e' una directory.\n");
        return EXIT_FAILURE;
    }
    strncpy(store.storage_directory, argv[3], strlen(argv[3]));

    if (create_listening_socket(store.storage_port, BACKLOG_COORDINATOR) < 0) {
        fprintf(stderr, "Errore nella creazione del socket di ascolto.\n");
        return EXIT_FAILURE;
    }

    printf("Storage in ascolto sulla porta %d\nDirectory %s", store.storage_port, store.storage_directory);


    // Registrazione dello Storage
    int fd = -1;
    if ((fd = create_connected_socket(store.coordinator_port)) < 0) {
        fprintf(stderr, "Errore di connessione al Coordinator\n");
        return EXIT_FAILURE;
    }
    



    return 0;
}