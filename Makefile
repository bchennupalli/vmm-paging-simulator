CC := cc
CFLAGS := -std=c11 -O2 -Wall -Wextra -Iinclude
BUILD := build

.PHONY: all clean

all: $(BUILD)/vmm.o

$(BUILD)/vmm.o: src/vmm.c include/vmm.h | $(BUILD)
	$(CC) $(CFLAGS) -c src/vmm.c -o $@

$(BUILD):
	mkdir -p $(BUILD)

clean:
	rm -rf $(BUILD)
