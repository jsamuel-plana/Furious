# Furious: futures and a thread pool in C
#
#   make         build the static library, build/libfurious.a
#   make clean   remove the build directory

CC      ?= cc
AR      ?= ar
CFLAGS  ?= -O2 -g
CFLAGS  += -std=c11 -Wall -Wextra -pthread

BUILD := build
LIB   := $(BUILD)/libfurious.a
SRCS  := future.c task.c
OBJS  := $(SRCS:%.c=$(BUILD)/%.o)
DEPS  := $(OBJS:.o=.d)

.PHONY: all clean

all: $(LIB)

$(LIB): $(OBJS)
	$(AR) rcs $@ $^

# -MMD -MP records header dependencies, so editing a header rebuilds its users
$(BUILD)/%.o: %.c | $(BUILD)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

$(BUILD):
	mkdir -p $@

clean:
	rm -rf $(BUILD)

-include $(DEPS)
