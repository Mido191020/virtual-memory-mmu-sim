# Architecture Documentation

## Overview

The paging simulator is organized into **6 component layers** with strict dependency ordering:

```
Main Programs (sim_ipt, sim_multilevel)
    ↓
I/O Layer (visualizer, trace_reader)
    ↓
Page Table Implementations (inverted_pt, multilevel_pt)
    ↓
Algorithm Layer (replacement interface, LRU)
    ↓
TLB Layer (tlb_cache)
    ↓
Core Layer (types, config, physical_memory, address_utils, stats)
```

## Core Layer (`src/core/`)

The foundation. No dependencies on upper layers.

### types.h
Type aliases (`pid_t`, `vpn_t`, `pfn_t`, `pa_t`, `frame_id_t`) and `TranslationResult = std::optional<pa_t>`.

### config.h
`SimConfig` struct holding all tunable parameters (page size, frame count, TLB size, etc.).

### physical_memory.h/.cpp
`PhysicalMemory` class: LIFO frame allocator + bounds-checked RAM byte array + per-frame metadata (ownership, LRU timestamp). Replaces the global `RAM[]` array and `freeList` struct.

### address_utils.h
Constexpr bitwise helpers: `get_vpn()`, `get_offset()`, `make_pa()`, `dir_index()`, `table_index()`. Single source of truth replacing 5+ duplicated copies.

### stats.h
`SimStats` struct: hit/miss/fault counters with formatted printing and hit-rate calculation.

## TLB Layer (`src/tlb/`)

### tlb_cache.h
Template-based fully-associative cache. Template parameter `Size` controls entry count. Supports mutating lookups (real translation) and non-mutating peeks (visualization).

## Algorithm Layer (`src/algorithms/`)

### replacement.h
Abstract `ReplacementPolicy` interface with `on_access()`, `select_victim()`, and `name()`.

### lru.h/.cpp
Timestamp-based LRU implementation. O(n) scan per eviction (appropriate for educational frame counts).

## Page Table Layer (`src/paging/`)

### inverted_pt.h/.cpp
Hash-based `InvertedPageTable` with linked-list collision chaining. RAII cleanup of all nodes. Supports `lookup()`, `insert()`, `remove()`.

### multilevel_pt.h/.cpp
Two-level `MultiLevelPageTable` (10-10-12 split). Lazy page table allocation. Supports `translate()`, `map()`, `unmap()`, `unmap_vpn()`.

## I/O Layer (`src/io/`)

### visualizer.h/.cpp
Side-effect-free translation path display. Template function for IPT+TLB path, regular function for multi-level path.

### trace_reader.h/.cpp
Parses `W/R/V` trace files and generates built-in test scenarios.

## Main Programs

### sim_ipt.cpp
Composes: PhysicalMemory + InvertedPageTable + TlbCache + SimStats + interactive CLI. Zero globals.

### sim_multilevel.cpp
Composes: PhysicalMemory + MultiLevelPageTable + LruPolicy + SimStats + deterministic demo. Zero globals.

## Key Design Decisions

1. **`std::optional` over error codes**: Eliminates the `ERR_PAGE_FAULT = (u64)-1` bug class entirely
2. **Templates for TLB**: Compile-time size enables zero-overhead abstraction
3. **Reverse-map on frames**: `owner_vpn` field enables O(1) PTE invalidation during eviction
4. **Non-mutating visualization**: `update_lru=false` flag prevents debug tools from altering simulation state
5. **LIFO allocation order**: Free stack allocates frame 0 first, matching original behavior for regression compatibility
