#include "storage.h"
#include "net_utils.h"
#include "protocol.h"
#include <errno.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <string.h>
#include <stdlib.h>
#include <fcntl.h>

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
    conn->transfer = INACTIVE;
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
        conns[index].role = CLIENT; 
        conns[index].status = OPEN; 
        conns[index].transfer = INACTIVE;
    }
}

void handle_read(Connection *conn) {
    if (conn == NULL) return;

    while (conn->fd >= 0 && conn->out_len == 0 &&
           conn->status != CLOSING && (conn->transfer == INACTIVE || conn->transfer == UPLOADING)) {

        if (conn->transfer == UPLOADING) { // UPLOADING gia' avviato
            handle_upload(conn);
            return;
        }

        // controlla prima se c'e' gia' una riga completa in in_buf
        char *end_string = memchr(conn->in_buf, '\n', conn->in_len);
        if (end_string != NULL) {
            size_t line_len = (size_t)(end_string - conn->in_buf);

            if (memchr(conn->in_buf, '\r', line_len) != NULL ||
                memchr(conn->in_buf, '\0', line_len) != NULL) {
                conn->in_len = 0;
                if (conn->role == CLIENT) {
                    conn->status = CLOSING;
                    send_control_response(conn, ERR_BAD_REQUEST);
                } else {
                    close_connection(conn);
                }
                return;
            }

            // copia la riga in un buffer locale prima del memmove()
            char line[MAX_LINE_LENGTH + 1];
            memcpy(line, conn->in_buf, line_len);
            line[line_len] = '\0';

            if (line_len == 0 ||
                line[0] == ' ' ||
                line[line_len - 1] == ' ' ||
                strstr(line, "  ") != NULL) {
                conn->in_len = 0;
                if (conn->role == CLIENT) {
                    conn->status = CLOSING;
                    send_control_response(conn, ERR_BAD_REQUEST);
                } else {
                    close_connection(conn);
                }
                return;
            }

            
            size_t consumed = line_len + 1;
            size_t remaining = conn->in_len - consumed;
            if (remaining > 0) {
                memmove(conn->in_buf, conn->in_buf + consumed, remaining);
            }
            conn->in_len = remaining;

            if (conn->role == COORDINATOR) {
                // handle_coordinator_msg(conn, line);
            } else if (conn->role == CLIENT) {
                handle_client_command(conn, line);
            } else {
                conn->in_len = 0;
                conn->status = CLOSING;
                send_control_response(conn, ERR_BAD_REQUEST);
                return;
            }

            continue;
        }

        // Nessun '\n' presente: se il buffer e' pieno, la riga supera MAX_LINE_LENGTH
        if (conn->in_len >= MAX_LINE_LENGTH) {
            conn->in_len = 0;
            if (conn->role == CLIENT) {
                conn->status = CLOSING;
                send_control_response(conn, ERR_BAD_REQUEST);
            } else {
                close_connection(conn);
            }
            return;
        }

        // Accumula nuovi byte dal socket
        size_t remaining_space = MAX_LINE_LENGTH - conn->in_len;
        ssize_t bytes_received = recv(conn->fd, conn->in_buf + conn->in_len, remaining_space, 0);

        if (bytes_received > 0) {
            conn->in_len += (size_t)bytes_received;
        } else if (bytes_received == 0) {
            close_connection(conn);
            return;
        } else if (errno == EINTR) {
            continue;
        } else if (errno == EAGAIN || errno == EWOULDBLOCK) {
            return;
        } else {
            close_connection(conn);
            return;
        }
    }
}


void handle_client_command (Connection *conn, char line[]) {
    if (conn == NULL || conn->fd < 0 || conn->role != CLIENT || conn->status != OPEN) return;

    if (strncmp(line, UPLOAD_MSG, (size_t)strlen(UPLOAD_MSG)) == 0 && line[strlen(UPLOAD_MSG)] == ' ') { // ricevuto UPLOAD ...
        // controllo il numero di parametri
        char *remote_name = line + strlen(UPLOAD_MSG) + 1;

        char *temp = strchr(remote_name, ' ');
        if (temp == NULL || temp == remote_name) {
            conn->status = CLOSING;
            send_control_response(conn, ERR_BAD_REQUEST);
            return;
        }

        temp = '\0';

        char *size_str = temp + 1;
        if (validate_remote_name(remote_name) < 0) {
            conn->status = CLOSING;
            send_control_response(conn, ERR_INVALID_NAME);
            return;
        }
        strcpy(conn->file->remote_name, remote_name);

        if ((conn->file->file_size = validate_file_size(size_str)) < 0) {
            conn->status = CLOSING;
            send_control_response(conn, ERR_INVALID_SIZE);
            return;
        }

        // apertura file <remote_name>.part






        conn->status = OPEN;
        conn->transfer = UPLOADING;
        send_control_response(conn, READY_MSG);
        return;
    }
}