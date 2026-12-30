#ifndef STORAGE_H
#define STORAGE_H
#include "net_utils.h"
#include "protocol.h"

/* Struttura per tenere traccia di operazioni di DOWNLOAD/UPLOAD */
typedef enum {
    INACTIVE = 0,
    DOWNLOADING,
    UPLOADING
} Transfer_phase;

/* Struttura per gestire UPLOAD/DOWNLOAD di un file */
typedef struct {
    int fd;
    size_t bytes_remaining;
    size_t file_size;
    char remote_name[MAX_FILENAME_LENGTH];
} File_transfer;

/* Struttura per gestire di parametri di una connessione */
typedef struct {
    int fd;
    char in_buf[MAX_LINE_LENGTH + 1];
    size_t in_len;
    char out_buf[MAX_LINE_LENGTH + 1];
    size_t out_len;
    size_t out_sent;
    Connection_role role;
    Connection_status status;
    Transfer_phase transfer;
    File_transfer *file;
} Connection;


/**
 * Chiude una connessione.
 * Utilizzata (anche) per inizializzare Connection connections all'avvio.
 */
void close_connection (Connection *conns);
/**
 * Prepara l'invio di una risposta ad un messaggio di controllo.
 */
void send_control_response(Connection *conn, const char* message);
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
 * Gestisce l'UPLOAD di un file.
 * Invocato da handle_read(...) quando conn->transfer == UPLOAD.
 */
void handle_upload(Connection *conn);
/**
 * Interpreta il comando inviato dal Client contenuto in line[].
 * Se il comando e' malformato risponde ERR e chiude la connessione.
 * In caso di comando UPLOAD valido, risponde READY.
 * In caso di comando DOWNLOAD valido, risponde DATA <file_size>.
 */
void handle_client_command(Connection *conn, char line[]);

#endif