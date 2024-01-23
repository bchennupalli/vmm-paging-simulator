#include "vmm.h"

#include <stdlib.h>

VMM* vmm_create(int num_virtual_pages, int num_frames, int tlb_size, ReplacementPolicy policy) {
    (void)tlb_size;
    VMM* vmm = (VMM*)calloc(1, sizeof(VMM));
    if (!vmm) return NULL;

    vmm->num_virtual_pages = num_virtual_pages;
    vmm->num_frames = num_frames;
    vmm->policy = policy;
    vmm->page_table = (PageTableEntry*)calloc((size_t)num_virtual_pages, sizeof(PageTableEntry));
    vmm->frame_owner = (int*)malloc(sizeof(int) * (size_t)num_frames);
    for (int i = 0; i < num_frames; ++i) vmm->frame_owner[i] = -1;
    return vmm;
}

void vmm_destroy(VMM* vmm) {
    if (!vmm) return;
    free(vmm->page_table);
    free(vmm->frame_owner);
    free(vmm);
}

void vmm_reset_stats(VMM* vmm) {
    vmm->total_accesses = 0;
    vmm->page_faults = 0;
    vmm->tlb_hits = 0;
    vmm->tlb_misses = 0;
    vmm->evictions = 0;
}

double vmm_tlb_hit_rate(const VMM* vmm) {
    if (vmm->total_accesses == 0) return 0.0;
    return (double)vmm->tlb_hits / (double)vmm->total_accesses;
}

double vmm_fault_rate(const VMM* vmm) {
    if (vmm->total_accesses == 0) return 0.0;
    return (double)vmm->page_faults / (double)vmm->total_accesses;
}

static int pick_free_frame(VMM* vmm) {
    for (int frame = 0; frame < vmm->num_frames; ++frame) {
        if (vmm->frame_owner[frame] == -1) return frame;
    }
    return -1;
}

int vmm_access(VMM* vmm, int virtual_page) {
    vmm->total_accesses++;
    vmm->logical_clock++;
    PageTableEntry* pte = &vmm->page_table[virtual_page];
    if (pte->valid) return pte->frame;

    vmm->page_faults++;

    int frame = pick_free_frame(vmm);
    if (frame == -1) return -1;

    vmm->frame_owner[frame] = virtual_page;
    pte->valid = true;
    pte->frame = frame;
    return frame;
}
