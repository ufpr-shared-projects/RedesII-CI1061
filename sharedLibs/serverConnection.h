#ifndef SERVERCONNECTION_H
#define SERVERCONNECTION_H

#include <netdb.h>

int init_res(struct addrinfo **res, char *port);

int init_socket(struct addrinfo *res, int *sockfd);

#endif //SERVERCONNECTION_H
