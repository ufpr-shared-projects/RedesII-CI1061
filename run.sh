#!/bin/bash

localhost=127.0.0.1
default_lb_port=9090

make purge
make

read -rp "How many servers should run? (N) " n
read -rp "How many clients should run? (M) " m
read -rp "For how much time the clients should run? (K) " k
read -rp "Which load balancing policy should be used? (r)ound robin or (l)east connections? " policy

ports=()
pids=()
client_pids=()  ##!!!!!!!

cleanup() {          ##!!!!!!!##!!!!!!!
    if ((${#pids[@]})); then
        kill "${pids[@]}" 2>/dev/null
        wait "${pids[@]}" 2>/dev/null
    fi
}

trap cleanup EXIT # Kills every process on the exit

pkill -f server_app  # Redundant just as a safeguard (kill not bounded solely by port connection)

for ((i = 1; i <= n; i++)); do
    port=$((3000 + i))

    outFile="./temp $port.txt"

    ./server_app "$port" > "$outFile" 2>&1 &
    pids+=("$!")

    ports+=("$port")
done

table_file="server_table.txt"
rm -f "$table_file"

# 1. Write header: max_servers (N), active_servers (N), total_connections (0)
echo "$n|$n|0" >> "$table_file"

# 2. Write a server_info line for each server
for ((i = 0; i < n; i++)); do
    srv_port="${ports[$i]}"
    srv_id=$((i + 1))

    # active_connections|id|sockfd|status|ip|port
    echo "0|$srv_id|-1|1|$localhost|$srv_port" >> "$table_file"
done

./load_balancer_app -a "$policy" -s "$n" -p "$default_lb_port" > "./lb_file.txt" &
pids+=("$!")

# Giving LB some time to init
sleep 1

for ((i = 1; i <= m; i++)); do
    clientFile="./client$i.txt"

    ./client_app "$localhost" "$default_lb_port" "$k" > "$clientFile" 2>&1 &
    pid="$!"
    pids+=("$pid")
    client_pids+=("$pid")  ##!!!!!!!##!!!!!!!##!!!!!!!
done

./monitor_app "$localhost" "${ports[@]}" > "./monitor_file.txt" 2>&1 &
pids+=("$!")

# Wait until all client processes complete their requests
if ((${#client_pids[@]})); then ##!!!!!!!##!!!!!!!##!!!!!!!
    wait "${client_pids[@]}"
fi

make clean
