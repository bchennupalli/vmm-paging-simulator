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
    PageTableEntry* page_table;
    int num_virtual_pages;
    int* frame_owner;
    int num_frames;
    ReplacementPolicy policy;
    long logical_clock;
} VMM;

VMM* vmm_create(int num_virtual_pages, int num_frames, int tlb_size, ReplacementPolicy policy);
void vmm_destroy(VMM* vmm);
int vmm_access(VMM* vmm, int virtual_page);

#endif
