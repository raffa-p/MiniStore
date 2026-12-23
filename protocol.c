#include "protocol.h"

#include <stdlib.h>
#include <stdio.h>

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