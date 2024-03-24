#include "vmm.h"

#include <stdlib.h>
#include <string.h>

VMM* vmm_create(int num_virtual_pages, int num_frames, int tlb_size, ReplacementPolicy policy) {
    VMM* vmm = (VMM*)calloc(1, sizeof(VMM));
    if (!vmm) return NULL;

    vmm->num_virtual_pages = num_virtual_pages;
    vmm->num_frames = num_frames;
    vmm->tlb_size = tlb_size;
    vmm->policy = policy;
    vmm->logical_clock = 0;

    vmm->page_table = (PageTableEntry*)calloc((size_t)num_virtual_pages, sizeof(PageTableEntry));
    vmm->frame_owner = (int*)malloc(sizeof(int) * (size_t)num_frames);
    for (int i = 0; i < num_frames; ++i) vmm->frame_owner[i] = -1;

    vmm->fifo_order = (int*)malloc(sizeof(int) * (size_t)num_frames);
    vmm->fifo_head = 0;
    vmm->fifo_count = 0;

    vmm->clock_hand = 0;

    vmm->tlb = (TLBEntry*)calloc((size_t)tlb_size, sizeof(TLBEntry));

    return vmm;
}

void vmm_destroy(VMM* vmm) {
    if (!vmm) return;
    free(vmm->page_table);
    free(vmm->frame_owner);
    free(vmm->fifo_order);
    free(vmm->tlb);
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

// ---- TLB helpers ----

static int tlb_lookup(VMM* vmm, int virtual_page) {
    for (int i = 0; i < vmm->tlb_size; ++i) {
        if (vmm->tlb[i].valid && vmm->tlb[i].virtual_page == virtual_page) {
            return i;
        }
    }
    return -1;
}

static void tlb_insert(VMM* vmm, int virtual_page, int frame) {
    // Prefer an empty slot; otherwise evict the least-recently-used entry.
    int victim = -1;
    for (int i = 0; i < vmm->tlb_size; ++i) {
        if (!vmm->tlb[i].valid) {
            victim = i;
            break;
        }
    }
    if (victim == -1) {
        long oldest = vmm->tlb[0].last_access;
        victim = 0;
        for (int i = 1; i < vmm->tlb_size; ++i) {
            if (vmm->tlb[i].last_access < oldest) {
                oldest = vmm->tlb[i].last_access;
                victim = i;
            }
        }
    }
    vmm->tlb[victim].valid = true;
    vmm->tlb[victim].virtual_page = virtual_page;
    vmm->tlb[victim].frame = frame;
    vmm->tlb[victim].last_access = vmm->logical_clock;
}

// Invalidates any TLB entry pointing at `virtual_page` (used when a page is
// evicted from physical memory, so a stale translation isn't served).
static void tlb_invalidate_page(VMM* vmm, int virtual_page) {
    for (int i = 0; i < vmm->tlb_size; ++i) {
        if (vmm->tlb[i].valid && vmm->tlb[i].virtual_page == virtual_page) {
            vmm->tlb[i].valid = false;
        }
    }
}

// ---- Replacement policies: each returns the frame index to evict ----

static int evict_fifo(VMM* vmm) {
    int frame = vmm->fifo_order[vmm->fifo_head];
    vmm->fifo_head = (vmm->fifo_head + 1) % vmm->num_frames;
    vmm->fifo_count--;
    return frame;
}

static int evict_lru(VMM* vmm) {
    int victim_frame = 0;
    long oldest = -1;
    for (int f = 0; f < vmm->num_frames; ++f) {
        int vp = vmm->frame_owner[f];
        if (vp == -1) continue;
        long t = vmm->page_table[vp].last_access;
        if (oldest == -1 || t < oldest) {
            oldest = t;
            victim_frame = f;
        }
    }
    return victim_frame;
}

// Second-chance clock: sweep frames; if referenced, clear the bit and move
// on; the first frame found with referenced == false is evicted.
static int evict_clock(VMM* vmm) {
    while (true) {
        int frame = vmm->clock_hand;
        int vp = vmm->frame_owner[frame];
        vmm->clock_hand = (vmm->clock_hand + 1) % vmm->num_frames;

        if (vp == -1) continue;  // Shouldn't happen when called (frames full).

        if (vmm->page_table[vp].referenced) {
            vmm->page_table[vp].referenced = false;
            continue;
        }
        return frame;
    }
}

static int pick_free_frame(VMM* vmm) {
    for (int f = 0; f < vmm->num_frames; ++f) {
        if (vmm->frame_owner[f] == -1) return f;
    }
    return -1;
}

static void load_page_into_frame(VMM* vmm, int virtual_page, int frame) {
    vmm->frame_owner[frame] = virtual_page;
    vmm->page_table[virtual_page].valid = true;
    vmm->page_table[virtual_page].frame = frame;
    vmm->page_table[virtual_page].referenced = true;
    vmm->page_table[virtual_page].last_access = vmm->logical_clock;

    if (vmm->policy == POLICY_FIFO) {
        vmm->fifo_order[(vmm->fifo_head + vmm->fifo_count) % vmm->num_frames] = frame;
        vmm->fifo_count++;
    }
}

int vmm_access(VMM* vmm, int virtual_page) {
    vmm->total_accesses++;
    vmm->logical_clock++;

    int tlb_idx = tlb_lookup(vmm, virtual_page);
    if (tlb_idx != -1) {
        vmm->tlb_hits++;
        vmm->tlb[tlb_idx].last_access = vmm->logical_clock;
        vmm->page_table[virtual_page].referenced = true;
        vmm->page_table[virtual_page].last_access = vmm->logical_clock;
        return vmm->tlb[tlb_idx].frame;
    }
    vmm->tlb_misses++;

    PageTableEntry* pte = &vmm->page_table[virtual_page];
    if (pte->valid) {
        pte->referenced = true;
        pte->last_access = vmm->logical_clock;
        tlb_insert(vmm, virtual_page, pte->frame);
        return pte->frame;
    }

    // Page fault: bring the page in, evicting if physical memory is full.
    vmm->page_faults++;

    int frame = pick_free_frame(vmm);
    if (frame == -1) {
        int victim_frame;
        switch (vmm->policy) {
            case POLICY_FIFO: victim_frame = evict_fifo(vmm); break;
            case POLICY_LRU: victim_frame = evict_lru(vmm); break;
            case POLICY_CLOCK: victim_frame = evict_clock(vmm); break;
            default: victim_frame = evict_fifo(vmm); break;
        }
        int evicted_vp = vmm->frame_owner[victim_frame];
        vmm->page_table[evicted_vp].valid = false;
        tlb_invalidate_page(vmm, evicted_vp);
        vmm->frame_owner[victim_frame] = -1;
        vmm->evictions++;
        frame = victim_frame;
    }

    load_page_into_frame(vmm, virtual_page, frame);
    tlb_insert(vmm, virtual_page, frame);
    return frame;
}
