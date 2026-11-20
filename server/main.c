#include <unistd.h>
#include <sys/socket.h>
#include <netdb.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>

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

void handle_connection(int connfd) {
    log_msg(INFO, "Connected");

    struct msg request;

    if (recv_msg(connfd, &request) != OK) {
        log_msg(ERROR, "recv_msg");
        close(connfd);
        return;
    }

    struct msg response;
    response.type = request.type;

    if (request.type == WORK_LOAD) {
        log_msg(INFO, "Work load msg received");

        struct workload_msg *workload = (struct workload_msg *) request.data;

        treat_workload(workload->seconds);

        strncpy(response.data, response_quote, MSG_BUF_SIZE - 1);
        response.data[MSG_BUF_SIZE - 1] = '\0'; // To remove the warning...
    } else if (request.type == HEALTH_CHECK) {
        log_msg(INFO, "Health check msg received");

        strncpy(response.data, health_response, MSG_BUF_SIZE - 1);
        response.data[MSG_BUF_SIZE - 1] = '\0'; // To remove the warning...
    } else {
        log_msg(WARNING, "Unknown msg type %d", request.type);
    }

    send_msg(connfd, &response);

    close(connfd);
}

void kill_sever() {
    log_msg(INFO, "Killing server");

    exit(1);
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        log_msg(ERROR, "Correct usage: %s <porta>", argv[0]);
        return 1;
    }

    struct timespec ts;
    timespec_get(&ts, TIME_UTC);
    
    // Combine seconds and nanosecs to make a unique seed (different random values every exec)
    srand(ts.tv_nsec ^ ts.tv_sec); 
    int timeout = 10 + (rand() % (100 - 10 + 1)); // Random timeout between 10 and 100 seconds

    char *port = argv[1];

    int sockfd;
    struct addrinfo *res;

    // Without a listening socket accept() would fail forever in the loop below
    if (init_server_res(&res, port) != OK || init_server_socket(res, &sockfd) != OK) {
        log_msg(ERROR, "Could not listen on port %s", port);
        return 1;
    }

    struct sockaddr_storage lb_addr;
    socklen_t addr_len;

    #pragma omp parallel
    {
        #pragma omp single nowait
        {
            int timestamp = time(NULL) + timeout;
            while(1) {
                log_msg(INFO, "Waiting for connections...");

                addr_len = sizeof(lb_addr);
                int connfd = accept(sockfd, (struct sockaddr *) &lb_addr, &addr_len);

                if (connfd < 0) {
                    log_msg(ERROR, "accept");
                    continue;
                }
                if (time(NULL) >= timestamp) {
                    kill_sever();
                }
                #pragma omp task firstprivate(connfd)
                handle_connection(connfd);
            }
        }
    }
}
