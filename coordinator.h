#include "protocol.h"
#include <stdbool.h>

/* Struttura per i dati di una connesione */
typedef struct {
    int fd;
    char in_buf[MAX_LINE_LENGTH + 1];
    size_t in_len;
    char out_buf[MAX_LINE_LENGTH + 1];
    size_t out_len;
    size_t out_sent;
    bool persistent; // serve a descriminare tra connessioni verso Storage (persistent = true) e verso Client (persistent = false)
} Connection;

/**
 * Chiude una connessione aperta dal Coordinator.
 * Utilizzata per inizializzare Connection connections all'avvio del Coordinator.
 */
static void close_connection(Connection *conns);
static void accept_pending_connection (int listen_fd, Connection conns[MAX_CONNECTIONS]);