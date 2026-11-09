#include <stdio.h>
#include <stdlib.h>
#include <bits/getopt_core.h>
#include <unistd.h>
#include <string.h>

#include "lbUtils.h"
#include "../sharedLibs/utils.h"
#include "../sharedLibs/table.h"

extern server_info round_robin (int *current, int n_servers);
extern server_info least_connections (int *current, int n_servers);
extern char *optarg;

int read_cli_input(int argc, char **argv, server_info (**policy)(int *, int), int *n_servers, char **port) {
    int option;

    while ((option = getopt(argc, argv, "a:s:p:")) != -1) {

        if (optarg == NULL)
            return FATAL_ERROR;

        switch (option) {
            case 'a':
                if (optarg[0] == 'r') {
                    *policy = round_robin;
                    printf("round robin\n");
                } else if (optarg[0] == 'l') {
                    *policy = least_connections;
                    printf("least connection\n");
                } else {
                    fprintf(stderr, "Usage: %s [-a] <r | l> [-s] <n_servers> [-p] <port>\n", argv[0]);
                    exit(1);
                }
                break;
            case 's':
                *n_servers = atoi(optarg);
                break;
            case 'p':
                *port = optarg;
                break;
            default:
                fprintf(stderr, "Usage: %s [-a] <r | l> [-s] <n_servers> [-p] <port>\n", argv[0]);
                exit(1);
        }
    }

    if (*policy == NULL || *port == NULL || *n_servers <= 0) {
        fprintf(stderr, "Usage: %s [-a] <r | l> [-s] <n_servers> [-p] <port>\n", argv[0]);
        return FATAL_ERROR;
    }

    return OK;
}
