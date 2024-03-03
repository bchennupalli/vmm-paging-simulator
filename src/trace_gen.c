#include "trace_gen.h"

#include <stdlib.h>

void generate_trace(int* trace, int length, int num_pages, WorkloadType type, unsigned seed) {
    srand(seed);

    int hot_pages = num_pages / 5;
    if (hot_pages < 1) hot_pages = 1;

    for (int i = 0; i < length; ++i) {
        switch (type) {
            case WORKLOAD_SEQUENTIAL:
                trace[i] = i % num_pages;
                break;
            case WORKLOAD_RANDOM:
                trace[i] = rand() % num_pages;
                break;
            case WORKLOAD_LOCALITY:
            default:
                if (rand() % 100 < 80) {
                    trace[i] = rand() % hot_pages;
                } else {
                    trace[i] = hot_pages + rand() % (num_pages - hot_pages);
                }
                break;
        }
    }
}
