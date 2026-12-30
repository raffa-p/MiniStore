#ifndef NET_UTILS_H
#define NET_UTILS_H

#include <stdint.h>

#define ADDRESS_IP "127.0.0.1"

/* Struttura per i dati di una connesione */
typedef enum {
    UNKNOWN = 0,
    STORAGE,
    CLIENT,
    COORDINATOR
} Connection_role;

typedef enum {
    UNKNOWN = 0,
    OPEN,
    CLOSED,
    CLOSING
} Connection_status;

/**
 * Imposta il socket fd in modalità non bloccante.
 * Restituisce 0 se l'operazione è stata eseguita correttamente, -1 altrimenti.
 */
int set_nonblocking(int fd);
/**
 * Crea un listen socket con:
 *      - sin_family = AF_INET -> socket IPv4
 *      - sin_port = port -> numero di porta (TCP, in network byte order)
 *      - sin_addr = ADDRESS_IP -> indirizzo IPv4 di ascolto (convertito in binario da inet_pton())
 *      - backlog = backlog -> dimensione della coda di connessioni in attesa
 * Imposta l'opzione SO_REUSEADDR per consentire il riutilizzo dell'indirizzo.
 * Restituisce il descrittore del socket se l'operazione è stata eseguita correttamente, -1 altrimenti.
 */
int create_listening_socket(uint16_t port, int backlog);


/**
 * Crea un socket con:
 *      - sin_family = AF_INET -> socket IPv4
 *      - sin_port = port -> numero di porta (TCP, in network byte order)
 *      - sin_addr = ADDRESS_IP -> indirizzo IPv4 (convertito in binario da inet_pton())
 * Se la creazione del socket avviene con successo, tenta la connessione a [ADDRESS_IP, port]
 * Restituisce il descrittore del socket se l'operazione è stata eseguita correttamente, -1 altrimenti.
 */
int create_connected_socket(uint16_t dest_port);

#endif