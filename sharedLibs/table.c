#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/file.h>
#include "utils.h"
#include "table.h"
#include "logger.h"


int lock_table(FILE** table_out) {

    FILE* table = fopen(TABLE_NAME, "r+");
    if (!table) {
        log_msg(ERROR, "Server Table not found. Make sure the file exists");
        return FATAL_ERROR;
    }

    int fdes = fileno(table);

    if (flock(fdes, LOCK_EX)) {  // exclusive lock (write)
        log_msg(ERROR, "Unable to lock table for modifications");
        fclose(table);
        return FATAL_ERROR;
    }

    // if (ftruncate(fdes, 0) < 0) {   // Erases data if file lock is successful (race conditions)
    //     log_msg(ERROR, "Couldn't wipe table");
    //     flock(fdes, LOCK_UN);
    //     fclose(table);
    //     return FATAL_ERROR;
    // }
    *table_out = table;
    return OK;
}


int close_table(FILE* table) {
    int fdes = fileno(table);

    if (flock(fdes, LOCK_UN) < 0) {
        log_msg(WARNING, "Failed to unlock table file");
        return FATAL_ERROR;
    }

    if (fclose(table) != 0) {
        log_msg(ERROR, "Failed to close table file cleanly");
        return FATAL_ERROR;
    }

    return OK;
}

int write_to_file(FILE* table, cluster_data* mod_table){
    int fdes = fileno(table);
    int wrt_stts = OK;

    if (fwrite(&mod_table->max_servers, sizeof(int), 1, table) != 1) wrt_stts = FATAL_ERROR;
    if (fwrite(&mod_table->active_servers, sizeof(int), 1, table) != 1 ) wrt_stts = FATAL_ERROR;
    if (fwrite(&mod_table->total_connections, sizeof(int), 1, table) != 1) wrt_stts = FATAL_ERROR;

    if (wrt_stts != OK) {
        log_msg(ERROR, "Failed to write cluster metadata");
        flock(fdes, LOCK_UN);
        fclose(table);
        return FATAL_ERROR;
    }

    // write server array
    if (mod_table->max_servers > 0 && mod_table->servers) {
        size_t amt_written = fwrite(mod_table->servers, sizeof(server_info), mod_table->max_servers, table);

        if (amt_written != (size_t)mod_table->max_servers) {
            log_msg(ERROR, "Failed to write server table entries");
            flock(fdes, LOCK_UN);
            fclose(table);
            return FATAL_ERROR;
        }
    }   

    return close_table(table);
}

int read_table(FILE *table, cluster_data* mod_table){

    if (lock_table(&table) != OK) {
        log_msg(ERROR, "Failed to lock table for writing");
        return FATAL_ERROR;
    }

    int fdes = fileno(table);

    // Read header
    int rd_stts = OK;

    if(fread(&mod_table->max_servers, sizeof(int), 1, table)) rd_stts = FATAL_ERROR;
    if(fread(&mod_table->active_servers, sizeof(int), 1, table)) rd_stts = FATAL_ERROR;
    if(fread(&mod_table->total_connections, sizeof(int), 1, table)) rd_stts = FATAL_ERROR;

    if (rd_stts != OK){
        log_msg(ERROR, "Failed to read cluster metadata");
        flock(fdes, LOCK_UN);
        fclose(table);
        return FATAL_ERROR;
    }

    if (mod_table->max_servers > 0) {

        size_t amt_read = fread(mod_table->servers, sizeof(server_info), mod_table->max_servers, table);

        if (amt_read != (size_t)mod_table->max_servers) {
            log_msg(ERROR, "Failed to read all server table entries");
            free(mod_table->servers);
            mod_table->servers = NULL;
            flock(fdes, LOCK_UN);
            fclose(table);
            return FATAL_ERROR;
        }
    } 
    else {
        mod_table->servers = NULL;
    }

    return OK;
}

int init_table_buffer(cluster_data* table, int max_servers){
    if ( !table ) {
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




