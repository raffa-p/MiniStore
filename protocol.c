#include "protocol.h"
#include "coordinator.c"

#include <stdlib.h>
#include <stdio.h>
#include <sys/stat.h>
#include <string.h>

int port_validation(const char *port_str, uint16_t *port_number) {
    if (port_str == NULL || port_str[0] == '\0') {
        perror("Port string is NULL\n");
        return -1;
    }

    if (port_str[0] == ' ' || strstr(port_str, "  ")) {
        perror("Port string is NOT valid\n");
        return -1;
    }

    unsigned long val = 0;

    for (size_t i = 0; port_str[i] != '\0'; i++) {
        if (port_str[i] < '0' || port_str[i] > '9') {
            fprintf(stderr, "Port string contains non-digit characters\n");
            return -1;
        }
        val = val * 10 + (unsigned long)(port_str[i] - '0');
        if (val > MAX_PORT_NUMBER) {
            fprintf(stderr, "Port number out of valid range (1-65535)\n");
            return -1;
        }
    }

    if (val == 0) {
        fprintf(stderr, "Port number out of valid range (1-65535)\n");
        return -1;
    }

    if (port_number != NULL) *port_number = (uint16_t)val;
    return 0;
}

int validate_storage_dir(const char *storage_dir) {
    
    if (storage_dir == NULL || storage_dir[0] == '\0' || strlen(storage_dir) >= MAX_DIRNAME_LENGTH) {
        fprintf(stderr, "<storage_directory> non valida");
        return -1;
    }

    struct stat st;
    if (stat(storage_dir, &st) != 0) {
        perror("<storage_directory> non valida");
        return -1;
    }

    if(!S_ISDIR(st.st_mode)) {
        fprintf(stderr, "'%s' non e' una directory\n", storage_dir);
        return -1;
    }

    return 0;
}


int storage_removal (int storage_id) {
    if (storage_id > index_storages) return -1;

    Storage *previous = storages_list;
    for (Storage *current = storages_list; current->next != NULL; current = current->next) {

        if (current->id == storage_id) {
            previous->next = current->next;
            free(current);
            
            return 0;
        }
        previous = current;
    }
    return -1;
}


int validate_remote_name (const char *remote_name) {
    if (remote_name == NULL || remote_name[0] == '\0') return -1;
    if (strcmp(remote_name, ".") == 0) return -1; // controllo che remote_name non sia "."
    
    char prec = ' ';
    int i = -1;
    for (i = 0; remote_name[i] != '\0'; i++) {
        if (i >= (MAX_FILENAME_LENGTH - 1)) return -1; // controllo la lunghezza

        char c = remote_name[i];
        int valid = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-';
        if (!valid) return -1; // controllo la regex

        if (c == '.' && c == prec) return -1; // controllo la presenza di ".."
        prec = c;
    }

    if (i >= 5 && strcmp(remote_name + i - 5, ".part") == 0) return -1; // controllo che non termini con ".part" 

    return 0;
}


size_t validate_file_size (const char *size_str) {
    if (size_str == NULL || size_str[0] == '\0') return -1;

    for (size_t i = 0; size_str[i] != '\0'; i++) {
        unsigned char c = (unsigned char)size_str[i];
        if (c < '0' || c > '9') return -1;
    }

    errno = 0;
    char *end = NULL;
    unsigned long long val = strtoull(size_str, &end, 10);
    if (errno == ERANGE || end == size_str || end != '\0') return -1;

    if (val > MAX_FILE_SIZE) return -1;

    return val;
}