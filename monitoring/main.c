#include <unistd.h>
#include <netdb.h>
#include <omp.h>
#include <stdio.h>
#include <stdlib.h>

#include "../sharedLibs/logger.h"
#include "../sharedLibs/tcpConnection.h"
#include "../sharedLibs/utils.h"

char *identity = "HEALTH"; // Service name printed in the logs

static int request_errors = 0;
#pragma omp threadprivate(request_errors)

void handle_error(int *sockfd, char *host, char *port, char *error_msg) {
    log_msg(ERROR, "%s:%s is DOWN %s", host, port, error_msg);

    request_errors++;

    if (request_errors >= 3) {
        char command[64];
        snprintf(command, sizeof(command), "./server_app %s &", port);
        system(command);
        request_errors = 0;
    }

    if (sockfd != NULL)
        close(*sockfd);
}


int main(int argc, char *argv[]) {
    if (argc < 3) {
        log_msg(ERROR, "Correct usage: %s <host> <port1> <port2> ...", argv[0]);
        return 1;
    }

    char *host = argv[1]; // Monitored servers address

    #pragma omp parallel num_threads(argc - 2)
    {
        char *port = argv[omp_get_thread_num() + 2];

        while (1) {
            sleep(5);

            int sockfd;
            struct addrinfo *res;

            if (init_client_res(&res, host, port) != OK) {
                handle_error(NULL, host, port, "(init res failed)");
                continue;
            }

            if (init_client_socket(res, &sockfd) != OK) {
                handle_error(NULL, host, port, "(init socket failed)");
                continue;
            }

            struct msg response;
            struct msg request;
            request.type = HEALTH_CHECK;

            if (send_msg(sockfd, &request) != OK ) {
                handle_error(&sockfd, host, port, "(send error)");
                continue;
            }

            if (recv_msg(sockfd, &response) != OK) {
                handle_error(&sockfd, host, port, "(no response)");
                continue;
            }

            struct healthcheck_msg *reply = (struct healthcheck_msg *) response.data;
            log_msg(INFO, "%s:%s is UP (%s)", host, port, reply->msg);

            request_errors = 0;

            close(sockfd);
        }
    }
}

