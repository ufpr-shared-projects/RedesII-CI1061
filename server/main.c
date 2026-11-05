#include <unistd.h>
#include <sys/socket.h>
#include <netdb.h>
#include <stdlib.h>
#include <string.h>

#include "../sharedLibs/logger.h"
#include "../sharedLibs/tcpConnection.h"
#include "../sharedLibs/utils.h"

const char *response_quote  = "Be tolerant with others and strict with yourself";
const char *health_response = "The best revenge is not to be like your enemy";

char *identity = "SERVER"; // Service name printed in the logs

void treat_workload(int seconds) {
    log_msg(INFO, "Workload received: %d", seconds);
    sleep(seconds);
    log_msg(INFO, "Finished workload %d", seconds);
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        log_msg(ERROR, "Correct usage: %s <porta>", argv[0]);
        return 1;
    }

    char *port = argv[1];

    int sockfd;
    struct addrinfo *res;

    init_server_res(&res, port);
    init_server_socket(res, &sockfd);

    struct sockaddr_storage lb_addr;
    socklen_t addr_len;

    while (1) {
        log_msg(INFO, "Waiting for connections...");

        // Accepts connection from the load balancer
        addr_len = sizeof(lb_addr);
        int connfd = accept(sockfd, (struct sockaddr *) &lb_addr, &addr_len);

        if (connfd < 0) {
            log_msg(ERROR, "accept");
            continue;
        }

        const pid_t pid = fork();
        if (pid < 0) {
            log_msg(ERROR, "fork");
            continue;
        }
        if (pid == 0) { // Child process
            close(sockfd);

            log_msg(INFO, "Connected");

            struct msg request;

            if (recv_msg(connfd, &request) != OK) {
                log_msg(ERROR, "recv_msg");
                close(connfd);
                exit(0);
            }

            struct msg response;
            response.type = request.type;

            if (request.type == WORK_LOAD) {
                log_msg(INFO, "Work load msg received");

                struct workload_msg *workload = (struct workload_msg *) request.data;

                treat_workload(workload->seconds);

                strncpy(response.data, response_quote, MSG_BUF_SIZE);
            } else if (request.type == HEALTH_CHECK) {
                log_msg(INFO, "Health check msg received");

                strncpy(response.data, health_response, MSG_BUF_SIZE);
            } else {
                log_msg(WARNING, "Unknown msg type %d", request.type);
            }

            send_msg(connfd, &response);

            close(connfd);

            exit(0);
        }

        close(connfd);
    }
}
