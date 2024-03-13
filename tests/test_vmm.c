#include <assert.h>
#include <stdio.h>

#include "vmm.h"

static void test_first_access_faults(void) {
    VMM* vmm = vmm_create(10, 4, 2, POLICY_FIFO);
    assert(vmm_access(vmm, 0) == 0);
    assert(vmm->page_faults == 1);
    assert(vmm->total_accesses == 1);
    vmm_destroy(vmm);
}

static void test_resident_page_does_not_fault_again(void) {
    VMM* vmm = vmm_create(10, 4, 2, POLICY_FIFO);
    vmm_access(vmm, 5);
    vmm_access(vmm, 5);
    assert(vmm->page_faults == 1);
    vmm_destroy(vmm);
}

static void test_second_access_hits_tlb(void) {
    VMM* vmm = vmm_create(10, 4, 4, POLICY_FIFO);
    vmm_access(vmm, 3);
    vmm_access(vmm, 3);
    assert(vmm->tlb_hits == 1);
    assert(vmm->tlb_misses == 1);
    vmm_destroy(vmm);
}

static void test_full_memory_evicts(void) {
    VMM* vmm = vmm_create(10, 2, 2, POLICY_FIFO);
    vmm_access(vmm, 0);
    vmm_access(vmm, 1);
    vmm_access(vmm, 2);
    assert(vmm->evictions == 1);
    vmm_destroy(vmm);
}

int main(void) {
    test_first_access_faults();
    test_resident_page_does_not_fault_again();
    test_second_access_hits_tlb();
    test_full_memory_evicts();
    printf("Basic VMM tests passed.\n");
    return 0;
}
