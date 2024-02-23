#include "trace_gen.h"

void generate_trace(int* trace, int length, int num_pages, WorkloadType type, unsigned seed) {
    (void)type;
    (void)seed;
    for (int i = 0; i < length; ++i) {
        trace[i] = i % num_pages;
    }
}
