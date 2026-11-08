#ifndef SERVER_H
#define SERVER_H

#define UP 1
#define DOWN 0
#define IP_SIZE 32
#define PORT_SIZE 5

typedef struct ipport{
    char ip[32];
    char port[8];
} ipport;

typedef struct server_info {
    ipport addr;                 // server ip address and port
    int sockfd;                  // socket file descriptor
    int id;                      // server id
    int active_connections;      // how many connections are currently active 
    int status;                  // 0 = down, 1 = up
} server_info;

typedef struct cluster_data {
    int max_servers;             // max amount of servers permitted
    int active_servers;          // amount of active servers
    int total_connections;       // total amount of connections
    struct server_info* servers; // actual individual server data
} cluster_data;

#endif // SERVER_H