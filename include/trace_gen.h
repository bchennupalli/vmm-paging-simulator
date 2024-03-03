#ifndef TRACE_GEN_H
#define TRACE_GEN_H

typedef enum {
    WORKLOAD_SEQUENTIAL,  // strictly increasing page numbers (wraps around)
    WORKLOAD_RANDOM,      // uniformly random page numbers
    WORKLOAD_LOCALITY     // 80% of accesses hit a small "hot" 20% of pages
} WorkloadType;

// Fills `trace` with `length` virtual page numbers in [0, num_pages) drawn
// from the given workload shape. `seed` makes runs reproducible.
void generate_trace(int* trace, int length, int num_pages, WorkloadType type, unsigned seed);

#endif  // TRACE_GEN_H
