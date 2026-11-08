#include <stdio.h>
#include "utils.h"
#include "table.h"
#include "logger.h"


int exlock_table(FILE** table_out) {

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

    if (ftruncate(fdes, 0) < 0) {   // Erases data if file lock is successful (race conditions)
        log_msg(ERROR, "Couldn't wipe table");
        flock(fdes, LOCK_UN);
        fclose(table);
        return FATAL_ERROR;
    }

    rewind(table);
    *table_out = table;
    return OK;
}

int shlock_table(FILE** table_out) {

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

    rewind(table);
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
    int wrt_stts = 0;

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

    return OK;

}

int read_table(FILE* table, cluster_data* mod_table){
    int fdes = fileno(table);

    // Read header
    int rd_stts = 0;

    if(fread(&mod_table->max_servers, sizeof(int), 1, table)) rd_stts = -1;
    if(fread(&mod_table->active_servers, sizeof(int), 1, table)) rd_stts = -1;
    if(fread(&mod_table->total_connections, sizeof(int), 1, table)) rd_stts = -1;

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

    return OK;
}

int init_table_buffer(cluster_data* table, int max_servers){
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

int func_set(int operation, int server_id, cluster_data* table_buf){

    FILE* table;
    if(!exlock_table(&table)) return FATAL_ERROR;
    int fdes = fileno(table);

        

    if(operation == DEACTIVATE_SERVER){
        if(read_table(table, table_buf)) return FATAL_ERROR;

        //change values for 
        if(write_to_file(table, table_buf)) return FATAL_ERROR;
    }
    else if(operation == ACTIVATE_SERVER){
        if(read_table(table, table_buf)) return FATAL_ERROR;

        //change values for 
        if(write_to_file(table, table_buf)) return FATAL_ERROR;
    }

    if(!close(table)) return FATAL_ERROR;

}



