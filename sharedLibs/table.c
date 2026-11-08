#include <stdio.h>
#include "utils.h"
#include "table.h"
#include "logger.h"

int init_table(cluster_data* table, int max_servers){
    if ( !table ) {
        log_msg(ERROR, "No table buffer to initialize");
        return FATAL_ERROR;
    }
    
    table->servers = malloc(max_servers * sizeof(server_info));
    if (table->servers) {
        log_msg(ERROR, "Failed to allocate table buffer");
        return FATAL_ERROR;
    }

    table->total_connections = 0;
    table->max_servers = max_servers;
    table->active_servers = 0;

    return OK;
}


int modify_table(struct cluster_data* mod_table){
    FILE* table = fopen(TABLE_NAME, "r+"); // Opens file without erasing data
    if(!table){
        log_msg(ERROR, "Server Table not found. Make sure the file exists");
        return FATAL_ERROR;
    }

    int fdes = fileno(table);

    if(flock(fdes, LOCK_EX)){ // Exclsive lock (read)
        log_msg(ERROR, "Unable to lock table for modifications");
        return FATAL_ERROR;
    }

    if (ftruncate(fdes, 0) < 0) {   // Erases data if file lock is successful (race conditions)
        log_msg(ERROR, "Couldn't wipe table");

        flock(fdes, LOCK_UN);
        fclose(table);
        return FATAL_ERROR;
    }

    rewind(table);

    // ACTUAL WRITE PORTION ================================================

    // Write header

    size_t wrt_stts = 0;

    if (fwrite(&mod_table->max_servers, sizeof(int), 1, table) != 1) wrt_stts = -1;
    if (fwrite(&mod_table->active_servers, sizeof(int), 1, table) != 1 ) wrt_stts = -1;
    if (fwrite(&mod_table->total_connections, sizeof(int), 1, table) != 1) wrt_stts = -1;

    if (wrt_stts < 0) {
        log_msg(ERROR, "Failed to write cluster metadata");
        flock(fdes, LOCK_UN);
        fclose(table);
        return FATAL_ERROR;
    }

    // write server array
    if (mod_table->max_servers > 0 && mod_table->servers) {
        size_t amt_written = fwrite(mod_table->servers, sizeof(server_info), mod_table->max_servers, table);

        if (amt_written != mod_table->max_servers) {
            log_msg(ERROR, "Failed to write server table entries");
            flock(fdes, LOCK_UN);
            fclose(table);
            return FATAL_ERROR;
        }
    }

    flock(fdes, LOCK_UN);
    fclose(table);

    return OK;


}



int extract_table(struct cluster_data* mod_table){

    FILE* table = fopen(TABLE_NAME, "r");
    if (!table) {
        log_msg(ERROR, "Server Table not found. Make sure the file exists");
        return FATAL_ERROR;
    }

    int fdes = fileno(table);

    if (flock(fdes, LOCK_SH)) {  // Shared lock (read)
        log_msg(ERROR, "Unable to lock table for reading");
        fclose(table);
        return FATAL_ERROR;
    }

    // ACTUAL READ PORTION ================================================

    // Read header
    size_t rd_stts = 0;

    if(&mod_table->max_servers, sizeof(int), 1, table) rd_stts = -1;
    if(&mod_table->active_servers, sizeof(int), 1, table) rd_stts = -1;
    if(&mod_table->total_connections, sizeof(int), 1, table) rd_stts = -1;

    if (rd_stts < 0){
        log_msg(ERROR, "Failed to read cluster metadata");
        flock(fdes, LOCK_UN);
        fclose(table);
        return FATAL_ERROR;
    }

    if (mod_table->max_servers > 0) {

        mod_table->servers = malloc(sizeof(server_info) * mod_table->max_servers);

        if (!mod_table->servers) { 
            log_msg(ERROR, "Memory allocation failed for server table");
            flock(fdes, LOCK_UN);
            fclose(table);
            return FATAL_ERROR;
        }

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

    flock(fdes, LOCK_UN);
    fclose(table);

    return OK;
}



