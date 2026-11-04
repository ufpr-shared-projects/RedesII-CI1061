#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>

#include "logger.h"
#include "utils.h"

#define TAM_MAX 1024 // Tamanho máximo do buffer de dados
#define TAM_FILA 5   // Tamanho da fila de conexões


int init_res(struct addrinfo **res, char *port) {
    // Inicialização da estrutura hints
    struct addrinfo hints;

    memset(&hints, 0, sizeof(hints));

    // Configura os parâmetros do endereço do servidor: TCP + IPv4
    hints.ai_family   = AF_INET;      // IPv4
    hints.ai_socktype = SOCK_STREAM;  // TCP
    hints.ai_flags    = AI_PASSIVE;   // Escuta em todas as interfaces

    // Obtém estrutura de endereço do servidor
    if (getaddrinfo(NULL, port, &hints, res) != 0) {
        log_msg(ERROR, "getaddrinfo\n");
        return FATAL_ERROR;
    }

    return OK;
}

int init_socket(struct addrinfo *res, int *sockfd) {

    *sockfd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (*sockfd < 0) {
        log_msg(ERROR, "socket\n");
        freeaddrinfo(res);
        return FATAL_ERROR;
    }

    // Bind do socket ao endereço local retornado
    if (bind(*sockfd, res->ai_addr, res->ai_addrlen) < 0) {
        log_msg(ERROR, "bind\n");
        close(*sockfd);
        freeaddrinfo(res);
        return FATAL_ERROR;
    }

    // Libera memória da estrutura res
    freeaddrinfo(res);

    // Passa o socket para estado de escuta
    if (listen(*sockfd, TAM_FILA) < 0) {
        log_msg(ERROR, "listen\n");
        close(*sockfd);
        return FATAL_ERROR;
    }

    return OK;
}
