# Improvement Ideas (Raw Backlog)

## Architecture

1. Split simulator core into reusable library modules:
   - `core/physical_memory`
   - `core/tlb`
   - `core/ipt`
   - `core/multi_level_paging`
2. Keep CLI apps as thin wrappers over core APIs.
3. Add explicit config objects (remove global mutable state where possible).

## Correctness and semantics

1. Introduce monotonic access clock update policy on every memory request.
2. Separate non-mutating `peek` operations for visualizers.
3. Add physical memory replacement in IPT path (clock/LRU/FIFO selectable).
4. Add invariants/assertions around PFN ranges and table validity.

## Features

1. Add trace replay mode from user-supplied input files.
2. Add stats dashboard:
   - TLB hit ratio
   - Page fault rate
   - Eviction count
   - Hash bucket depth histogram
3. Add deterministic seed/config support for reproducible simulations.
4. Add configurable memory geometry (page size, frame count, levels).

## Testing

1. Introduce unit tests for:
   - Index extraction
   - PA construction
   - TLB eviction order
   - IPT collision lookup
   - Reverse-map invalidation
2. Add golden trace integration tests.
3. Add regression tests for edge cases (OOM, repeated misses, repeated evictions).

## Developer experience

1. Add cross-platform build and test scripts (PowerShell + bash).
2. Add lint/static analysis profile.
3. Add CI matrix for Linux/Windows.

## Documentation

1. Rewrite architecture doc around active code first.
2. Add "active path vs archive path" guide.
3. Add per-component design docs and state diagrams.
