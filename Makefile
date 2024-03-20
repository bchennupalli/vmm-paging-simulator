CC := cc
CFLAGS := -std=c11 -O2 -Wall -Wextra -Iinclude
BUILD := build

.PHONY: all bench test clean

all: bench

bench: $(BUILD)/bench
	./$(BUILD)/bench

test: $(BUILD)/test_vmm
	./$(BUILD)/test_vmm

$(BUILD)/bench: src/main.c src/vmm.c src/trace_gen.c include/vmm.h include/trace_gen.h | $(BUILD)
	$(CC) $(CFLAGS) src/main.c src/vmm.c src/trace_gen.c -o $@

$(BUILD)/test_vmm: tests/test_vmm.c src/vmm.c src/trace_gen.c include/vmm.h include/trace_gen.h | $(BUILD)
	$(CC) $(CFLAGS) tests/test_vmm.c src/vmm.c src/trace_gen.c -o $@

$(BUILD)/vmm.o: src/vmm.c include/vmm.h | $(BUILD)
	$(CC) $(CFLAGS) -c src/vmm.c -o $@

$(BUILD)/trace_gen.o: src/trace_gen.c include/trace_gen.h | $(BUILD)
	$(CC) $(CFLAGS) -c src/trace_gen.c -o $@

$(BUILD):
	mkdir -p $(BUILD)

clean:
	rm -rf $(BUILD)
