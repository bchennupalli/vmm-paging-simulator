#include "trace_gen.h"

#include <stdlib.h>

void generate_trace(int* trace, int length, int num_pages, WorkloadType type, unsigned seed) {
    srand(seed);
    for (int i = 0; i < length; ++i) {
        if (type == WORKLOAD_RANDOM) {
            trace[i] = rand() % num_pages;
        } else {
            trace[i] = i % num_pages;
        }
    }
}
