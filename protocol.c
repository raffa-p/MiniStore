#include "protocol.h"

#include <stdlib.h>
#include <stdio.h>
#include <sys/stat.h>
#include <string.h>

int port_validation(const char *port_str, uint16_t *port_number) {
    if (port_str == NULL || port_str[0] == '\0' || port_number == NULL) {
        perror("Port string is NULL\n");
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

    *port_number = (uint16_t)val;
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