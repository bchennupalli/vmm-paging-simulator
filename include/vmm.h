#ifndef VMM_H
#define VMM_H

#include <stdbool.h>
#include <stddef.h>

typedef enum {
    POLICY_FIFO,
    POLICY_LRU,
    POLICY_CLOCK
} ReplacementPolicy;

typedef struct {
    bool valid;
    int frame;         // physical frame number this page maps to, if valid
    bool referenced;   // used by the Clock algorithm
    long last_access;  // logical timestamp, used by LRU
} PageTableEntry;

typedef struct {
    bool valid;
    int virtual_page;
    int frame;
    long last_access;  // for LRU eviction within the TLB itself
} TLBEntry;

typedef struct {
    // Page table: one entry per virtual page.
    PageTableEntry* page_table;
    int num_virtual_pages;

    // Physical memory: which virtual page (or -1) occupies each frame.
    int* frame_owner;
    int num_frames;

    ReplacementPolicy policy;

    // FIFO bookkeeping: circular buffer of frame indices in load order.
    int* fifo_order;
    int fifo_head;
    int fifo_count;

    // Clock bookkeeping.
    int clock_hand;

    // TLB: small, fully-associative, LRU-managed.
    TLBEntry* tlb;
    int tlb_size;

    long logical_clock;

    // Stats.
    long total_accesses;
    long page_faults;
    long tlb_hits;
    long tlb_misses;
    long evictions;
} VMM;

// Creates a simulator with `num_virtual_pages` addressable pages, backed by
// only `num_frames` physical frames (num_frames < num_virtual_pages to force
// demand paging), a TLB with `tlb_size` entries, and the given replacement
// policy for when a page fault requires eviction.
VMM* vmm_create(int num_virtual_pages, int num_frames, int tlb_size, ReplacementPolicy policy);
void vmm_destroy(VMM* vmm);

// Simulates a single memory access to `virtual_page`. Returns the physical
// frame the access resolved to. Updates TLB/page-fault/eviction stats.
int vmm_access(VMM* vmm, int virtual_page);

void vmm_reset_stats(VMM* vmm);

double vmm_tlb_hit_rate(const VMM* vmm);
double vmm_fault_rate(const VMM* vmm);

#endif  // VMM_H
