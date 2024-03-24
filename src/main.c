#include <stdio.h>
#include <stdlib.h>

#include "trace_gen.h"
#include "vmm.h"

static const char* policy_name(ReplacementPolicy p) {
    switch (p) {
        case POLICY_FIFO: return "FIFO";
        case POLICY_LRU: return "LRU";
        case POLICY_CLOCK: return "Clock";
        default: return "?";
    }
}

static const char* workload_name(WorkloadType w) {
    switch (w) {
        case WORKLOAD_SEQUENTIAL: return "Sequential";
        case WORKLOAD_RANDOM: return "Random";
        case WORKLOAD_LOCALITY: return "Locality (80/20)";
        default: return "?";
    }
}

static void run_policy(const int* trace, int length, int num_pages, int num_frames, int tlb_size,
                        ReplacementPolicy policy) {
    VMM* vmm = vmm_create(num_pages, num_frames, tlb_size, policy);
    for (int i = 0; i < length; ++i) {
        vmm_access(vmm, trace[i]);
    }
    printf("  %-6s -> faults: %6ld (%.1f%%)  evictions: %6ld  TLB hit rate: %.1f%%\n",
           policy_name(policy), vmm->page_faults, vmm_fault_rate(vmm) * 100.0, vmm->evictions,
           vmm_tlb_hit_rate(vmm) * 100.0);
    vmm_destroy(vmm);
}

int main(void) {
    const int num_pages = 1000;
    const int num_frames = 100;  // 10% of the address space resident at once
    const int tlb_size = 16;
    const int trace_length = 200000;

    int* trace = (int*)malloc(sizeof(int) * (size_t)trace_length);
    if (!trace) return 1;

    printf("Virtual Memory Paging Simulator\n");
    printf("Virtual pages: %d, Physical frames: %d, TLB entries: %d, Trace length: %d\n\n",
           num_pages, num_frames, tlb_size, trace_length);

    WorkloadType workloads[] = {WORKLOAD_SEQUENTIAL, WORKLOAD_RANDOM, WORKLOAD_LOCALITY};
    for (int w = 0; w < 3; ++w) {
        generate_trace(trace, trace_length, num_pages, workloads[w], 42);
        printf("Workload: %s\n", workload_name(workloads[w]));
        run_policy(trace, trace_length, num_pages, num_frames, tlb_size, POLICY_FIFO);
        run_policy(trace, trace_length, num_pages, num_frames, tlb_size, POLICY_LRU);
        run_policy(trace, trace_length, num_pages, num_frames, tlb_size, POLICY_CLOCK);
        printf("\n");
    }

    free(trace);
    return 0;
}
