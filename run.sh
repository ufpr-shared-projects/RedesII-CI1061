#!/bin/bash

localhost=127.0.0.1
default_lb_port=8080

make

read -rp "How many servers should run? (N) " n
read -rp "How many clients should run? (M) " m
read -rp "For how much time the clients should run? (K) " k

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

# Load balancer should run here, then the script will work!
# Without the load balancer the client tries to talk on 8080, where there is no one listening

for ((i = 1; i <= m; i++)); do
    clientFile="./client$i.txt"

    ./client_app "$localhost" "$default_lb_port" "$k" > "$clientFile" 2>&1 &
    pids+=("$!")
done

./monitor_app "$localhost" "${ports[@]}" > "./lb_file.txt" 2>&1 &
pids+=("$!")

make clean

sleep "$k"
