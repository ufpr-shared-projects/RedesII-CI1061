#include <unistd.h>
#include <netdb.h>
#include <omp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <semaphore.h>

#include "../sharedLibs/logger.h"
#include "../sharedLibs/tcpConnection.h"
#include "../sharedLibs/utils.h"
#include "../sharedLibs/table.h"

char *identity = "HEALTH"; // Service name printed in the logs
sem_t mutex;

static int request_errors = 0;
#pragma omp threadprivate(request_errors)

void handle_error(int *sockfd, char *host, char *port, char *error_msg, int n_servers) {
    log_msg(ERROR, "%s:%s is DOWN %s", host, port, error_msg);
    struct cluster_data cluster;
    init_table_buffer(&cluster, n_servers);

    FILE *table;

    sem_wait(&mutex);
    if (request_errors == 0) {
        while (read_table(&table, &cluster) != OK)
            log_msg(WARNING, "Failed to read table");

        unsigned int p = atoi(port);
        for (int i = 0; i < cluster.max_servers; i++) {
            if (strcmp(cluster.servers[i].addr.ip, host) == 0 && cluster.servers[i].addr.port == p) {
                cluster.total_connections -= cluster.servers[i].active_connections;
                cluster.active_servers -= 1;
                cluster.servers[i].status = DOWN;
                cluster.servers[i].active_connections = 0;
                break;
            }
        }

        while (write_table(table, &cluster) != OK)
            log_msg(WARNING, "Failed to write table");
    }

    request_errors++;

    if (request_errors >= 3) {
        char command[128];
        snprintf(command, sizeof(command), "./server_app %s >> revived_server_%s.txt 2>&1 &", port, port);
        system(command);
        
        request_errors = 0;

        while (read_table(&table, &cluster) != OK)
            log_msg(WARNING, "Failed to read table");


        unsigned int p = atoi(port);
        for (int i = 0; i < cluster.max_servers; i++) {
            if (strcmp(cluster.servers[i].addr.ip, host) == 0 && cluster.servers[i].addr.port == p) {
                cluster.servers[i].status = UP;
                cluster.active_servers += 1;
                break;
            }
        }


        log_msg(WARNING, "going to update state");
        while (write_table(table, &cluster) != OK)
            log_msg(WARNING, "Failed to write table");
    }
    sem_post(&mutex);

    free(cluster.servers);

    if (sockfd != NULL)
        close(*sockfd);
}


int main(int argc, char *argv[]) {
    if (argc < 3) {
        log_msg(ERROR, "Correct usage: %s <host> <port1> <port2> ...", argv[0]);
        return 1;
    }

    int n_servers = argc - 2;

    char *host = argv[1]; // Monitored servers address

    sem_init(&mutex, 0, 1);

    #pragma omp parallel num_threads(argc - 2)
    {
        char *port = argv[omp_get_thread_num() + 2];

        while (1) {
            sleep(5);

            int sockfd;
            struct addrinfo *res;

            if (init_client_res(&res, host, port) != OK) {
                handle_error(NULL, host, port, "(init res failed)", n_servers);
                continue;
            }

            if (init_client_socket(res, &sockfd) != OK) {
                handle_error(NULL, host, port, "(init socket failed)", n_servers);
                continue;
            }

            struct msg response;
            struct msg request;
            request.type = HEALTH_CHECK;

            if (send_msg(sockfd, &request) != OK ) {
                handle_error(&sockfd, host, port, "(send error)", n_servers);
                continue;
            }

            if (recv_msg(sockfd, &response) != OK) {
                handle_error(&sockfd, host, port, "(no response)", n_servers);
                continue;
            }

            struct healthcheck_msg *reply = (struct healthcheck_msg *) response.data;
            log_msg(INFO, "%s:%s is UP (%s)", host, port, reply->msg);

            request_errors = 0;

            close(sockfd);
        }
    }
}

