# ---- Configuration -----------------------------------------------------------
CC      := gcc
CFLAGS  := -std=c2x -D_POSIX_C_SOURCE=200809L -Wall -Wextra -g -MMD -MP
LDFLAGS :=

TARGET     := server_app
BUILD_DIR  := build

SRC_DIRS   := server sharedLibs
SRCS       := $(wildcard $(addsuffix /*.c,$(SRC_DIRS)))
OBJS       := $(SRCS:%.c=$(BUILD_DIR)/%.o)
DEPS       := $(OBJS:.o=.d)

# ---- Rules -------------------------------------------------------------------
.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $@ $(LDFLAGS)

$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET) $(PORT)

clean:
	rm -rf $(BUILD_DIR) $(TARGET)

-include $(DEPS)
