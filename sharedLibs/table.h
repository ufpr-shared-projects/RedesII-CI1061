#ifndef TABLE_H
#define TABLE_H
#include <stdint.h>
#include <stdbool.h>
#include <sys/file.h>

#define TABLE_NAME "server_table.txt"
#define IP_SIZE 32
#define PORT_SIZE 5

#define DEACTIVATE_SERVER 0
#define ACTIVATE_SERVER 1


typedef struct ipport{
    char ip[IP_SIZE];
    char port[PORT_SIZE];
} ipport;

typedef struct server_info {
    ipport addr;                // server ip address and port
    int sockfd;                 // socket file descriptor
    int id;                     // server id
    int active_connections;     // how many connections are currently active 
    int status;                 // 0 = down, 1 = up
} server_info;

typedef struct cluster_data{
    int max_servers;             // max amount of servers permitted
    int active_servers;          // amount of active servers
    int total_connections;       // total amount of connections
    struct server_info* servers; // actual individual server data
} cluster_data;

#include <stdio.h>
#include "utils.h"
#include "table.h"
#include "logger.h"


int exlock_table(FILE** table_out);

int shlock_table(FILE** table_out);

int close_table(FILE* table);

int write_to_file(FILE* table, cluster_data* mod_table);

int read_table(FILE* table, cluster_data* mod_table);

int init_table_buffer(cluster_data* table, int max_servers);

int func_set(int operation, int server_id, cluster_data* table_buf);



#endif //TABLE_H

