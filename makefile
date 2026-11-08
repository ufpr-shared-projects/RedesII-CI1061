CC      := gcc
DEBUG   ?= 0
CFLAGS  := -std=c2x -D_POSIX_C_SOURCE=200809L -Wall -Wextra -fopenmp -O2 -g -MMD -MP -DDEBUG_BUILD=$(DEBUG)
LDFLAGS := -fopenmp

BUILD_DIR  := build

SHARED_SRCS  := $(wildcard sharedLibs/*.c)

SERVER_SRCS  := $(wildcard server/*.c) $(SHARED_SRCS)
SERVER_OBJS  := $(SERVER_SRCS:%.c=$(BUILD_DIR)/%.o)

MONITOR_SRCS := $(wildcard monitoring/*.c) $(SHARED_SRCS)
MONITOR_OBJS := $(MONITOR_SRCS:%.c=$(BUILD_DIR)/%.o)

CLIENT_SRCS  := $(wildcard client/*.c) $(SHARED_SRCS)
CLIENT_OBJS  := $(CLIENT_SRCS:%.c=$(BUILD_DIR)/%.o)

LB_SRCS      := $(wildcard loadBalancer/*.c) $(SHARED_SRCS)
LB_OBJS      := $(LB_SRCS:%.c=$(BUILD_DIR)/%.o)

DEPS := $(sort $(SERVER_OBJS:.o=.d) $(MONITOR_OBJS:.o=.d) $(CLIENT_OBJS:.o=.d) $(LB_OBJS:.o=.d))

.PHONY: all debug clean run

all: server_app monitor_app client_app load_balancer_app

debug:
	$(MAKE) clean
	$(MAKE) DEBUG=1

server_app: $(SERVER_OBJS)
	$(CC) $(SERVER_OBJS) -o $@ $(LDFLAGS)

monitor_app: $(MONITOR_OBJS)
	$(CC) $(MONITOR_OBJS) -o $@ $(LDFLAGS)

client_app: $(CLIENT_OBJS)
	$(CC) $(CLIENT_OBJS) -o $@ $(LDFLAGS)

load_balancer_app: $(LB_OBJS)
	$(CC) $(LB_OBJS) -o $@ $(LDFLAGS)

$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

run: server_app
	./server_app $(PORT)

clean:
	rm -rf $(BUILD_DIR) server_app monitor_app client_app load_balancer_app

purge: clean
	rm -f *.txt

-include $(DEPS)