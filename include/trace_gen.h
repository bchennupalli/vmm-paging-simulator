#ifndef TRACE_GEN_H
#define TRACE_GEN_H

typedef enum {
    WORKLOAD_SEQUENTIAL,
    WORKLOAD_RANDOM
} WorkloadType;

void generate_trace(int* trace, int length, int num_pages, WorkloadType type, unsigned seed);

#endif
