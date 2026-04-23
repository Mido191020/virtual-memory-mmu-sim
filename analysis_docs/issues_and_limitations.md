# Issues and Limitations

## Correctness and behavior risks

1. **TLB recency clock inconsistency in `src/main_m3.cpp`**
   - `Global_System_Clock` increments on TLB hits inside `TLB_Lookup`, but not consistently on all accesses.
   - LRU ordering can become inaccurate under miss-heavy traces.

2. **Visualizer mutates runtime state in `src/main_m3.cpp`**
   - `Visualize_Translation` calls `TLB_Lookup`, which updates timestamps.
   - A debug action changes replacement behavior.

3. **No physical page replacement in IPT flow (`src/main_m3.cpp`)**
   - Out-of-memory returns `ERR_PAGE_FAULT`; no frame eviction strategy.
   - Limits long-run simulation realism.

4. **Timestamp field duplication ambiguity**
   - `PageTableEntry.last_access_time` exists in `src/paging.h` but frame-level timestamps drive m4 LRU.
   - Increases conceptual ambiguity.

## Architecture and maintainability

1. **Monolithic files**
   - Translation logic, CLI, visualization, and state management are combined.

2. **Raw pointers and no lifecycle cleanup**
   - Page tables and IPT nodes are heap-allocated with no teardown.

3. **Naming drift**
   - Typos (`is_vaild`, `Timestampe`) and milestone naming mismatch (`main_m3` now includes IPT+TLB).

4. **Archive vs active path confusion**
   - Milestone archive and active `src/` both carry overlapping concepts.

## Tooling and portability

1. **Build dependency gap on this machine**
   - `cmake` is not installed; local build is blocked.

2. **Unix-only test harness**
   - `tests/test_smoke.sh` expects bash and Unix path style.

3. **ANSI escape sequences**
   - Colored output may not render consistently across terminals.

## Repository hygiene

1. **Compiled binary tracked (`main`)**
   - Non-source artifact is committed.

2. **Generated analysis artifact tracked (`repo_analysis.txt`)**
   - Large file likely not part of core runtime logic.

3. **`.gitignore` inconsistency**
   - Ignores `analyze_repo.sh` while file exists in repository.

## Documentation quality gaps

1. **`docs/TLB_IMPLEMENTATION.md` is malformed**
   - Mixed shell snippet fragments and broken markdown structure.

2. **Current docs under-specify active-vs-archive boundaries**
   - Users may not know which code path is canonical.

## Resolved in local branch (`improvements/local-exploration`)

1. **TLB clock semantics (m3)**
   - Fixed by advancing access clock once per request in `Translate_With_TLB`.

2. **Visualizer mutating LRU state (m3)**
   - Fixed by adding non-mutating lookup mode and using it in `Visualize_Translation`.

3. **Missing `<cstdint>` include (m4)**
   - Fixed for portable `uint32_t` compilation with local `g++`.
