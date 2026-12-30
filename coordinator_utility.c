#include "coordinator.h"
#include "protocol.h"
#include "net_utils.h"
#include <errno.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <string.h>
#include <limits.h>
#include <stdlib.h>

static void free_storages_list (void) {
    Storage *current = storages_list;
    Storage *next = NULL;
    while (current != NULL) {
        next = current->next;
        free(current);
        current = next;
    }
    storages_list = NULL;
    index_storages = 0;
}

static void free_files_list (void) {
    File *current = storages_list;
    File *next = NULL;
    while (current != NULL) {
        next = current->next;
        free(current);
        current = next;
    }
    files_list = NULL;
    num_files = 0;
}

void close_connection(Connection *conn) {
    if (conn == NULL) return;
    if(conn->fd >= 0) {
        close(conn->fd);
    }
    conn->fd = -1;
    conn->in_len = 0;
    conn->out_len = 0;
    conn->out_sent = 0;
    conn->role = UNKNOWN;
    conn->status = CLOSED;
    conn->status_list_command = INACTIVE;
    conn->next_file = NULL;
}

static File *find_file(const char *remote_name) {
    if (remote_name == NULL) return NULL;
    for (File *current = files_list; current != NULL; current = current->next) {
        if (strcmp(current->remote_name, remote_name) == 0) return current;
    }
    return NULL;
}

int remove_file (File *target) {
    if (target == NULL || files_list == NULL) return -1;
    File *prec = NULL;

    for (File *current = files_list; current != NULL; current = current->next) {
        if (current == target) {
            if (prec == NULL) files_list = current->next;
            else prec->next = current->next;
            free(current);
            if (num_files > 0) num_files--;
            return 0;
        }
        prec = current;
    }
    return -1;
}

void send_control_response(Connection *conn, const char* message) {
    if (conn == NULL || message == NULL || conn->fd < 0 || conn->status == CLOSED) return;

    int length = snprintf(conn->out_buf, sizeof(conn->out_buf), "%s", message);
    if (length < 0 || (size_t)length >= sizeof(conn->out_buf)) {
        close_connection(conn);
        return;
    }

    conn->out_len = (size_t)length;
    conn->out_sent = 0;
}

static int prepare_line_list(Connection *conn) {
    if (conn == NULL || conn->fd < 0 || conn->role != CLIENT || conn->status == CLOSED) return -1;

    if (conn->status_list_command == ACTIVE) {
        while (conn->next_file != NULL) {
            File *target = conn->next_file;
            conn->next_file = target->next;

            if (target->storage == NULL || target->storage->status == STORAGE_STATUS_INACTIVE) continue;

            char line[MAX_LINE_LENGTH + 1];
            int written = snprintf(line, sizeof(line), "%s %zu %d\n", target->remote_name, target->file_size, target->storage->id);
            if (written < 0 || (size_t)written >= sizeof(line)) {
                conn->status = CLOSING;
                conn->status_list_command = INACTIVE;
                conn->next_file = NULL;
                send_control_response(conn, ERR_INTERNAL_COORDINATOR);
                return -1;
            }

            conn->status = OPEN;
            if (target->next == NULL) conn->status_list_command = ENDING;
            send_control_response(conn, line);
            return 0;
        }

        conn->status_list_command = ENDING;
    }

    if (conn->status_list_command == ENDING) {
        conn->status_list_command = INACTIVE;
        conn->status = CLOSING;
        conn->next_file = NULL;
        send_control_response(conn, "END\n");
    }

    return 0;
}

int register_storage(Connection* conn, uint16_t storage_port) {
    if (conn == NULL || conn->fd < 0 || conn->status == CLOSED) return -1;

    // controllo che la porta non sia gia' in uso
    for (Storage *current = storages_list; current != NULL; current = current->next) {
        if (current->port == storage_port && current->status == STORAGE_STATUS_ACTIVE) return -1;
    }

    // controlla che non si verifichi overflow
    if (index_storages == INT_MAX) return -1;
    
    Storage *new_storage = malloc(sizeof(*new_storage));
    if (new_storage == NULL) return -1;

    index_storages++;
    new_storage->id = index_storages;
    new_storage->port = storage_port;
    new_storage->status = STORAGE_STATUS_ACTIVE;
    new_storage->next = storages_list; // inserimento in testa alla lista
    storages_list = new_storage;

    return new_storage->id;

}


