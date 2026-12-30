#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stddef.h>
#include <stdint.h>

/* Protocolli Storage */
#define MAX_DIRNAME_LENGTH 512

/* Protocollo per I/O */
#define MAX_LINE_LENGTH 512 /* Una riga di controllo completa non puo' superare i 512 byte, newline incluso */
#define IO_BUFFER_SIZE 4096 /* Dimensione del buffer di I/O, 4 KB */

/* Protocollo per i file */
#define MAX_FILENAME_LENGTH 65 /* Lunghezza massima del nome di un file, 64 caratteri + '\0' */
#define MAX_FILE_SIZE 10485760ULL /* Dimensione massima di un file, 10 MB */

/* Protocolli Coordinator */
#define MAX_PORT_NUMBER 65535 /* Numero massimo di porta utilizzabile dal coordinator */ 
#define BACKLOG_COORDINATOR 64 /* Dimensione della coda di connessioni in attesa del listen socket del Coordinator */
#define MAX_CONNECTIONS 64 /* Numero massimo di connessioni attive contemporaneamente per il Coordinator */
/**
 * Controlla se <port_str> rappresenta un numero di porta valido controllando che non siano presenti caratteri diversi da 0-9.
 * Restituisce 0 se il numero di porta è valido, -1 altrimenti.
 * In caso di esito positivo, il numero di porta viene salvato in <port_number>.
 */
int port_validation(const char *port_str, uint16_t *port_number);

/* Messaggi di errore */
#define ERR_BAD_REQUEST "ERR BAD_REQUEST" /* Comando sconosciuto, numero di campi errato, sintassi non interpretabile */
#define ERR_INVALID_NAME "ERR INVALID_NAME" /* Nome di file (<remote_name>) non valido */
#define ERR_INVALID_SIZE "ERR INVALID_SIZE" /* Dimensione del file non valida o superiore a MAX_FILE_SIZE */
#define ERR_INVALID_PORT "ERR INVALID_PORT" /* Porta non valida o superiore a MAX_PORT_NUMBER */
#define ERR_NO_STORAGE "ERR NO_STORAGE" /* Nessuno storage attivo disponibile per PUT */
#define ERR_FILE_EXISTS "ERR FILE_EXISTS" /* File gia' registrato o gia' presente nello Storage */
#define ERR_NOT_FOUND "ERR NOT_FOUND" /* File non presente o non piu' disponibile nello Storage */
#define ERR_IO "ERR IO" /* Errore locale di apertura, lettura, scrittura o rinomina di un file */
#define ERR_INVALID_STORAGE_ID "ERR INVALID_STORAGE_ID" /* Errore di generazione di uno Storage ID */
#define ERR_INTERNAL_COORDINATOR "ERR INTERNAL COORDINATOR" /* Errore interno al Coordinator */

/* Messaggi di controllo */
#define REGISTER_MSG "REGISTER "
#define REGISTERED_MSG "REGISTERED"
#define STORED_MSG "STORED"
#define ACK "ACK"
#define PUT_MSG "PUT "
#define GET_MSG "GET "
#define LIST_MSG "LIST"
#define STORE_MSG "STORE"
#define FOUND_MSG "FOUND"
#define STORE_MSG "STORE"
#define LIST_RESPONSE "FILES"
#define UPLOAD_MSG "UPLOAD"
#define READY_MSG "READY"

/* Strutture del protocollo */
typedef struct {
    int storage_id;
    char storage_dir[MAX_FILENAME_LENGTH];
    uint16_t storage_port;
} Storage_data;

typedef struct {
    char remote_name[MAX_FILENAME_LENGTH];
    int storage_id;
    char storage_dir[MAX_DIRNAME_LENGTH];
    uint16_t storage_port;
    size_t file_size;
} Storage_file_info;

typedef enum {
    STORAGE_STATUS_ACTIVE,
    STORAGE_STATUS_INACTIVE
} Storage_status;





/*********************************************************************************/
// Protocollo Storage <-> Coordinator
//
// REGISTER
//          Storage -> Coordinator:  REGISTER <storage_port>
//          Coordinator -> Storage:  REGISTERED <storage_id>
//
//
// STORED
//          Storage -> Coordinator:  STORED <remote_name> <file_size>
//          Coordinator -> Storage:  ACK
/*********************************************************************************/

