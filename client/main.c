#include <unistd.h>
#include <netdb.h>
#include <stdlib.h>

#include "../sharedLibs/logger.h"
#include "../sharedLibs/tcpConnection.h"
#include "../sharedLibs/utils.h"
#include "timer.h"

char *identity = "CLIENT"; // Service name printed in the logs

int main(int argc, char *argv[]) {
    if (argc != 4) {
        log_msg(ERROR, "Correct usage: %s <lb-ip> <lb-port> <client-time>", argv[0]);
        return 1;
    }

    srand(0);

    char *host = argv[1]; // lb address
    char *port = argv[2]; // lb port

    char *endptr;
    long t = strtol(argv[3], &endptr, 10);
    time_init(t);

    while (1) {
        int sockfd;
        struct addrinfo *res;

        if (init_client_res(&res, host, port) != OK) {
            log_msg(ERROR, "init res failed");
            continue;
        }

        if (init_client_socket(res, &sockfd) != OK) {
            log_msg(ERROR, "init socket failed");
            continue;
        }

        struct msg request;
        request.type = WORK_LOAD;
        struct workload_msg *workload = (struct workload_msg *) request.data;
        workload->seconds = rand() % 10 + 1; // 1 to 10 seconds

        log_msg(INFO, "Sending workload: %d", workload->seconds);

        if (send_msg(sockfd, &request) != OK) {
            log_msg(ERROR, "send error");
            close(sockfd);
            continue;
        }

        struct msg response;

        if (recv_msg(sockfd, &response) != OK) {
            log_msg(ERROR, "no response");
            close(sockfd);
            continue;
        }

        log_msg(INFO, "LB replied: %s (workload %d)", response.data, workload->seconds);

        close(sockfd);
    }
}
