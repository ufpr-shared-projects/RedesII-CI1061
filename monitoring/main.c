#include <unistd.h>
#include <netdb.h>
#include <omp.h>

#include "../sharedLibs/logger.h"
#include "../sharedLibs/tcpConnection.h"
#include "../sharedLibs/utils.h"

char *identity = "HEALTH"; // Service name printed in the logs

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
                log_msg(ERROR, "%s:%s is DOWN (init res failed)", host, port);
                continue;
            }

            if (init_client_socket(res, &sockfd) != OK) {
                log_msg(ERROR, "%s:%s is DOWN (init socket failed)", host, port);
                continue;
            }

            struct msg response;
            struct msg request;
            request.type = HEALTH_CHECK;

            if (send_msg(sockfd, &request) != OK ) {
                log_msg(ERROR, "%s:%s is DOWN (send error)", host, port);
                close(sockfd);
                continue;
            }

            if (recv_msg(sockfd, &response) != OK) {
                log_msg(ERROR, "%s:%s is DOWN (no response)", host, port);
                close(sockfd);
                continue;
            }

            struct healthcheck_msg *reply = (struct healthcheck_msg *) response.data;
            log_msg(INFO, "%s:%s is UP (%s)", host, port, reply->msg);

            close(sockfd);
        }
    }
}

