# INSTRUCTIONS

## Running manually

```
./generate_table.sh     (Having a table written beforehand is a prerequisite)
./server_app 3001
./load_balancer_app -a r -s 1 -p 9090
./client_app 127.0.0.1 9090 25
./monitor_app 127.0.0.1 3001 ...
```

## Killing execution and ports

```
ss -tulpn | grep <port>>
pkill -f <exec_name>     
pkill -f server_app       (can be used to kill all servers during exec)
```