int recognize_connection(Connection *conn) {
    if (conn == NULL || conn->fd < 0 || conn->status == CLOSED) return -1;

    if (strncmp(conn->in_buf, REGISTER_MSG, (size_t)strlen(REGISTER_MSG)) == 0) { // connessione iniziata da uno Storage
        char *port = conn->in_buf + strlen(REGISTER_MSG);
        uint16_t storage_port = 0;
        if (port_validation(port, &storage_port) == -1) {
            conn->status = CLOSING;
            send_control_response(conn, ERR_INVALID_PORT);
            return -1;
        }

        int id = register_storage(conn, storage_port);
        if (id < 0) {
            conn->status = CLOSING;
            send_control_response(conn, ERR_INVALID_STORAGE_ID);
            return -1;
        }

        conn->role = STORAGE;

        send_control_response(conn, REGISTERED_MSG);
        printf("Storage registrato. [ID] -> %d, [PORTA] -> %u\n", id, storage_port);
        return 0;
    }


    // CONNESIONE CON CLIENT

    // PUT
    if (strncmp(conn->in_buf, PUT_MSG, (size_t)strlen(PUT_MSG)) == 0) {
        char *remote_name = conn->in_buf + strlen(PUT_MSG);
        char *first_space = strchr(remote_name, ' ');
        if (first_space == NULL || first_space == remote_name) {
            conn->status = CLOSING;
            send_control_response(conn, ERR_BAD_REQUEST);
            return -1;
        }

        *first_space = '\0'; // serve a separare remote_name da file_size

        char * size_str = first_space + 1;
        if (*size_str == '\0' || strchr(size_str, ' ') != NULL) {
            conn->status = CLOSING;
            send_control_response(conn, ERR_BAD_REQUEST);
            return -1;
        }

        size_t file_size = 0;
        if (validate_remote_name(remote_name) < 0 ) { // controlla che il nome del file sia corretto
            conn->status = CLOSING;
            send_control_response(conn, ERR_INVALID_NAME);
            return -1;
        }

        if (parse_file_size(size_str, &file_size) < 0) { // controlla che file_size sia un intero valido
            conn->status = CLOSING;
            send_control_response(conn, ERR_INVALID_SIZE);
            return -1;
        }

        Storage *target = select_storage(); 
        if (target == NULL) { // Nessuno storage attivo
            conn->status = CLOSING;
            send_control_response(conn, ERR_NO_STORAGE);    
            return -1;
        }

        conn->role = CLIENT;
        conn->status = CLOSING;
        char response[MAX_LINE_LENGTH + 1];
        int written = snprintf(response, sizeof(response), "%s %d %s %u\n",
                               STORE_MSG, target->id, ADDRESS_IP, target->port);
        if (written < 0 || (size_t)written >= sizeof(response)) {
            conn->status = CLOSING;
            send_control_response(conn, ERR_INTERNAL_COORDINATOR);
            return -1;
        }

        conn->role = CLIENT;
        conn->status = CLOSING;
        send_control_response(conn, response);
        printf("STORE [storage_id] -> %d, [INDIRIZZO_IP] -> %s, [storage_port] -> %u\n",
               target->id, ADDRESS_IP, target->port);
        return 0;
    }

    // GET
    if (strncmp(conn->in_buf, GET_MSG, (size_t)strlen(GET_MSG)) == 0) {
        char *remote_name = conn->in_buf + strlen(GET_MSG);
        if (*remote_name == '\0' || strchr(remote_name, ' ') != NULL) { // controlla che ci siano solo 2 campi
            conn->status = CLOSING;
            send_control_response(conn, ERR_BAD_REQUEST);
            return -1;
        }

        if (validate_remote_name(remote_name) < 0 ) { // controlla che il nome del file sia corretto
            conn->status = CLOSING;
            send_control_response(conn, ERR_INVALID_NAME);
            return -1;
        }

        File *target = find_file(remote_name); // cerca il file nell'indice
        if (target == NULL || target->storage == NULL || target->storage->status == STORAGE_STATUS_INACTIVE) { // controlla se il file esiste e se lo Storage associato e' ancora attivo
            conn->status = CLOSING;
            send_control_response(conn, ERR_NOT_FOUND);
            return -1;
        }

        char response[MAX_LINE_LENGTH + 1];
        int written = snprintf(response, sizeof(response), "%s %d %s %u %zu\n",
                               FOUND_MSG, target->storage->id, ADDRESS_IP, target->storage->port, target->file_size);
        if (written < 0 || (size_t)written >= sizeof(response)) {
            conn->status = CLOSING;
            send_control_response(conn, ERR_INTERNAL_COORDINATOR);
            return -1;
        }

        conn->role = CLIENT;
        conn->status = CLOSING;
        send_control_response(conn, response);
        printf("FOUND [storage_id] -> %d, [INDIRIZZO_IP] -> %s, [storage_port] -> %u, [file_size] -> %zu\n",
               target->storage->id, ADDRESS_IP, target->storage->port, target->file_size);
        return 0;
    }


    // LIST
    if (strcmp(conn->in_buf, LIST_MSG) == 0) {
        if (strchr(conn->in_buf, ' ') != NULL) { // controlla che ci sia solo 1 campo
            conn->status = CLOSING;
            send_control_response(conn, ERR_BAD_REQUEST);
            return -1;
        }

        conn->role = CLIENT;
        
        if (num_files == 0) {
            conn->status_list_command = INACTIVE;
            conn->next_file = NULL;
            conn->status = CLOSING;
            send_control_response(conn, "FILES 0\n");
            return 0;
        }
        char header[MAX_LINE_LENGTH + 1];
        int written = snprintf(header, sizeof(header), "FILES %d\n", num_files);
        if (written < 0 || (size_t)written >= sizeof(header)) {
            conn->status = CLOSING;
            send_control_response(conn, ERR_INTERNAL_COORDINATOR);
            return -1;
        }

        conn->status = OPEN;
        conn->status_list_command = ACTIVE;
        conn->next_file = files_list;
        send_control_response(conn, header);
        return 0;
    }

    conn->status = CLOSING;
    send_control_response(conn, ERR_BAD_REQUEST);
    return -1;
}

