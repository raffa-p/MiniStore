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



/* Struttura per rappresentare uno storage registrato */
typedef struct {
    Storage_status status; // Puo' assumere i valori STORAGE_STATUS_ACTIVE o STORAGE_STATUS_INACTIVE
    int id;
    uint16_t port;
} Storage;

static Storage *storages_list = NULL; // Lista di Storage registrati
static int num_storages = 0;   // Numero di Storage registrati

/* Indice dei file memorizzati */
typedef struct {
    char remote_name[MAX_FILENAME_LENGTH];
    size_t file_size;
    int storage_id; // ID dello Storage che contiene il file
} File_index;

static File_index *file_index = NULL;
static int num_files = 0;





int main(int argc, char *argv[]) {
    signal(SIGPIPE, SIG_IGN);
    
    Connection connections_list[MAX_CONNECTIONS];
    for (int i = 0; i < MAX_CONNECTIONS; i++) {
        connections_list[i].fd = -1;
        close_connection(&connections_list[i]);
    }

    fd_set storage_fds, client_fds;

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

    printf("Coordinator in ascolto sulla porta %d\n", coordinator_port);

    FD_ZERO(&storage_fds);
    FD_ZERO(&client_fds);

    


    return 0;
}