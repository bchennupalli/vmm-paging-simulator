#ifndef VMM_H
#define VMM_H

#include <stdbool.h>

typedef enum {
    POLICY_FIFO,
    POLICY_LRU,
    POLICY_CLOCK
} ReplacementPolicy;

typedef struct {
    bool valid;
    int frame;
    bool referenced;
    long last_access;
} PageTableEntry;

typedef struct {
    bool valid;
    int virtual_page;
    int frame;
    long last_access;
} TLBEntry;

typedef struct {
    PageTableEntry* page_table;
    int num_virtual_pages;
    int* frame_owner;
    int num_frames;
    ReplacementPolicy policy;
    int* fifo_order;
    int fifo_head;
    int fifo_count;
    int clock_hand;
    TLBEntry* tlb;
    int tlb_size;
    long logical_clock;
    long total_accesses;
    long page_faults;
    long tlb_hits;
    long tlb_misses;
    long evictions;
} VMM;

VMM* vmm_create(int num_virtual_pages, int num_frames, int tlb_size, ReplacementPolicy policy);
void vmm_destroy(VMM* vmm);
int vmm_access(VMM* vmm, int virtual_page);
void vmm_reset_stats(VMM* vmm);
double vmm_tlb_hit_rate(const VMM* vmm);
double vmm_fault_rate(const VMM* vmm);

#endif
