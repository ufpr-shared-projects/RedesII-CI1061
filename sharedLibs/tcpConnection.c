#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netdb.h>

#include "logger.h"
#include "tcpConnection.h"
#include "utils.h"
#include "table.h"

#define TAM_MAX 1024 // Max data buffer size
#define TAM_FILA 5   // Connection queue size

int init_server_res(struct addrinfo **res, char *port) {
    // Initialize hints structure
    struct addrinfo hints;

    memset(&hints, 0, sizeof(hints));

    // Server address parameters: TCP + IPv4
    hints.ai_family   = AF_INET;      // IPv4
    hints.ai_socktype = SOCK_STREAM;  // TCP
    hints.ai_flags    = AI_PASSIVE;   // Listen on all interfaces

    // Resolve address structure
    if (getaddrinfo(NULL, port, &hints, res) != 0) {
        log_msg(ERROR, "getaddrinfo");
        return FATAL_ERROR;
    }

    return OK;
}

int init_server_socket(struct addrinfo *res, int *sockfd) {

    *sockfd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (*sockfd < 0) {
        log_msg(ERROR, "socket");
        freeaddrinfo(res);
        return FATAL_ERROR;
    }

    if (setsockopt(*sockfd, SOL_SOCKET, SO_REUSEADDR, &(int){1}, sizeof(int)) < 0)
        log_msg(ERROR, "setsockopt");

    // Bind socket to the returned local address
    if (bind(*sockfd, res->ai_addr, res->ai_addrlen) < 0) {
        log_msg(ERROR, "bind");
        close(*sockfd);
        freeaddrinfo(res);
        return FATAL_ERROR;
    }

    // Free res structure
    freeaddrinfo(res);

    // Put socket into listening state
    if (listen(*sockfd, TAM_FILA) < 0) {
        log_msg(ERROR, "listen");
        close(*sockfd);
        return FATAL_ERROR;
    }

    return OK;
}

int init_client_res(struct addrinfo **res, char *host, char *port) {
    // Initialize hints structure
    struct addrinfo hints;

    memset(&hints, 0, sizeof(hints));

    // Destination address parameters: TCP + IPv4
    hints.ai_family   = AF_INET;      // IPv4
    hints.ai_socktype = SOCK_STREAM;  // TCP

    // Resolve destination address structure
    if (getaddrinfo(host, port, &hints, res) != 0) {
        log_msg(ERROR, "getaddrinfo");
        return FATAL_ERROR;
    }

    return OK;
}

int init_client_socket(struct addrinfo *res, int *sockfd) {

    *sockfd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (*sockfd < 0) {
        log_msg(ERROR, "socket");
        freeaddrinfo(res);
        return FATAL_ERROR;
    }

    // Connect to the address
    if (connect(*sockfd, res->ai_addr, res->ai_addrlen) < 0) {
        log_msg(ERROR, "connect");
        close(*sockfd);
        freeaddrinfo(res);
        return FATAL_ERROR;
    }

    if (setsockopt(*sockfd, SOL_SOCKET, SO_REUSEADDR, &(int){1}, sizeof(int)) < 0)
        log_msg(ERROR, "setsockopt");

    // Free res structure
    freeaddrinfo(res);

    return OK;
}

int send_msg(int sockfd, const struct msg *m) {
    const char *buffer = (const char *) m;
    size_t msg_len = sizeof(struct msg);
    size_t sent = 0;

    while (sent < msg_len) {
        ssize_t n = send(sockfd, buffer + sent, msg_len - sent, 0);

        if (n <= 0) {
            log_msg(ERROR, "send_msg");
            return FATAL_ERROR;
        }

        sent += (size_t) n;
    }

    return OK;
}

int recv_msg(int sockfd, struct msg *m) {
    char *buffer = (char *) m;
    size_t msg_len = sizeof(struct msg);
    size_t received = 0;

    while (received < msg_len) {
        ssize_t n = recv(sockfd, buffer + received, msg_len - received, 0);

        if (n <= 0) {
            log_msg(ERROR, "recv_msg");
            return FATAL_ERROR;
        }

        received += (size_t) n;
    }

    return OK;
}

int close_connection(int sockfd, int n_servers, server_info server){
    close(sockfd);

    cluster_data cluster;
    FILE *table;

    init_table_buffer(&cluster, n_servers);

    if (read_table(&table, &cluster) != OK) {
        free(cluster.servers);
        return FATAL_ERROR;
    }

    
    

    for(int i = 0; i < n_servers; i++) 
        if(cluster.servers[i].id == server.id) 
            if (cluster.servers[i].active_connections > 0) cluster.servers[i].active_connections--;
            
    
    if (cluster.total_connections > 0) cluster.total_connections--;


    // Write back the updated active connections to the table file
    if (write_table(table, &cluster) != OK)
        log_msg(WARNING, "Failed to persist updated server table");


    free(cluster.servers);

    return OK;
}
