# Code Walkthrough

## Scope covered

Reviewed modules:
- Root: `README.md`, `CMakeLists.txt`, `.gitignore`, `analyze_repo.sh`
- Active code: `src/paging.h`, `src/main_m3.cpp`, `src/main_m4.cpp`
- Extracted modules: `src/tlb_cache.h`, `src/frame_lru.h`
- Test harness: `tests/test_smoke.sh`
- Archive: all files under `milestones/M3..M6`
- Docs: all files under `docs/`

Excluded as non-source artifacts:
- `main` (compiled binary)
- `repo_analysis.txt` (large generated analysis artifact)

---

## 1. `src/paging.h`

Defines 32-bit paging constants and tree structures:
1. `PAGE_SIZE`, `DIR_SHIFT`, `TABLE_SHIFT`
2. `PageTableEntry` with `{frame_number, valid, last_access_time}`
3. `PageTable` fixed array of 1024 entries
4. `PageDirectory` fixed array of 1024 pointers to page tables, initialized to `nullptr`

Used directly by `main_m4.cpp`.

---

## 2. `src/main_m3.cpp` (IPT + TLB simulator)

### Section walkthrough

1. **Config and globals**
   - Memory/page constants, table sizes, `ERR_PAGE_FAULT`
   - Global RAM buffer, free-frame allocator, global clock

2. **Physical frame allocator**
   - `init_free_list` pushes all frames into a stack
   - `allocate_frame` pops one frame or fails with `-1`

3. **Inverted Page Table (slow path)**
   - Hash key: `(PID ^ VPN) % TABLE_SIZE`
   - Collision handling: linked-list chaining
   - `Translate_Inverted`: lookup -> allocate on miss -> return PA

4. **TLB (fast path)**
   - TLB behavior moved into `src/tlb_cache.h`
   - Lookup/update/reset/print now moduleized and reused from main

5. **Translation manager**
   - `Translate_With_TLB` orchestrates fast/slow paths
   - Updates hit/miss counters

6. **Visualizer + CLI**
   - `Visualize_Translation` prints hash-chain traversal
   - Batch mode writes `input_tlb.txt` then replays operations
   - Interactive menu for Store/Load/Visualize

### Notable behavior

- Visualizer calls `TLB_Lookup` directly, which mutates LRU timestamps.
- Global clock increments on TLB hit but not consistently on all accesses.

---

## 3. `src/main_m4.cpp` (multi-level paging + frame LRU)

### Section walkthrough

1. **Frame table**
   - `Frame { owner_vpn, is_free, last_access_time }`
   - Physical frame metadata used for reverse-map invalidation and LRU victim selection

2. **Eviction logic**
   - `evict_lru` uses helper from `src/frame_lru.h` to find victim
   - Uses `owner_vpn` to find old PTE and invalidate it

3. **Allocation logic**
   - `allocate_frame` uses helper from `src/frame_lru.h` for free-frame check, then evicts LRU

4. **Address translation**
   - Splits VA into dir/table indexes and VPN
   - Lazy-allocates page tables
   - MISS path allocates frame and maps entry
   - HIT path refreshes frame timestamp

5. **Program scenario**
   - Fills 64 frames
   - Touches VPN 0 to refresh recency
   - Accesses VPN 64 to force one eviction

---

## 4. Root/build/test scripts

1. `CMakeLists.txt`
   - Minimal build setup, 2 executable targets

2. `tests/test_smoke.sh`
   - Unix shell script that runs both binaries from `./build`
   - Not currently cross-platform

3. `analyze_repo.sh`
   - Linux/WSL-oriented repository inspection helper

---

## 5. Milestone archive walkthrough

1. **M3_Linear_Demand_Paging**
   - Single-level page table + demand paging + basic RAM store/load

2. **M4_MultiLevel_Paging**
   - 2-level paging concepts with visualizer-focused workflow

3. **M5_Generic_N_Level_Paging**
   - Generic 64-bit N-level table walk (iterative + recursive paths)

4. **M6_Inverted_Page_Table**
   - Standalone IPT implementation with collision visualizer

These milestones are educational snapshots and provide historical context for design evolution.
