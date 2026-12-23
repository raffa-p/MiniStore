#include "protocol.h"

#include <stdlib.h>
#include <stdio.h>
#include <sys/stat.h>
#include <string.h>

int port_validation(const char *port_str, uint16_t *port_number) {
    if (port_str == NULL || port_str[0] == '\0') {
        perror("Port string is NULL");
        return -1;
    }

    for (size_t i = 0; port_str[i] != '\0'; i++) {
        if (port_str[i] < '0' || port_str[i] > '9') {
            fprintf(stderr, "Port string contains non-digit characters\n");
            return -1;
        }
    }

    int temp = (uint16_t)atoi(port_str);
    if (temp < 1 || temp > MAX_PORT_NUMBER) {
        fprintf(stderr, "Port number out of valid range (1-65535)\n");
        return -1;
    }

    *port_number = (uint16_t)temp;
    return 0;
}

int validate_storage_dir(const char *storage_dir) {
    
    if (storage_dir == NULL || storage_dir[0] == '\0' || sizeof(storage_dir) > MAX_DIRNAME_LENGTH) {
        fprintf(stderr, "<storage_directory> non valida");
        return -1;
    }

    char *s_dir;
    strncpy(s_dir, storage_dir, strlen(storage_dir));

    struct stat st;
    if (stat(s_dir, &st) != 0) {
        perror("<storage_directory> non valida");
        return -1;
    }

    if(!S_ISDIR(st.st_mode)) {
        fprintf(stderr, "'%s' non e' una directory\n", s_dir);
        return -1;
    }

    return 0;
}