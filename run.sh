#!/bin/bash

localhost=127.0.0.1
default_lb_port=9000

make

read -rp "How many servers should run? (N) " n
read -rp "How many clients should run? (M) " m
read -rp "For how much time the clients should run? (K) " k
read -rp "Which load balancing policy should be used? (r)ound robin or (l)east connections? " policy

ports=()
pids=()

cleanup() {
    if ((${#pids[@]})); then
        kill "${pids[@]}" 2>/dev/null
    fi
}

trap cleanup EXIT # Kills every process on the exit

for ((i = 1; i <= n; i++)); do
    port=$((3000 + i))

    outFile="./temp $port.txt"

    ./server_app "$port" > "$outFile" 2>&1 &
    pids+=("$!")

    ports+=("$port")
done

# --- CREATE AND POPULATE BINARY server_table.txt ---
# Struct alignment on x86_64:
# IP_SIZE (16 bytes) + PORT_SIZE (6 bytes) + 2 padding bytes = 24 bytes for ipport
# server_info total size = 24 (ipport) + 4 (sockfd) + 4 (id) + 4 (active_conns) + 4 (status) = 40 bytes
# cluster_data header = 4 (max_servers) + 4 (active_servers) + 4 (total_connections) = 12 bytes

# Function to convert 32-bit int to little-endian hex string \xAA\xBB\xCC\xDD
int_to_hex_le() {
    local val=$1
    printf "\\x$(printf '%02x' $(( val & 0xFF )))"
    printf "\\x$(printf '%02x' $(( (val >> 8) & 0xFF )))"
    printf "\\x$(printf '%02x' $(( (val >> 16) & 0xFF )))"
    printf "\\x$(printf '%02x' $(( (val >> 24) & 0xFF )))"
}

# 1. Write Header: max_servers (N), active_servers (N), total_connections (0)
table_file="server_table.txt"
rm -f "$table_file"

int_to_hex_le "$n" >> "$table_file"
int_to_hex_le "$n" >> "$table_file"
int_to_hex_le 0    >> "$table_file"

# 2. Write server_info structs for each server
for ((i = 0; i < n; i++)); do
    srv_port="${ports[$i]}"
    srv_id=$((i + 1))
    
    # addr.ip (16 bytes) -> "127.0.0.1" padded with null bytes
    printf "%-16s" "$localhost" | tr ' ' '\0' >> "$table_file"
    
    # addr.port (6 bytes) -> e.g. "3001" padded with null bytes + 2 alignment padding bytes (total 8 bytes)
    printf "%-6s" "$srv_port" | tr ' ' '\0' >> "$table_file"
    printf "\0\0" >> "$table_file"

    # sockfd (-1 / 0xFFFFFFFF initially)
    int_to_hex_le -1 >> "$table_file"

    # id (1, 2, ...)
    int_to_hex_le "$srv_id" >> "$table_file"

    # active_connections (0)
    int_to_hex_le 0 >> "$table_file"

    # status (1 = UP)
    int_to_hex_le 1 >> "$table_file"
done

# Load balancer should run here, then the script will work!
./load_balancer_app -a "$policy" -s "$n" -p "$default_lb_port" > "./lb_file.txt" &
# Without the load balancer the client tries to talk on 8080, where there is no one listening

for ((i = 1; i <= m; i++)); do
    clientFile="./client$i.txt"

    ./client_app "$localhost" "$default_lb_port" "$k" > "$clientFile" 2>&1 &
    pids+=("$!")
done

./monitor_app "$localhost" "${ports[@]}" > "./monitor_file.txt" 2>&1 &
pids+=("$!")

make clean

sleep "$k"
