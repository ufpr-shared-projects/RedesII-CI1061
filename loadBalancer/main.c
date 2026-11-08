#include <stdio.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netdb.h>
#include <stdlib.h>
#include <string.h>
#include <omp.h>

#include "../sharedLibs/utils.h"
#include "../sharedLibs/logger.h"
#include "../sharedLibs/tcpConnection.h"
#include "../server/server.h"

static int handle_connection(int client_fd, server_info server) {
    int id = omp_get_thread_num();
    printf ("%d: Handling connection from client %d to server %d\n", id, client_fd, server.id);   

    struct msg request; 
    struct addrinfo *res;

    if (init_client_res(&res, server.host, server.port) != OK) {
        log_msg(ERROR, "init res failed");
        return FATAL_ERROR;
    }

    if (init_client_socket(res, &server.sockfd) != OK) {
        log_msg(ERROR, "init socket failed");
        return FATAL_ERROR;
    }

    if (recv_msg(client_fd, &request) != OK) {
        log_msg(ERROR, "no request received");
        close(client_fd);
        break;
    }

    if (send_msg(server.sockfd, &request) != OK) {
        log_msg(ERROR, "no request sent");
        close(server.sockfd);
        break;
    }
    
    if (recv_msg(server.sockfd, &request) != OK) {
        log_msg(ERROR, "no request received");
        close(server.sockfd);
        break;
    }

    if (send_msg(client_fd, &request) != OK) {
        log_msg(ERROR, "no request sent");
        close(client_fd);
        break;
    }
    
    close(server.sockfd);

    return OK;
}

char *identity = "load_balancer";

static server_info round_robin (int current, int n_servers) {
    //TODO implement the logic of reading the table to choose the server
    // READ THE FILE TABLE TO THE MEMORY
    // return the correct next server.
    cluster_data cluster;
    server_info server;
    //TODO function read table to cluster data

    // round robin algorithm to choose the next server based only on the UP servers.
    int idx;
    for (idx = (current + 1) % n_servers; cluster.servers[idx].status != UP; idx = (idx + 1) % n_servers);
    server = cluster.servers[idx];
    
    return server;
}

static server_info least_connections (int current, int n_servers) {
    //TODO implement the logic of reading the table to choose the server
    // READ THE FILE TABLE TO THE MEMORY
    // return the correct next server.
    cluster_data cluster;
    server_info server;
    server.active_connections = cluster.total_connections; // Initialize with a large number
    //TODO function read table to cluster data
    for(int i = 0; i < n_servers; i++) {
        if (cluster.servers[i].status == UP && cluster.servers[i].active_connections < server.active_connections) {
            server = cluster.servers[i];
        }
    }

    return server;
}

extern char *optarg;

int main (int argc, char **argv) {
    int n_servers = 0, current_server_id = 0;
    int option;
    char *port = NULL;

    server_info (*policy)(int, int) = NULL;

    while ((option = getopt(argc, argv, "rcls:p:")) != -1) {
        switch (option)
        {
        case 'l':
            //init_logger();
            break;
        case 'r':
            policy = round_robin;
            printf("round robin\n");
            break;
        case 'c':
            policy = least_connections;
            printf("least connection\n");
            break;
        case 's':
            n_servers = atoi(optarg);
            break;
        case 'p':
            port = optarg;
            break;
        default:
            fprintf(stderr, "Usage: %s [-l] [-f map_file] [-i interface]\n", argv[0]);
            exit(1);
            break;
        }
    }

    if (policy == NULL || port == NULL || n_servers <= 0) {
        fprintf(stderr, "Usage: %s [-l] [-f map_file] [-i interface]\n", argv[0]);
        return FATAL_ERROR;
    }

    int listen_fd;
    struct addrinfo *res;

    init_server_res(&res, port);
    init_server_socket(res, &listen_fd);

    struct sockaddr_storage client_addr;
    socklen_t addr_len = sizeof(client_addr);
    
    #pragma omp parallel
    {        
        #pragma omp single
        {   
            for (int i = 0; i < n_servers; i = (i + 1) % n_servers) { // infinite loop
                printf("Waiting for connections...\n");
                int client_fd = accept(listen_fd, (struct sockaddr *) &client_addr, &addr_len);

                if (client_fd < 0) {
                    log_msg(ERROR, "accept");
                    printf("Error accepting connection\n");
                    continue;
                }

                server_info current_server = policy(current_server_id, n_servers); 
                current_server_id = current_server.id;
                #pragma omp task firstprivate(client_fd, current_server)
                {
                    handle_connection(client_fd, current_server);
                    close(client_fd);
                }
            
                printf("iteration %d\n", i);
            }
        }
    }

    close(listen_fd);
    return OK;
}