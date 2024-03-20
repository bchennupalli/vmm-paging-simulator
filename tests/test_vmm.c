#include <assert.h>
#include <stdio.h>

#include "trace_gen.h"
#include "vmm.h"

static void test_basic_access_causes_page_fault(void) {
    VMM* vmm = vmm_create(/*num_virtual_pages=*/10, /*num_frames=*/4, /*tlb_size=*/2, POLICY_FIFO);
    vmm_access(vmm, 0);
    assert(vmm->page_faults == 1);
    assert(vmm->total_accesses == 1);
    vmm_destroy(vmm);
    printf("  [PASS] first access to a page causes exactly one page fault\n");
}

static void test_repeated_access_no_extra_fault(void) {
    VMM* vmm = vmm_create(10, 4, 2, POLICY_FIFO);
    vmm_access(vmm, 5);
    vmm_access(vmm, 5);
    vmm_access(vmm, 5);
    assert(vmm->page_faults == 1);
    assert(vmm->total_accesses == 3);
    vmm_destroy(vmm);
    printf("  [PASS] repeated access to a resident page causes no additional faults\n");
}

static void test_tlb_hit_after_first_access(void) {
    VMM* vmm = vmm_create(10, 4, 4, POLICY_FIFO);
    vmm_access(vmm, 3);   // fault + TLB miss, fills TLB
    vmm_access(vmm, 3);   // should hit in TLB now
    assert(vmm->tlb_hits == 1);
    assert(vmm->tlb_misses == 1);
    vmm_destroy(vmm);
    printf("  [PASS] second access to same page hits the TLB\n");
}

static void test_eviction_when_frames_full(void) {
    VMM* vmm = vmm_create(10, /*num_frames=*/2, 2, POLICY_FIFO);
    vmm_access(vmm, 0);
    vmm_access(vmm, 1);
    assert(vmm->evictions == 0);
    vmm_access(vmm, 2);  // no free frame left -> must evict
    assert(vmm->evictions == 1);
    assert(vmm->page_faults == 3);
    vmm_destroy(vmm);
    printf("  [PASS] accessing a new page with no free frames triggers an eviction\n");
}

static void test_fifo_evicts_oldest_loaded_page(void) {
    VMM* vmm = vmm_create(10, 2, 1, POLICY_FIFO);
    vmm_access(vmm, 0);  // loaded first
    vmm_access(vmm, 1);  // loaded second
    vmm_access(vmm, 2);  // forces eviction: FIFO should evict page 0
    assert(!vmm->page_table[0].valid);
    assert(vmm->page_table[1].valid);
    assert(vmm->page_table[2].valid);
    vmm_destroy(vmm);
    printf("  [PASS] FIFO evicts the page that was loaded first, regardless of recent use\n");
}

static void test_lru_keeps_recently_used_page(void) {
    VMM* vmm = vmm_create(10, 2, 1, POLICY_LRU);
    vmm_access(vmm, 0);
    vmm_access(vmm, 1);
    vmm_access(vmm, 0);  // touch page 0 again -> page 1 is now the least recently used
    vmm_access(vmm, 2);  // forces eviction: LRU should evict page 1, not page 0
    assert(vmm->page_table[0].valid);
    assert(!vmm->page_table[1].valid);
    assert(vmm->page_table[2].valid);
    vmm_destroy(vmm);
    printf("  [PASS] LRU evicts the least-recently-used page, not the oldest-loaded one\n");
}

static void test_clock_gives_referenced_pages_a_second_chance(void) {
    // With only 2 frames, one full clock sweep clears every reference bit
    // before a second pass evicts, so recency can't matter yet (there's no
    // "already clean" page to compare against). With 3 frames there is:
    // load 0,1,2 (fills memory, all ref bits true); loading page 3 forces
    // one full sweep that clears all three bits and evicts page 0 (the one
    // the hand reaches on its second pass). That leaves pages 1 and 2 clean
    // (ref bit false) and page 3 freshly loaded (ref bit true).
    VMM* vmm = vmm_create(10, /*num_frames=*/3, 1, POLICY_CLOCK);
    vmm_access(vmm, 0);
    vmm_access(vmm, 1);
    vmm_access(vmm, 2);
    vmm_access(vmm, 3);  // forces the sweep described above; evicts page 0

    // Re-touch page 1, giving it a set reference bit while page 2 stays
    // clean from the previous sweep.
    vmm_access(vmm, 1);
    vmm_access(vmm, 4);  // forces another eviction: should skip page 1, evict page 2

    assert(!vmm->page_table[0].valid);  // evicted by the first sweep
    assert(vmm->page_table[1].valid);   // re-referenced -> given a second chance
    assert(!vmm->page_table[2].valid);  // never re-referenced -> evicted
    assert(vmm->page_table[3].valid);   // loaded most recently, untouched by eviction
    vmm_destroy(vmm);
    printf("  [PASS] Clock algorithm gives a re-referenced page a second chance before eviction\n");
}

static void test_lru_outperforms_fifo_on_locality_workload(void) {
    const int num_pages = 100;
    const int num_frames = 10;
    const int length = 5000;
    int trace[5000];
    generate_trace(trace, length, num_pages, WORKLOAD_LOCALITY, 7);

    VMM* fifo = vmm_create(num_pages, num_frames, 8, POLICY_FIFO);
    VMM* lru = vmm_create(num_pages, num_frames, 8, POLICY_LRU);
    for (int i = 0; i < length; ++i) {
        vmm_access(fifo, trace[i]);
        vmm_access(lru, trace[i]);
    }
    // On a workload with strong locality, LRU should not fault more than FIFO.
    assert(lru->page_faults <= fifo->page_faults);
    printf("  [PASS] on a locality workload, LRU faults (%ld) <= FIFO faults (%ld)\n",
           lru->page_faults, fifo->page_faults);
    vmm_destroy(fifo);
    vmm_destroy(lru);
}

static void test_trace_generator_stays_in_bounds(void) {
    int trace[1000];
    generate_trace(trace, 1000, 50, WORKLOAD_RANDOM, 1);
    for (int i = 0; i < 1000; ++i) {
        assert(trace[i] >= 0 && trace[i] < 50);
    }
    generate_trace(trace, 1000, 50, WORKLOAD_LOCALITY, 1);
    for (int i = 0; i < 1000; ++i) {
        assert(trace[i] >= 0 && trace[i] < 50);
    }
    printf("  [PASS] generated traces stay within [0, num_pages) for random and locality workloads\n");
}

int main(void) {
    printf("Running VMM tests...\n");
    test_basic_access_causes_page_fault();
    test_repeated_access_no_extra_fault();
    test_tlb_hit_after_first_access();
    test_eviction_when_frames_full();
    test_fifo_evicts_oldest_loaded_page();
    test_lru_keeps_recently_used_page();
    test_clock_gives_referenced_pages_a_second_chance();
    test_lru_outperforms_fifo_on_locality_workload();
    test_trace_generator_stays_in_bounds();
    printf("All VMM tests passed.\n");
    return 0;
}
