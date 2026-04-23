#ifndef PAGING_CORE_CONFIG_H
#define PAGING_CORE_CONFIG_H

/**
 * @file config.h
 * @brief Simulation configuration parameters.
 *
 * Replaces the scattered const globals (pageSize, MEM_SIZE, TOTAL_FRAMES, etc.)
 * that were independently defined in every source file. A single SimConfig
 * struct makes the simulation parameterizable without recompilation.
 */

#include "types.h"

namespace paging {

/**
 * @brief Holds all tunable simulation parameters.
 *
 * Default values match the original project's configuration:
 *   - 4 KB pages, 128 KB RAM, 32 frames
 *   - 10-bucket hash table (forces collisions for educational value)
 *   - 4-entry TLB (forces LRU eviction visibility)
 */
struct SimConfig {
    // --- Memory Geometry ---
    u64 page_size    = 4096;       // Bytes per page (4 KB)
    u64 mem_size     = 131072;     // Total physical RAM in bytes (128 KB)
    int total_frames = 32;         // mem_size / page_size

    // --- Inverted Page Table ---
    int ipt_bucket_count = 10;     // Hash table size (small to force collisions)

    // --- TLB ---
    int tlb_entries = 4;           // TLB size (small to force LRU eviction)

    // --- Multi-Level Paging (32-bit, 10-10-12 split) ---
    static constexpr int DIR_SHIFT   = 22;   // Bits 22-31 -> directory index
    static constexpr int TABLE_SHIFT = 12;   // Bits 12-21 -> table index
    static constexpr int OFFSET_BITS = 12;   // Bits  0-11 -> page offset
    static constexpr int ENTRIES_PER_TABLE = 1024; // 2^10 entries per level
};

} // namespace paging

#endif // PAGING_CORE_CONFIG_H