/** 
 * Controlla se <storage_dir> e' un percorso valido di una directory.
 * Restituisce 0 se il percorso è valido, -1 altrimenti.
*/
int validate_storage_dir(const char *storage_dir);


/**
 * Controlla se <storage_id> e' un identificativo valido di uno Storage.
 * Restituisce 0 se l'identificativo è valido, -1 altrimenti.
*/
int validate_storage_id(int storage_id);


/**
 * Invocata dal Coordinator quando viene rilevato EOF o errore sulla connessione persistente di uno Storage.
 * Il Coordinator rimuove lo Storage dall'elenco degli Storage attivi e rimuove dall'indice tutti i file associati a quello Storage.
 * Restituisce 0 se lo Storage è stato rimosso correttamente, -1 altrimenti.
*/
int storage_removal(int storage_id);


/**
 * Invocata dal Coordinator per validare il comando STORED inviato da uno Storage.
 * Restituisce NULL se il comando è valido, altrimenti restituisce ERR_BAD_REQUEST.
 * In caso di errore, il Coordinator interrompe la connessione con lo Storage e invoca storage_removal(storage_id).
 * In caso di esito positivo, il Coordinator invoca complete_stored_procedure(remote_name, file_size, storage_id). 
*/
const char *validate_stored_command(const char *remote_name, size_t file_size, int storage_id);


/**
 * Invocata dal Coordinator in risposta alla validazione con esito positivo del comando STORED inviato da uno Storage.
 * Il Coordinator aggiorna l'indice dei file registrati con il nuovo file.
 * Restituisce 0 se l'aggiornamento dell'indice è avvenuto correttamente, -1 altrimenti.
*/
int complete_stored_procedure(const char *remote_name, size_t file_size, int storage_id);















/*********************************************************************************/
// Protocollo Client <-> Coordinator
//
// PUT
//          Client -> Coordinator:  PUT <remote_name> <file_size>
//          Coordinator -> Client:  STORE <storage_id> 127.0.0.1 <storage_port>
//
//
// GET
//          Client -> Coordinator:  GET <remote_name>
//          Coordinator -> Client:  FOUND <storage_id> 127.0.0.1 <storage_port> <file_size>
//
//
// LIST
//          Client -> Coordinator:  LIST
//          Coordinator -> Client:  FILES <file_count>
//                                  FILE <remote_name_1> <file_size_1> <storage_id_1>
//                                  FILE <remote_name_2> <file_size_2> <storage_id_2>
//                                  ...
//                                  FILE <remote_name_n> <file_size_n> <storage_id_n>
//                                  END
//          {Se <file_count> = 0, il Coordinator invia solo FILES 0 seguito da END}
/*********************************************************************************/

/**
 * Controlla che il remote name rispetti le seguenti regole:
 *          - Composto dai caratteri [A-Za-z0-9._-]+
 *          - Lunghezza massima di 64 caratteri
 *          - Diverso da "."
 *          - Non contiene ' ', "..", '\' e '/' 
 *          - Non termina con ".part"
 * Ritorna -1 in caso di violazione di una o piu' regole, 0 altrimenti
 */
int validate_remote_name(const char *remote_name);
/**
 * Apre una connessione al Coordinator.
 * Restituisce 0 se la connessione è stata aperta correttamente, -1 altrimenti.
 */
int open_connection_to_coordinator(const char *coordinator_ip, uint16_t coordinator_port);


/**
 * Chiude la connessione al Coordinator.
 * Restituisce 0 se la connessione è stata chiusa correttamente, -1 altrimenti.
 */
int close_connection_to_coordinator();


/**
 * PUT <remote_name> <file_size>
 */
int send_put_request(const char *remote_name, size_t file_size);


/**
 * Invocata dal Coordinator per validare il comando PUT inviato da un Client.
 * Controlla il numero dei campi -> ERR BAD_REQUEST
 * Controlla che il <remote_name> sia valido -> ERR INVALID_NAME
 * Controlla che il <file_size> sia valido (>-1 e <MAX_FILE_SIZE>) -> ERR INVALID_SIZE
 * Controlla che <remote_name> non sia gia' presente nell'indice -> ERR FILE_EXISTS
 * Controlla che ci sia almeno uno Storage attivo disponibile per PUT -> ERR NO_STORAGE
 * Restituisce NULL se il comando è valido, altrimenti restituisce uno dei messaggi di errore sopra elencati.
 */
