# Virtual Memory MMU Simulator (`virtual-memory-mmu-sim`)

[![C++ CI](https://github.com/Mido191020/virtual-memory-mmu-sim/actions/workflows/ci.yml/badge.svg)](https://github.com/Mido191020/virtual-memory-mmu-sim/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)

A modular operating-system virtual memory MMU engine written in C++17. This project implements **Inverted Page Tables (IPT)** and **Multi-Level Hierarchical Paging** with interactive translation visualization, LRU TLB caching, pluggable page replacement policies, and 22 unit tests verified under ASan/UBSan CI.

Designed for students and systems engineers who want to see **how virtual memory actually works** at the hardware level, with rich console output that makes invisible MMU behavior visible.

---

## Table of Contents

- [Features](#features)
- [Architecture](#architecture)
- [Getting Started](#getting-started)
  - [Prerequisites](#prerequisites)
  - [Building](#building)
  - [Running](#running)
- [Simulator Modes](#simulator-modes)
  - [IPT + TLB Simulator](#ipt--tlb-simulator)
  - [Multi-Level Paging Simulator](#multi-level-paging-simulator)
- [Project Structure](#project-structure)
- [How It Works](#how-it-works)
  - [Address Translation](#address-translation)
  - [TLB Caching](#tlb-caching)
  - [Page Replacement (LRU)](#page-replacement-lru)
  - [Inverted Page Table](#inverted-page-table)
  - [Multi-Level Page Table](#multi-level-page-table)
- [Extending the Simulator](#extending-the-simulator)
- [Testing](#testing)
- [Configuration](#configuration)
- [Milestone Archive](#milestone-archive)
- [License](#license)

---

## Features

| Feature | Description |
|---------|-------------|
| **Inverted Page Table (IPT)** | Hash-based VPN→PFN mapping with linked-list collision chaining |
| **Two-Level Page Table** | Hierarchical directory→table tree modeling x86 32-bit paging (10-10-12 split) |
| **TLB Cache** | Fully-associative Translation Lookaside Buffer with LRU replacement |
| **LRU Page Replacement** | Timestamp-based Least Recently Used eviction with reverse-map PTE invalidation |
| **Interactive CLI** | Store/Load/Visualize commands with hex address input |
| **Batch Testing** | Trace-file-driven simulation for automated testing |
| **Rich Visualization** | Step-by-step translation pipeline display: TLB lookup → hash computation → chain walk → frame allocation |
| **Zero Global State** | All simulation state is local to `main()` — fully testable and composable |
| **Pluggable Algorithms** | Abstract `ReplacementPolicy` interface — add new algorithms without modifying core code |
| **22 Unit Tests** | Comprehensive ASan/UBSan-verified coverage across all core modules (`paging_tests`) |

---

## Architecture

```
┌──────────────────────────────────────────────────────────┐
│                    Main Programs                         │
│   sim_ipt.cpp (Interactive)  │  sim_multilevel.cpp       │
│   IPT + TLB + CLI            │  2-Level Paging + LRU     │
└──────────┬───────────────────┴──────────┬────────────────┘
           │                              │
           │    ┌─────────────────────┐   │
           ├────┤   Core Library      ├───┤
           │    │  (paging_core.a)    │   │
           │    └──────┬──────────────┘   │
           │           │                  │
     ┌─────▼─────┐  ┌──▼────────────┐  ┌─▼────────────────┐
     │   TLB     │  │  Page Tables  │  │  Algorithms      │
     │ tlb_cache │  │ inverted_pt   │  │ replacement.h    │
     │    .h     │  │ multilevel_pt │  │ lru.h/.cpp       │
     └───────────┘  └───────────────┘  └──────────────────┘
           │                │                  │
     ┌─────▼────────────────▼──────────────────▼───────────┐
     │                  Core Layer                         │
     │  types.h  │  config.h  │  physical_memory  │  stats │
     │           │            │  address_utils    │        │
     └─────────────────────────────────────────────────────┘
```

**Key Design Principles:**
- **Modular**: Each component has a single responsibility with clean interfaces
- **No Global State**: Everything is instantiated in `main()` and passed by reference
- **RAII**: All dynamic allocations are cleaned up by destructors (no memory leaks)
- **Type-Safe**: `std::optional` for fallible operations (no magic error codes)
- **Open/Closed**: New replacement algorithms implement an abstract interface — zero changes to existing code

---

## Getting Started

### Prerequisites

| Tool | Version | Purpose |
|------|---------|---------|
| **C++ Compiler** | C++17 support (GCC 7+, Clang 5+, MSVC 19.14+) | Compiling the simulator |
| **CMake** | 3.10 or higher | Build system |
| **Git** | Any | Version control |

### Building

```bash
# Clone the repository
git clone https://github.com/Mido191020/virtual-memory-mmu-sim.git
cd virtual-memory-mmu-sim

# Configure and build
cmake -S . -B build
cmake --build build

# Verify the build
./build/paging_sim_ipt          # Should show the interactive menu
./build/paging_sim_multilevel   # Should run the 3-phase demo
```

**On Windows (PowerShell):**
```powershell
cmake -S . -B build
cmake --build build --config Release
.\build\Release\paging_sim_ipt.exe
.\build\Release\paging_sim_multilevel.exe
```

### Running

#### Quick Start — See Both Simulators in Action

```bash
# Run the multi-level paging demo (deterministic, no input needed)
./build/paging_sim_multilevel

# Run the IPT simulator's batch test (option 1 from the menu)
echo "1" | ./build/paging_sim_ipt
```

---

## Simulator Modes

### IPT + TLB Simulator

**Executable:** `paging_sim_ipt` (formerly `paging_sim_m3`)

An interactive simulator combining an Inverted Page Table with a 4-entry TLB cache. Demonstrates how the TLB acts as a fast-path shortcut for the slower hash-table-based page table.

**Menu Options:**

| Option | Description |
|--------|-------------|
| `1` — Batch Test | Runs a pre-built TLB stress test: fills the TLB, forces eviction, then verifies |
| `2` — Interactive | Manually Store/Load bytes at hex virtual addresses |
| `3` — Visualize | Inspect the translation pipeline for any address without modifying state |
| `0` — Exit | Exit the simulator |

**Example Interactive Session:**

```
Choice: 2
Enter Op (W/R), PID, VA(Hex): W 1 0x1234 A
   [RAM] PID 1 Stored 'A' at PA 0x0234

Choice: 2
Enter Op (W/R), PID, VA(Hex): R 1 0x1234
   [RAM] PID 1 Loaded 'A' from PA 0x0234

Choice: 3
Enter PID and VA(Hex): 1 0x1234
   [VISUALIZER] Inspecting PID: 1 VA: 0x1234
   └── TLB: HIT! 🎯 -> Frame 0
```

### Multi-Level Paging Simulator

**Executable:** `paging_sim_multilevel` (formerly `paging_sim_m4`)

A deterministic demo that runs a 3-phase scenario to demonstrate LRU page replacement with a two-level page table:

| Phase | What Happens | Why It Matters |
|-------|-------------|----------------|
| **Phase 1** | Allocate 64 pages (fill all frames) | Shows demand paging and lazy page table allocation |
| **Phase 2** | Re-access VPN 0 | Refreshes VPN 0's LRU timestamp to protect it from eviction |
| **Phase 3** | Access VPN 64 (new page) | Forces eviction — VPN 1 (oldest) is chosen, **not** VPN 0 (recently refreshed) |

**Expected output highlights:**

```
--- Phase 1: Filling Memory ---
Time:   1 | Req: 0x0 (VPN: 0) ... MISS -> Allocated Frame 0
Time:   2 | Req: 0x1000 (VPN: 1) ... MISS -> Allocated Frame 1
...
--- Phase 2: Update VPN 0 Timestamp ---
Time:  65 | Req: 0x0 (VPN: 0) ... HIT  -> Frame 0

--- Phase 3: Force Eviction ---
  [EVICT] Frame 1 was owning VPN 1 (Time: 2)
Time:  66 | Req: 0x40000 (VPN: 64) ... MISS -> Allocated Frame 1
```

---

## Project Structure

```
virtual-memory-mmu-sim/
├── .github/workflows/ci.yml        # GitHub Actions CI (CMake + ASan/UBSan + 22 unit tests)
├── CMakeLists.txt                  # Build configuration (targets + warnings)
├── LICENSE                         # MIT License
├── README.md                       # This file
├── ROADMAP.md                      # Evolution plan and future work
│
├── src/
│   ├── core/                       # ── Shared Simulation Kernel ──
│   │   ├── types.h                 #   Type aliases (pid_t, vpn_t, pfn_t, etc.)
│   │   ├── config.h                #   SimConfig struct (page size, frame count, etc.)
│   │   ├── address_utils.h         #   Bitwise VA→VPN/offset extraction
│   │   ├── stats.h                 #   SimStats counters with hit-rate calculation
│   │   ├── physical_memory.h       #   PhysicalMemory class (frame allocator + RAM)
│   │   └── physical_memory.cpp     #   PhysicalMemory implementation
│   │
│   ├── algorithms/                 # ── Page Replacement Policies ──
│   │   ├── replacement.h           #   Abstract ReplacementPolicy interface
│   │   ├── lru.h                   #   LRU policy header
│   │   └── lru.cpp                 #   LRU policy implementation
│   │
│   ├── tlb/                        # ── Translation Lookaside Buffer ──
│   │   └── tlb_cache.h             #   Template-based TLB with LRU eviction
│   │
│   ├── paging/                     # ── Page Table Implementations ──
│   │   ├── inverted_pt.h           #   InvertedPageTable class (hash + chaining)
│   │   ├── inverted_pt.cpp         #   IPT implementation
│   │   ├── multilevel_pt.h         #   MultiLevelPageTable class (2-level tree)
│   │   └── multilevel_pt.cpp       #   Multi-level PT implementation
│   │
│   ├── io/                         # ── Input/Output & Visualization ──
│   │   ├── visualizer.h            #   Side-effect-free translation inspection
│   │   ├── visualizer.cpp          #   Multi-level visualizer implementation
│   │   ├── trace_reader.h          #   Batch trace file parser
│   │   └── trace_reader.cpp        #   Trace reader implementation
│   │
│   ├── sim_ipt.cpp                 # ★ Main: IPT + TLB interactive simulator
│   └── sim_multilevel.cpp          # ★ Main: Multi-level paging + LRU demo
│
├── tests/
│   ├── test_unit.cpp               # 22 unit tests for all core modules
│   ├── test_smoke.ps1              # Windows build+run smoke test
│   ├── test_smoke.sh               # Linux/macOS build+run smoke test
│   └── test_regression.ps1         # Deterministic output regression tests
│
├── docs/
│   ├── architecture.md             # Detailed architecture documentation
│   ├── extending.md                # How to add a new replacement algorithm
│   ├── memory_concepts.md          # Virtual memory fundamentals
│   └── TLB_IMPLEMENTATION.md       # TLB design notes
│
└── milestones/                     # Historical milestone snapshots (read-only)
    ├── M3/                         #   Single-level demand paging
    ├── M4/                         #   Multi-level paging
    ├── M5/                         #   N-level 64-bit generic paging
    └── M6/                         #   Inverted page table (proto-IPT)
```

---

## How It Works

### Address Translation

Every memory access goes through an **address translation pipeline** that converts a Virtual Address (VA) into a Physical Address (PA):

```
Virtual Address (VA)
├── Virtual Page Number (VPN) = VA >> 12
└── Page Offset             = VA & 0xFFF

Physical Address (PA) = (Frame_Number << 12) | Offset
```

For a 4 KB page size (12-bit offset), a virtual address like `0x5A3C` splits into:
- **VPN** = `0x5` (page 5)
- **Offset** = `0xA3C` (byte 2620 within the page)

### TLB Caching

The TLB is a small (4-entry), fully-associative hardware cache sitting in front of the page table:

```
┌─────────────────────────────────────────────┐
│ Slot 0: PID:1 | VPN:5 | PFN:10 | Time:42  │  ← Most recent
│ Slot 1: PID:1 | VPN:3 | PFN:7  | Time:38  │
│ Slot 2: PID:2 | VPN:0 | PFN:2  | Time:20  │
│ Slot 3: PID:1 | VPN:8 | PFN:15 | Time:15  │  ← LRU victim
└─────────────────────────────────────────────┘
```

- **Hit**: Return PFN immediately (1 clock cycle in real hardware)
- **Miss**: Fall through to the page table (100+ cycles), then update TLB
- **Full**: Evict the entry with the smallest timestamp (LRU)

The simulator uses **non-mutating lookups** for the visualizer — peeking at TLB state without altering LRU timestamps.

### Page Replacement (LRU)

When all physical frames are occupied and a new page is needed:

1. **Scan** all frames for the one with the smallest `last_access_time`
2. **Invalidate** the old page's PTE using the frame's reverse-map (`owner_vpn`)
3. **Reclaim** the frame for the new page

```
Before eviction:                    After eviction:
Frame 0: VPN=0, Time=65 (recent)   Frame 0: VPN=0, Time=65 (safe!)
Frame 1: VPN=1, Time=2  (oldest)   Frame 1: VPN=64, Time=66 (new!)
Frame 2: VPN=2, Time=3             Frame 2: VPN=2, Time=3
...                                 ...
```

### Inverted Page Table

Instead of one page table per process, a single global hash table maps `(PID, VPN)` → `PFN`:

```
Bucket 0: [PID:1,VPN:10,PFN:5] -> [PID:2,VPN:0,PFN:12] -> NULL
Bucket 1: [PID:1,VPN:5,PFN:3] -> NULL
Bucket 2: NULL
...
Bucket 9: [PID:1,VPN:9,PFN:8] -> NULL
```

The small bucket count (10) is intentional — it forces hash collisions to demonstrate chain traversal, which the visualizer renders step-by-step.

### Multi-Level Page Table

Models x86 32-bit paging with a 10-10-12 bit split:

```
32-bit Virtual Address:
┌──────────┬──────────┬──────────────┐
│ Dir (10) │ Tbl (10) │ Offset (12)  │
│ bits 31-22│bits 21-12│ bits 11-0    │
└────┬─────┴────┬─────┴──────────────┘
     │          │
     ▼          ▼
Page Directory  Page Table
[0] ──────────> [0] → Frame 5
[1] → NULL      [1] → Frame 12
[2] ──────────> [2] → (invalid)
...             ...
[1023]          [1023]
```

Page tables are **lazily allocated** (demand paging) — a directory entry is `NULL` until a page in that range is first accessed.

---

## Extending the Simulator

### Adding a New Page Replacement Algorithm

The simulator uses a pluggable algorithm interface. To add a new policy (e.g., FIFO):

**Step 1:** Create `src/algorithms/fifo.h`:

```cpp
#include "algorithms/replacement.h"

namespace paging {

class FifoPolicy : public ReplacementPolicy {
public:
    void on_access(frame_id_t frame, int clock) override {
        // FIFO ignores access order — only insertion order matters
        if (insertion_time_.find(frame) == insertion_time_.end()) {
            insertion_time_[frame] = clock;  // Record first insertion time
        }
    }

    frame_id_t select_victim(const PhysicalMemory& mem) override {
        // Find the frame that was inserted earliest
        frame_id_t victim = INVALID_FRAME;
        int oldest = INT_MAX;
        for (auto& [frame, time] : insertion_time_) {
            if (!mem.info(frame).is_free && time < oldest) {
                oldest = time;
                victim = frame;
            }
        }
        return victim;
    }

    const char* name() const override { return "FIFO"; }

private:
    std::unordered_map<frame_id_t, int> insertion_time_;
};

} // namespace paging
```

**Step 2:** In your main program, swap the policy:

```cpp
// Before:
LruPolicy policy;

// After:
FifoPolicy policy;
```

**Step 3:** Done. No changes to the translation core, page tables, or TLB.

See [docs/extending.md](docs/extending.md) for the full guide.

---

## Testing

### Unit Tests

```bash
# Build and run all 22 unit tests
cmake --build build
./build/paging_tests
```

Expected output:
```
=== Paging Simulator Unit Tests ===

Address Utilities:
  Testing: vpn_extraction... [PASS]
  Testing: pa_construction... [PASS]
  Testing: dir_table_index... [PASS]
  Testing: hex_parsing... [PASS]

Physical Memory:
  Testing: memory_allocation... [PASS]
  ...

=== Results: 22/22 passed ===
```

### Smoke Tests

```bash
# PowerShell (Windows)
powershell -File tests/test_smoke.ps1

# Bash (Linux/macOS)
bash tests/test_smoke.sh
```

### Regression Tests

```powershell
# Verify deterministic output hasn't changed
powershell -File tests/test_regression.ps1
```

---

## Configuration

Simulation parameters are defined in `src/core/config.h`:

```cpp
struct SimConfig {
    u64 page_size    = 4096;       // 4 KB pages
    u64 mem_size     = 131072;     // 128 KB total RAM
    int total_frames = 32;         // Number of physical frames
    int ipt_bucket_count = 10;     // Hash table size (small = more collisions)
    int tlb_entries = 4;           // TLB size (small = more evictions)
};
```

To experiment with different configurations, modify these values and rebuild. Future work will add runtime configuration via command-line arguments.

---

## Milestone Archive

The `milestones/` directory contains historical snapshots showing the project's evolution:

| Milestone | Concept | Key Innovation |
|-----------|---------|----------------|
| **M3** | Single-level demand paging | Basic page fault handling |
| **M4** | Two-level hierarchical paging | Directory→table tree structure |
| **M5** | N-level 64-bit generic paging | Union-based entries, recursive walk |
| **M6** | Inverted page table | Hash-based global table, collision chains |

These files are **read-only reference material**. All active development targets the `src/` directory.

---

## Benchmarks (`paging_bench`)

Measured locally with `g++ -std=c++17 -O2` running `benchmarks/bench_mmu.cpp` (1,000,000 VA → PA translations across a 4-entry LRU TLB + 10-bucket Inverted Page Table):

| Workload | Translations | Elapsed | Throughput | TLB Hit Rate |
| :--- | ---: | ---: | ---: | ---: |
| Hot working set (4 pages) | 1,000,000 | 25.15 ms | **39.76 M trans/s** | **100.00%** |
| 80/20 locality (16 pages) | 1,000,000 | 34.27 ms | **29.18 M trans/s** | **67.35%** |
| Thrashing set (32 pages) | 1,000,000 | 46.52 ms | **21.50 M trans/s** | **62.42%** |

Build & run:
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target paging_bench
./build/paging_bench
```

---

## License

Copyright (c) 2026 Ahmed Tarek. Licensed under the [MIT License](LICENSE).
