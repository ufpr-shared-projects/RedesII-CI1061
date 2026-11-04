#include <stdio.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netdb.h>
#include <stdlib.h>

#include "../sharedLibs/logger.h"
#include "../sharedLibs/serverConnection.h"

#define TAM_MAX 1024 // Tamanho máximo do buffer de dados
#define TAM_FILA 5   // Tamanho da fila de conexões

char *identity = "[SERVER]"; // Nome nos logs

void treat_workload(int n) {
    log_msg(INFO, "received workload %d", n);
    sleep(n);
    log_msg(INFO, "finished workload %d", n);
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        log_msg(ERROR, "Uso correto: %s <porta>", argv[0]);
        return 1;
    }

    int sockfd, connfd;                         // Descritores do socket (escuta e conexão)
    struct addrinfo *res;
    struct sockaddr_storage cliente_addr;       // Endereço genérico do cliente
    socklen_t addr_len = sizeof(cliente_addr);  // Tamanho da estrutura de endereço
    char *port = argv[1];                       // Porta do servidor

    init_res(&res, port);

    init_socket(res, &sockfd);

    while (1) {
        log_msg(INFO, "Aguardando conexões...");

        // Aceita conexão de um cliente
        addr_len = sizeof(cliente_addr);
        connfd = accept(sockfd, (struct sockaddr *)&cliente_addr, &addr_len);
        if (connfd < 0) {
            log_msg(ERROR, "accept");
            continue;
        }

        const pid_t pid = fork();
        if (pid < 0) {
            log_msg(ERROR, "Fork failed!");
            continue;
        }
        if (pid == 0) { // Child process
            close(sockfd);

            printf("[SERVIDOR] Cliente conectado.\n");

            // Recebe dados do cliente
            int work_load;
            recv(connfd, &work_load, sizeof(int), 0);

            printf("[SERVIDOR] Mensagem recebida: %d\n", work_load);

            treat_workload(work_load);

            close(connfd);

            exit(0);
        }

        close(connfd);
    }

    // Fecha socket de escuta
    close(sockfd);

    return 0;
}
