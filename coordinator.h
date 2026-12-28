#ifndef COORDINATOR_H
#define COORDINATOR_H
#include "protocol.h"

/* Struttura per i dati di una connesione */
typedef enum {
    UNKNOWN = 0,
    STORAGE,
    CLIENT
} Connection_role;

typedef enum {
    UNKNOWN = 0,
    OPEN,
    CLOSED,
    CLOSING
} Connection_status;

typedef enum {
    INACTIVE = 0,
    ACTIVE
} List_manager;

typedef struct {
    int fd;
    char in_buf[MAX_LINE_LENGTH + 1];
    size_t in_len;
    char out_buf[MAX_LINE_LENGTH + 1];
    size_t out_len;
    size_t out_sent;
    Connection_role role;
    Connection_status status;
    List_manager status_list_command;
    File *next_file;
} Connection;

/* Struttura per rappresentare uno storage registrato */
typedef struct {
    Storage_status status; // Puo' assumere i valori STORAGE_STATUS_ACTIVE o STORAGE_STATUS_INACTIVE
    int id;
    uint16_t port;
    struct Storage *next;
} Storage;

/* Struttura per rappresentare un file */
typedef struct {
    char remote_name[MAX_FILENAME_LENGTH];
    size_t file_size;
    Storage *storage;
    struct File *next;
} File;

/**
 * Chiude una connessione aperta dal Coordinator.
 * Utilizzata per inizializzare Connection connections all'avvio del Coordinator.
 */
void close_connection (Connection *conns);
/**
 * Prepara l'invio di una risposta ad un messaggio di controllo
 */
void send_control_response(Connection *conn, const char* message, const char* arguments[]);
/**
 * Gestisce una nuova connessione.
 * Accetta la connessione e inizializza le strutture dati necessarie per gestirla.
 */
void accept_pending_connection (int listen_fd, Connection conns[MAX_CONNECTIONS]);
/**
 * Gestisce la lettura da una connessione
 */
void handle_read (Connection *conn);
/**
 * Gestisce la scrittura su una connessione
 */
void handle_write (Connection *conn);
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
 * Ritorna -1 in caso di errore, ID dello Storage altrimenti
 */
int register_storage(Connection* conn, uint16_t storage_port);

static File *find_file(const char *remote_name);

#endif