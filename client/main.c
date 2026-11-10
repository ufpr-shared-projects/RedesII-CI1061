#include <unistd.h>
#include <netdb.h>
#include <stdlib.h>
#include <time.h>

#include "../sharedLibs/logger.h"
#include "../sharedLibs/tcpConnection.h"
#include "../sharedLibs/utils.h"

char *identity = "CLIENT"; // Service name printed in the logs

int main(int argc, char *argv[]) {
    if (argc != 4) {
        log_msg(ERROR, "Correct usage: %s <lb-ip> <lb-port> <n-requests>", argv[0]);
        return 1;
    }
    struct timespec ts;
    timespec_get(&ts, TIME_UTC);
    
    // Combine seconds and nanosecs to make a unique seed
    srand(ts.tv_nsec ^ ts.tv_sec); 

    char *host = argv[1];       // lb address
    char *port = argv[2];       // lb port
    int   n    = atoi(argv[3]); // number of requests

    for (int i = 0; i < n; i++) {
        int sockfd;
        struct addrinfo *res;

        if (init_client_res(&res, host, port) != OK) {
            log_msg(ERROR, "init res failed");
            sleep(5);
            continue;
        }

        if (init_client_socket(res, &sockfd) != OK) {
            log_msg(ERROR, "init socket failed");
            sleep(5);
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
            sleep(5);
            continue;
        }

        struct msg response;

        if (recv_msg(sockfd, &response) != OK) {
            log_msg(ERROR, "no response");
            close(sockfd);
            sleep(5);
            continue;
        }

        log_msg(INFO, "LB replied: %s (workload %d)", response.data, workload->seconds);

        close(sockfd);
    }
}
