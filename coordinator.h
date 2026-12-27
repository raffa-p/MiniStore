#ifndef COORDINATOR_H
#define COORDINATOR_H
#include "protocol.h"

/* Struttura per i dati di una connesione */
typedef enum {
    UNKNOWN = 0,
    STORAGE,
    CLIENT
} Connection_role;

typedef struct {
    int fd;
    char in_buf[MAX_LINE_LENGTH + 1];
    size_t in_len;
    char out_buf[MAX_LINE_LENGTH + 1];
    size_t out_len;
    size_t out_sent;
    Connection_role role;
} Connection;

/**
 * Chiude una connessione aperta dal Coordinator.
 * Utilizzata per inizializzare Connection connections all'avvio del Coordinator.
 */
void close_connection (Connection *conns);
/**
 * Prepara l'invio di una risposta ad un messaggio di controllo
 */
void send_control_response(Connection *conn, const char* message);
void accept_pending_connection (int listen_fd, Connection conns[MAX_CONNECTIONS]);
void handle_read (Connection *conn);
/**
 * Distingue se il mittente e' un Client o uno Storage
 * Restituisce -1 in caso di errore, 0 altrimenti
 */
int recognize_connection(Connection *conn);
/**
 * Registra lo Storage presso il Coordinator
 * Controlla che storage_port non sia gia' assegnata ad un altro Storage
 * Assegna un ID allo storage
 * Imposta conn->role = STORAGE
 */
int register_storage(Connection* conn, uint16_t storage_port);

#endif