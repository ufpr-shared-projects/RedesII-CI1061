#ifndef TCPCONNECTION_H
#define TCPCONNECTION_H

#include <netdb.h>
#include "table.h"

#define MSG_BUF_SIZE 128

typedef enum MsgType {
    HEALTH_CHECK,
    WORK_LOAD
} MsgType;

struct msg {
    MsgType type;
    char data[MSG_BUF_SIZE];
};

// Payload of a msg with type WORK_LOAD
struct workload_msg {
    int seconds;
};

// Payload of a msg with type HEALTH_CHECK
struct healthcheck_msg {
    char msg[MSG_BUF_SIZE]; // Just a dummy message the monitoring service sends and receives
};

int init_server_res(struct addrinfo **res, char *port);

int init_server_socket(struct addrinfo *res, int *sockfd);

int init_client_res(struct addrinfo **res, char *host, char *port);

int init_client_socket(struct addrinfo *res, int *sockfd);

int send_msg(int sockfd, const struct msg *m);

int recv_msg(int sockfd, struct msg *m);

int close_connection(int sockfd, int n_servers, server_info server);

#endif //TCPCONNECTION_H
