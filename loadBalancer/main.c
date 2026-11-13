#include <stdio.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/file.h>
#include <netdb.h>
#include <stdlib.h>
#include <string.h>
#include <omp.h>
#include <semaphore.h>

#include "../sharedLibs/utils.h"
#include "../sharedLibs/logger.h"
#include "../sharedLibs/tcpConnection.h"
#include "../sharedLibs/table.h"
#include "lbUtils.h"

char *identity = "LOAD_BALANCER";

sem_t mutex;

static int handle_connection(int client_fd, server_info server, int n_servers) {
    int id = omp_get_thread_num();

    log_msg(INFO,"%d: Handling connection from client %d to server %d (%d connections on server %d)", id, client_fd, server.id, server.active_connections, server.id);

    struct msg request; 
    struct addrinfo *res;

    char port[PORT_SIZE];
    snprintf(port, PORT_SIZE, "%u", server.addr.port);

    if (init_client_res(&res, server.addr.ip, port) != OK) {
        log_msg(ERROR, "init res failed");
        return FATAL_ERROR;
    }

    if (init_client_socket(res, &server.sockfd) != OK) {
        log_msg(ERROR, "init socket failed");
        return FATAL_ERROR;
    }

    if (recv_msg(client_fd, &request) != OK) {
        log_msg(ERROR, "no request received");
        close(server.sockfd);
        return FATAL_ERROR;
    }

    if (send_msg(server.sockfd, &request) != OK) {
        log_msg(ERROR, "no request sent");
        close(server.sockfd);
        return FATAL_ERROR;
    }
    
    if (recv_msg(server.sockfd, &request) != OK) {
        log_msg(ERROR, "no request received");
        close(server.sockfd);
        return FATAL_ERROR;
    }

    if (send_msg(client_fd, &request) != OK) {
        log_msg(ERROR, "no request sent");
        close(server.sockfd);
        return FATAL_ERROR;
    }
    sem_wait(&mutex);
    close_connection(server.sockfd, n_servers, server);
    sem_post(&mutex);

    return OK;
}

server_info round_robin(int *current, int n_servers) {
    cluster_data cluster;
    FILE *table;
    server_info server = {0};

    init_table_buffer(&cluster, n_servers);
    
    sem_wait(&mutex);
    if (read_table(&table, &cluster) != OK) {
        free(cluster.servers);
        sem_post(&mutex);
        return server;
    }

    if(cluster.active_servers == 0){
        server.status = DOWN; // On return check if provided server is actually active (if not, none are);
        close_table(table); // nothing to write back, but the table still has to be released
        free(cluster.servers);
        sem_post(&mutex);
        return server;
    }

    // round-robin algorithm. Chooses the next server based only on the healty servers.
    int idx;
    for (idx = (*current + 1) % n_servers; cluster.servers[idx].status != UP; idx = (idx + 1) % n_servers);

    // Increment the active connections for the chosen server
    cluster.servers[idx].active_connections++;
    cluster.total_connections++;

    // Write back the updated active connections to the table file
    if (write_table(table, &cluster) != OK)
        log_msg(WARNING, "Failed to persist updated server table");
    sem_post(&mutex);

    // Returns the selected server
    *current = idx;

    // Gets the server before freeing the allocated memory in cluster init
    server = cluster.servers[idx];
    free(cluster.servers);

    // Returns the selected server
    return server;
}

server_info least_connections (int *current, int n_servers) {
    cluster_data cluster;
    FILE *table;
    server_info server = {0};

    init_table_buffer(&cluster, n_servers);

    sem_wait(&mutex);
    if (read_table(&table, &cluster) != OK) {
        free(cluster.servers);
        sem_post(&mutex);
        return server;
    }

    // Initialize with number greater than total connection amount
    // if all servers have active active_connections == total_connections, the least
    // connections check loop would not consider any server valid, thus the +1 is a safeguard
    server.active_connections = cluster.total_connections; 

    if(cluster.active_servers == 0){
        server.status = DOWN; // On return check if provided server is actually active (if not, none are);
        free(cluster.servers);
        close_table(table); // nothing to write back, but the table still has to be released
        sem_post(&mutex);
        return server;
    }

    int idx = 0;
    for (int i = 0; i < n_servers; i++){
        if (cluster.servers[i].status == UP && cluster.servers[i].active_connections <= server.active_connections) {
            server = cluster.servers[i];
            idx = i;
        }
    }

    *current = server.id;
    server.active_connections = ++cluster.servers[idx].active_connections;
    cluster.total_connections++;

    // Write back the updated active connections to the table file
    if (write_table(table, &cluster) != OK)
        log_msg(WARNING, "Failed to persist updated server table");

    sem_post(&mutex);
    // Free the allocated memory for servers
    free(cluster.servers);

    return server;
}

int main (int argc, char **argv) {
    int n_servers = 0, current_server_id = -1;
    char *port = NULL;

    server_info (*policy)(int *, int) = NULL;

    if (read_cli_input(argc, argv, &policy, &n_servers, &port) == FATAL_ERROR)
        exit(FATAL_ERROR);

    sem_init(&mutex, 0, 1);

    int listen_fd;
    struct addrinfo *res;
    struct sockaddr_storage client_addr;

    init_server_res(&res, port);
    init_server_socket(res, &listen_fd);

    #pragma omp parallel
    {        
        #pragma omp single 
        {   
            while (1) {
                log_msg(INFO, "Waiting for connections...");
                socklen_t addr_len = sizeof(client_addr);
                int client_fd = accept(listen_fd, (struct sockaddr *) &client_addr, &addr_len);

                if (client_fd < 0) {
                    log_msg(ERROR, "accept");
                    continue;
                }

                // Holds the client until some server is UP again
                server_info current_server = policy(&current_server_id, n_servers);

                while (current_server.status == DOWN) {
                    log_msg(WARNING, "No active servers available. Retrying...");
                    sleep(1);
                    current_server = policy(&current_server_id, n_servers);
                }

                #pragma omp task firstprivate(client_fd, current_server)
                {
                    handle_connection(client_fd, current_server, n_servers);
                    close(client_fd);
                }
            }
        }
    }

    close(listen_fd);
    sem_destroy(&mutex);
}
