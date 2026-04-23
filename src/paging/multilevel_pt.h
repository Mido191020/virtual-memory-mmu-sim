#ifndef PAGING_PAGING_MULTILEVEL_PT_H
#define PAGING_PAGING_MULTILEVEL_PT_H

/**
 * @file multilevel_pt.h
 * @brief Two-level hierarchical page table (32-bit, 10-10-12 split).
 *
 * Extracted from main_m4.cpp and paging.h. Models the x86 32-bit paging
 * architecture: Page Directory (1024 pointers) -> Page Table (1024 entries).
 *
 * Key improvements over the original:
 *   - RAII: destructor walks the tree and frees all PageTable allocations
 *   - Removed dead last_access_time from PageTableEntry (LRU is tracked on frames)
 *   - unmap() method for clean eviction invalidation
 *   - No global state — everything is instance members
 */

#include "core/types.h"
#include "core/config.h"
#include <memory>
#include <optional>
#include <vector>

namespace paging {

class MultiLevelPageTable {
public:
    /** @brief Translation result: hit/miss status and frame number. */
    struct LookupResult {
        bool  hit   = false;
        pfn_t frame = 0;
    };

    MultiLevelPageTable();
    ~MultiLevelPageTable();

    // Non-copyable (owns heap-allocated page tables)
    MultiLevelPageTable(const MultiLevelPageTable&) = delete;
    MultiLevelPageTable& operator=(const MultiLevelPageTable&) = delete;

    /**
     * @brief Translate a virtual address to a frame number.
     * @param virtual_addr  32-bit virtual address
     * @return LookupResult with hit=true and frame number, or hit=false on miss
     *
     * Does NOT allocate page tables on miss — that's the caller's responsibility.
     * This keeps the page table as a pure lookup structure.
     */
    LookupResult translate(u32 virtual_addr) const;

    /**
     * @brief Create a mapping from virtual address to physical frame.
     * @param virtual_addr  32-bit virtual address
     * @param frame         Physical frame number to map to
     *
     * Lazily allocates intermediate page tables as needed (demand paging).
     */
    void map(u32 virtual_addr, pfn_t frame);

    /**
     * @brief Remove a mapping (invalidate the PTE).
     * @param virtual_addr  32-bit virtual address to unmap
     *
     * Used during eviction: after selecting a victim frame, the old PTE
     * must be invalidated to prevent stale translations.
     */
    void unmap(u32 virtual_addr);

    /**
     * @brief Unmap by VPN directly (used by reverse-map eviction).
     * @param vpn  Virtual page number (VA >> 12)
     */
    void unmap_vpn(vpn_t vpn);

    /**
     * @brief Check if a directory entry exists and the PTE is valid.
     */
    bool is_mapped(u32 virtual_addr) const;

private:
    struct PageTableEntry {
        pfn_t frame = 0;
        bool  valid = false;
    };

    struct PageTable {
        PageTableEntry entries[SimConfig::ENTRIES_PER_TABLE]{};
    };

    struct PageDirectory {
        int table_indices[SimConfig::ENTRIES_PER_TABLE];

        PageDirectory() {
            for (int i = 0; i < SimConfig::ENTRIES_PER_TABLE; ++i) {
                table_indices[i] = -1;
            }
        }
    };

    PageDirectory root_;
    std::vector<PageTable> table_arena_;
};

} // namespace paging

#endif // PAGING_PAGING_MULTILEVEL_PT_H
