# Virtual Memory Paging Simulator

A C simulator for demand paging: a page table, a small TLB, and three page
replacement algorithms (FIFO, LRU, Clock/second-chance), driven by
synthetic memory access traces.

## Architecture

```
vmm_access(vmm, virtual_page)
  -> TLB lookup (hit: return frame immediately)
  -> page table lookup (valid: fill TLB, return frame)
  -> page fault:
       - free frame available? load directly
       - otherwise evict via the configured policy (FIFO / LRU / Clock),
         invalidate any TLB entry for the evicted page, then load
```

- **Page table** (`vmm.h`/`vmm.c`): one entry per virtual page — valid bit,
  resident frame, a reference bit (for Clock), and a logical timestamp
  (for LRU).
- **TLB**: small, fully-associative, LRU-managed cache of recent
  translations, invalidated per-page on eviction so it never serves a stale
  frame.
- **Replacement policies**:
  - **FIFO** — evicts whichever resident page was loaded first.
  - **LRU** — evicts the page with the oldest last-access timestamp.
  - **Clock (second-chance)** — sweeps frames; a page with its reference
    bit set gets the bit cleared and a reprieve; the first page found with
    the bit already clear is evicted.
- **Trace generator** (`trace_gen.h`/`trace_gen.c`): sequential, uniformly
  random, and 80/20 locality (80% of accesses hit a hot 20% of pages)
  workloads, so the algorithms can be compared under different access
  patterns.

## Build & test

```sh
make test    # 9 unit tests covering faults, TLB, and all three policies
make bench   # runs all three policies over all three workload types
```

No external dependencies — a C11 compiler is all that's needed.

## Benchmark (measured locally)

1000 virtual pages, 100 physical frames (10% resident), 16-entry TLB,
200,000-access trace:

```
Workload: Sequential   -> all three policies: 100.0% faults (no reuse to exploit)
Workload: Random       -> all three policies: ~90.0% faults (~= 1 - frames/pages, as expected)
Workload: Locality (80/20):
  FIFO  -> 70.2% faults
  LRU   -> 68.7% faults   (~2% relative reduction vs. FIFO)
  Clock -> 69.4% faults   (between FIFO and LRU, as expected: it approximates
                            LRU cheaply instead of tracking exact recency)
```

Run `make bench` to reproduce. The gap between policies only shows up under
a workload with real locality — with no reuse (sequential) or no structure
(uniform random), no replacement policy can do better than any other.

## Tests

`tests/test_vmm.c` covers: first-access faulting, no extra faults on repeat
access, TLB hit after first access, eviction only when frames are full,
FIFO evicting the oldest-loaded page, LRU evicting the least-recently-used
page (not the oldest-loaded one), Clock giving a re-referenced page a second
chance before eviction, LRU never faulting more than FIFO on a locality
workload, and the trace generator staying within bounds.
