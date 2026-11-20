localhost=127.0.0.1
default_lb_port=9090

read -rp "How many servers should run? (N) " n

ports=()

for ((i = 1; i <= n; i++)); do
    port=$((3000 + i))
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