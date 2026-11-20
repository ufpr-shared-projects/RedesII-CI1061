#ifndef TABLE_H
#define TABLE_H

#include <stdio.h>

#include "table.h"

#define TABLE_NAME "server_table.txt"
#define IP_SIZE 32
#define PORT_SIZE 5

#define DOWN 0
#define UP 1


typedef struct ipport {
    char ip[IP_SIZE];
    unsigned int port;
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
    server_info *servers;        // actual individual server data
} cluster_data;

int lock_table(FILE** table_out);

int close_table(FILE* table);

int read_table(FILE** table_out, cluster_data* mod_table);

int write_table(FILE* table, cluster_data* mod_table);

int init_table_buffer(cluster_data* table, int max_servers);


#endif //TABLE_H