void accept_pending_connection (int listen_fd, Connection conns[MAX_CONNECTIONS]) {
    while (1) {
        int temp_fd = accept(listen_fd, NULL, NULL);
        if (temp_fd < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) break;
            if (errno == EINTR) continue;

            perror("accept failed");
            break;
        }

        if(temp_fd >= FD_SETSIZE || set_nonblocking(temp_fd) < 0) {
            close(temp_fd);
            continue;
        }

        int index = -1;
        for(int i = 0; i < MAX_CONNECTIONS; i++) {
            if (conns[i].fd < 0) {
                index = i;
                break;
            }
        }
        if (index < 0) {
            fprintf(stderr, "Limite di connessioni raggiunto\n");
            close(temp_fd);
            continue;
        }

        conns[index].fd = temp_fd;
        conns[index].in_len = 0;
        conns[index].out_len = 0;
        conns[index].out_sent = 0;
        conns[index].role = UNKNOWN; 
        conns[index].status = OPEN; 
        conns[index].status_list_command = INACTIVE;
        conns[index].next_file = NULL;
    }
}


void handle_read (Connection *conn) {
    if (conn == NULL) return;

    while (conn->fd >= 0 && conn->out_len == 0 && conn->status != CLOSING) { // controlla che la connessione sia aperta e che il buffer di invio sia vuoto (risposta non pronta)
        size_t remaining_space = MAX_LINE_LENGTH - conn->in_len;
        ssize_t bytes_received = recv(conn->fd, conn->in_buf + conn->in_len, remaining_space, 0); // conn->in_buf + conn->in_len permette di scrivere i bytes ricevuti in coda a quelli gia' nel buffer
        
        if (bytes_received > 0) {
            conn->in_len += bytes_received;

            // controllo se il messaggio e' malformato
            if (conn->in_buf[0] == ' ' || strstr(conn->in_buf, "  ")) {
                conn->status = CLOSING;
                send_control_response(conn, ERR_BAD_REQUEST);
                return;
            }
            char* end_string = memchr(conn->in_buf, '\n' , conn->in_len); // controllo se ho ricevuto il carattere '\n'. Controlla tutta la stringa
            if (end_string != NULL) {
                size_t line_len = (size_t)(end_string - conn->in_buf);
                if (
                    memchr(conn->in_buf, '\r', line_len) != NULL ||
                    memchr(conn->in_buf, '\0', line_len) != NULL
                ) {
                    conn->status = CLOSING;
                    send_control_response(conn, ERR_BAD_REQUEST);
                    conn->in_len = 0;
                    return;
                }

                *end_string = '\0';
                
                if (line_len == 0 ||
                    conn->in_buf[0] == ' ' ||
                    conn->in_buf[line_len - 1] == ' ' ||
                    strstr(conn->in_buf, "  ") != NULL) {
                    conn->status = CLOSING;
                    send_control_response(conn, ERR_BAD_REQUEST);
                    conn->in_len = 0;
                    return;
                }

                if (conn->role == UNKNOWN) {
                    if (recognize_connection(conn) < 0) return;
                } else if (conn->role == STORAGE) {
                    // predisposto per eventuali messaggi successivi da uno Storage (es. conferma STORED)
                } else {
                    conn->status = CLOSING;
                    send_control_response(conn, ERR_BAD_REQUEST);
                    conn->in_len = 0;
                    return;
                }

                if (conn->fd < 0) return;

                // Rimuove la riga appena consumata e conserva eventuali byte gia' arrivati della riga successiva
                size_t consumed = line_len + 1;
                size_t remaining = conn->in_len - consumed;
                if (remaining > 0) {
                    memmove(conn->in_buf, conn->in_buf + consumed, remaining);
                }
                conn->in_len = remaining;
                return;
            }

            // Se il buffer e' pieno senza '\n', la riga supera MAX_LINE_LENGTH
            if (conn->in_len == MAX_LINE_LENGTH) {
                conn->status = CLOSING;
                send_control_response(conn, ERR_BAD_REQUEST);
                conn->in_len = 0;
                return;
            }
        } else if (bytes_received == 0) {
            close_connection(conn);
            return;
        } else if (errno == EINTR) {
            continue;
        } else if (errno == EAGAIN || errno == EWOULDBLOCK) {
            return;   // Nessun altro dato pronto sul socket non bloccante
        } else {
            close_connection(conn);
            return;
        }
    }
}

void handle_write (Connection *conn) {
    if (conn == NULL || conn->fd < 0) return;

    while (conn->fd >= 0 && conn->out_sent < conn->out_len) {
        ssize_t bytes_sent = send(conn->fd, conn->out_buf + conn->out_sent, conn->out_len - conn->out_sent, 0);

        if (bytes_sent > 0) conn->out_sent += (size_t)bytes_sent;
        else if (bytes_sent < 0 && errno == EINTR) continue; // errore interno
        else if (bytes_sent < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) return;
        else {
            close_connection(conn);
            return;
        }
    }

    if (conn->fd < 0) return;

    conn->out_len = 0;
    conn->out_sent = 0;
    if (conn->status_list_command != INACTIVE) {
        prepare_line_list(conn);
        return;
    }
    if (conn->status == CLOSING) close_connection(conn);
}