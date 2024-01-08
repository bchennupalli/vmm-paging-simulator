CC := cc
CFLAGS := -std=c11 -O2 -Wall -Wextra -Iinclude
BUILD := build

.PHONY: all clean

all:
	@echo "Virtual memory simulator scaffold"

clean:
	rm -rf $(BUILD)
