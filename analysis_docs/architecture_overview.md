# Architecture Overview

## 1. Repository shape

The repository has two layers:

1. **Active build path** (compiled by CMake):
   - `src/main_m3.cpp` -> target `paging_sim_m3`
   - `src/main_m4.cpp` -> target `paging_sim_m4`
   - `src/paging.h`
   - `CMakeLists.txt`
2. **Historical milestone archive** (not part of current CMake targets):
   - `milestones/M3_Linear_Demand_Paging/*`
   - `milestones/M4_MultiLevel_Paging/*`
   - `milestones/M5_Generic_N_Level_Paging/*`
   - `milestones/M6_Inverted_Page_Table/*`

## 2. High-level system model

### Milestone-3 executable (`src/main_m3.cpp`)

Implements:
- Physical RAM array (`RAM`)
- Free-frame stack allocator (`freeList`)
- Hash-based Inverted Page Table (IPT)
- TLB cache with LRU replacement
- Interactive CLI + batch mode + visualizer mode

Translation path:
1. Request `(PID, VA)` enters `Translate_With_TLB`.
2. TLB lookup checks for `(PID, VPN)` fast hit.
3. On miss, IPT hash-bucket chain lookup/insert runs.
4. PFN + offset forms physical address.
5. Store/Load reads/writes `RAM[PA]`.

### Milestone-4 executable (`src/main_m4.cpp`)

Implements:
- Two-level 32-bit paging (Page Directory -> Page Table)
- Simulated physical frame table with reverse-map owner VPN
- Global clock and frame-level LRU eviction
- Deterministic scenario run (fill, refresh one page, force eviction)

Translation path:
1. Parse VA into directory index, table index, VPN.
2. Allocate missing page table lazily.
3. If entry invalid, allocate frame (or evict LRU frame first).
4. Map entry `VPN -> frame`.
5. Update timestamp on hit.

## 3. Core data structures

1. `freeList`: stack of available frame IDs (LIFO allocator).
2. `Node` (IPT chain node): `{PID, VPN, PFN, next}`.
3. `TLBEntry`: `{PID, VPN, PFN, is_valid, timestamp}`.
4. `PageDirectory` + `PageTableEntry`: two-level translation tree.
5. `Frame` in m4: `{owner_vpn, is_free, last_access_time}` for reverse mapping + eviction.

## 4. Control boundaries and coupling

- Most logic is inside monolithic `.cpp` files.
- Heavy global state:
  - `System_IPT`, `System_TLB`, `Global_System_Clock`, `RAM`, `physical_memory` (m3)
  - `root_directory`, `ram[]`, `global_clock` (m4)
- CLI, simulation logic, and data structures are tightly coupled (no clear library boundary).

Recent local improvement:
- Introduced reusable components:
  - `src/tlb_cache.h` (TLB cache behavior)
  - `src/frame_lru.h` (frame scan helpers for allocation/eviction)

## 5. Build and execution architecture

- CMake defines only two executables.
- Existing shell-based smoke test (`tests/test_smoke.sh`) assumes Unix shell and `./build/...` binaries.
- On this local machine, `cmake` is unavailable, so runtime verification is currently environment-blocked.

## 6. Architectural summary

The project demonstrates good educational progression of paging concepts and includes useful visualization hooks, but production-grade maintainability is limited by monolithic structure, global mutable state, and mixed-quality artifacts across active and archival paths.
