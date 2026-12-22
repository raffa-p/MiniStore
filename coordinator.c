#include "protocol.h"
#include "net_utils.h"

#include <arpa/inet.h>
#include <errno.h>
#include <inttypes.h>
#include <signal.h>
#include <stdio.h>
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


int main(int argc, char *argv[]) {

    

    



    return 0;
}