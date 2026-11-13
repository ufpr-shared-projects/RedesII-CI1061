#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/file.h>
#include <omp.h>

#include "utils.h"
#include "table.h"
#include "logger.h"

omp_lock_t table_mutex;

int init_table_buffer(cluster_data* table, int max_servers) {
    if (!table) {
        log_msg(ERROR, "No table buffer to initialize");
        return FATAL_ERROR;
    }

    table->servers = malloc(max_servers * sizeof(server_info));

    if (!table->servers) {
        log_msg(ERROR, "Failed to allocate table buffer");
        return FATAL_ERROR;
    }

    table->total_connections = 0;
    table->max_servers = max_servers;
    table->active_servers = 0;

    return OK;
}

// NOTE: All read operations are followed by eventual write, thus all locks must be exclusice
// FILE* table is UNLOCKED and closed close_table() and, consequently, write_table()
int lock_table(FILE** table) {
    omp_set_lock(&table_mutex);
    
    *table = fopen(TABLE_NAME, "r+");

    if (!*table) {
        log_msg(ERROR, "Server Table not found. Make sure the file exists");
        omp_unset_lock(&table_mutex);
        return FATAL_ERROR;
    }

    // exclusive lock (write)
    if (flock(fileno(*table), LOCK_EX)) {
        log_msg(ERROR, "Unable to lock table for modifications");
        fclose(*table);
        omp_unset_lock(&table_mutex);
        return FATAL_ERROR;
    }

    return OK;
}

// Undoes lock_table(): releases the file lock, closes the file and releases table_mutex.
// Every path that got a table from lock_table()/read_table() must end here, otherwise
// the next lock_table() call in this process blocks forever.
int close_table(FILE* table) {
    int status = OK;

    if (table) {
        if (flock(fileno(table), LOCK_UN) < 0) {
            log_msg(WARNING, "Failed to unlock table file");
            status = FATAL_ERROR;
        }

        // fclose also drops the file lock, so the table is released even if LOCK_UN failed
        if (fclose(table) != 0) {
            log_msg(ERROR, "Failed to close table file cleanly");
            status = FATAL_ERROR;
        }
    }

    omp_unset_lock(&table_mutex);

    return status;
}

int write_table(FILE* table, cluster_data* mod_table){
    int fdes = fileno(table);

    rewind(table);
    if (ftruncate(fdes, 0) < 0) {
        log_msg(ERROR, "truncate");
        close_table(table);
        return FATAL_ERROR;
    }


    // write header info
    char header[128];
    int header_len = snprintf(header, sizeof(header), "%d|%d|%d\n",
                   mod_table->max_servers, mod_table->active_servers, mod_table->total_connections);

    if (fwrite(header, 1, header_len, table) != (size_t) header_len) {
        log_msg(ERROR, "Failed to write cluster metadata");
        close_table(table);
        return FATAL_ERROR;
    }

    // write server specific info
    if (mod_table->max_servers > 0 && mod_table->servers) {
        for (int i = 0; i < mod_table->max_servers; i++) {

            server_info s = mod_table->servers[i];

            char line[128];
            int line_len = snprintf(line, sizeof(line), "%d|%d|%d|%d|%s|%u\n",
                               s.active_connections, s.id, s.sockfd, s.status, s.addr.ip, s.addr.port);

            if (fwrite(line, 1, line_len, table) != (size_t) line_len) {
                log_msg(ERROR, "Failed to write server table entries");
                close_table(table);
                return FATAL_ERROR;
            }
        }
    }

    close_table(table);


    system("cat server_table.txt >> log.txt");
    system("echo '====================================' >> log.txt"); // VO APAGAR DPS ESSA GOSMA
    // log_msg(ERROR, "============================");

    return OK;
}

int read_table(FILE** table, cluster_data* mod_table) {

    if (lock_table(table) != OK) {
        log_msg(ERROR, "Failed to lock table for writing");
        return FATAL_ERROR;
    }

    // Read header
    if (fscanf(*table, "%d|%d|%d\n", &mod_table->max_servers, &mod_table->active_servers, &mod_table->total_connections) != 3) {
        log_msg(ERROR, "Failed to read cluster metadata");
        close_table(*table);
        return FATAL_ERROR;
    }

    if (mod_table->max_servers > 0) {
        for (int i = 0; i < mod_table->max_servers; i++) {
            server_info *s = &mod_table->servers[i];

            // %31[^|] means that it reads up to 31 characters but stops immediately if it finds a pipe
            int fields = fscanf(*table, "%d|%d|%d|%d|%31[^|]|%u\n",
                                 &s->active_connections, &s->id, &s->sockfd, &s->status,
                                 s->addr.ip, &s->addr.port);

            if (fields != 6) {
                log_msg(ERROR, "Failed to read all server table entries");
                close_table(*table);
                return FATAL_ERROR;
            }
        }
    }
    else
        mod_table->servers = NULL;

    return OK;
}