const char *validate_put_request(const char *remote_name, size_t file_size);

/**
 * STORE <storage_id> 127.0.0.1 <storage_port>
 */
Storage_data send_put_response(const char *remote_name, size_t file_size);

/**
 * GET <remote_name>
 */
int send_get_request(const char *remote_name);


/**
 * Invocata dal Coordinator per validare il comando GET inviato da un Client.
 * Controlla il numero dei campi -> ERR BAD_REQUEST
 * Controlla che il <remote_name> sia valido -> ERR INVALID_NAME
 * Controlla che il <remote_name> sia presente nell'indice e che lo Storage associato sia attivo -> ERR FILE_NOT_FOUND
 * Restituisce NULL se il comando è valido, altrimenti restituisce uno dei messaggi di errore sopra elencati.
 */
const char *validate_get_request(const char *remote_name);


/**
 * FOUND <storage_id> 127.0.0.1 <storage_port> <file_size>
 */
Storage_file_info send_get_response(const char *remote_name);


/**
 * LIST
 */
int send_list_request();


/**
 * Restituisce il puntatore alla testa della lista dei file registrati nell'indice del Coordinator.
 * La lista e' ordinata in ordine alfabetico crescente dei nomi dei file.
 * Ogni elemento della lista e' un Storage_file_info.
 */
Storage_file_info *send_list_response();










/*********************************************************************************/
// Protocollo Client <-> Storage
//
// UPLOAD
//          Client -> Storage:  UPLOAD <remote_name> <file_size>
//          Storage -> Client:  READY
//          Client -> Storage:  <esattamente file_size byte di payload>
//          Storage -> Client:  STORED <remote_name> <file_size>
//
//
// DOWNLOAD
//          Client -> Storage:  DOWNLOAD <remote_name>
//          Storage -> Client:  DATA <file_size>
//          Storage -> Client:  <esattamente file_size byte di payload>
/*********************************************************************************/


/**
 * Invocata dallo Storage per verificare che file_size rispetti le seguenti regole:
 *          - 0 < file_size < 10 MB (10 485 760 byte)
 * Ritorna -1 in caso di errore, (size_t)file_size altrimenti.
 */
size_t validate_file_size(const char *size_str);

/**
 * UPLOAD <remote_name> <file_size>
 */
int send_upload_request(const char *remote_name, size_t file_size);


/**
 * Invocata dallo Storage per validare il comando UPLOAD inviato da un Client.
 * Controlla il numero dei campi -> ERR BAD_REQUEST
 * Controlla che il <remote_name> sia valido -> ERR INVALID_NAME
 * Controlla che il <file_size> sia valido (>-1 e <MAX_FILE_SIZE>) -> ERR INVALID_SIZE
 * Controlla che <remote_name> non sia gia' presente nello Storage -> ERR FILE_EXISTS
 * Restituisce READY se il comando è valido, altrimenti restituisce uno dei messaggi di errore sopra elencati e ERR al Client.
 */
const char *validate_upload_request(const char *remote_name, size_t file_size);


/**
 * Invocata dal Client per inviare al Storage il payload del file da caricare.
 * Il Client deve invocare questa funzione solo dopo aver ricevuto READY dallo Storage.
 */
void upload_file(const char *remote_name, size_t file_size);


/**
 * DOWNLOAD <remote_name>
 */
const char *send_download_request(const char *remote_name);


/**
 * Invocata dallo Storage per validare il comando DOWNLOAD inviato da un Client.
 * Controlla il numero dei campi -> ERR BAD_REQUEST
 * Controlla che il <remote_name> sia valido -> ERR INVALID_NAME
 */
const char *validate_download_request(const char *remote_name);


/**
 * Invocata dallo Storage per inviare al Client la dimensione del payload e il payload stesso con i dati del file da scaricare.
 * Lo Storage deve invocare questa funzione solo dopo aver ricevuto il comando DOWNLOAD valido dal Client.
 */
int download_file(const char *remote_name, size_t file_size);

#endif