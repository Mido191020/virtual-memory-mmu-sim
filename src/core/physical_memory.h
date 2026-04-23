#ifndef PAGING_CORE_PHYSICAL_MEMORY_H
#define PAGING_CORE_PHYSICAL_MEMORY_H

/**
 * @file physical_memory.h
 * @brief Simulated physical RAM with frame allocation and bounds-checked access.
 *
 * Unifies the two allocation strategies from the original codebase:
 *   - M3's stack-based freeList (LIFO frame allocator)
 *   - M4's scan-based Frame[] (metadata per frame for LRU/reverse-map)
 *
 * Key improvements over the original:
 *   - Bounds-checked RAM access (no more buffer overflows)
 *   - Per-frame metadata includes owner_pid for multi-process support
 *   - RAII: vector-based storage, no manual cleanup needed
 *   - No global state — everything is instance members
 */

#include "types.h"
#include <vector>
#include <iostream>
#include <cassert>

namespace paging {

class PhysicalMemory {
public:
    /**
     * @brief Per-frame metadata for tracking ownership and access recency.
     *
     * Combines M3's simple "is this frame free?" with M4's reverse-map
     * pattern (owner_vpn) and LRU timestamp.
     */
    struct FrameInfo {
        uint64_t owner_vpn : 36;  // Reverse map: which VPN owns this frame
        uint64_t owner_pid : 16;  // Which process owns this frame
        uint64_t is_free   : 1;   // Allocation status
        uint64_t padding   : 11;  // Unused bits
        int last_access_time;     // Timestamp for LRU ordering
        
        FrameInfo() : owner_vpn(0), owner_pid(0), is_free(1), padding(0), last_access_time(0) {}
    };

    /**
     * @brief Construct physical memory with the given number of frames.
     * @param num_frames  Number of physical frames (e.g., 32 or 64)
     * @param page_size   Bytes per page/frame (default 4096)
     */
    explicit PhysicalMemory(int num_frames, u64 page_size = 4096);

    // --- Frame Allocation ---

    /** Allocate a free frame. Returns INVALID_FRAME if none available. */
    frame_id_t allocate();

    /** Release a frame back to the free pool. */
    void release(frame_id_t frame);

    // --- Frame Metadata ---

    /** Mutable access to frame metadata (for updating timestamps, owner, etc). */
    FrameInfo& info(frame_id_t frame);

    /** Read-only access to frame metadata. */
    const FrameInfo& info(frame_id_t frame) const;

    // --- RAM Access (Bounds-Checked) ---

    /** Store a byte at a physical address. Asserts address is in bounds. */
    void store_byte(pa_t address, u8 data);

    /** Load a byte from a physical address. Asserts address is in bounds. */
    u8 load_byte(pa_t address) const;

    // --- Queries ---

    int num_frames() const { return num_frames_; }
    int free_count() const { return static_cast<int>(free_stack_.size()); }
    u64 page_size()  const { return page_size_; }
    u64 ram_size()   const { return ram_.size(); }

private:
    int                      num_frames_;
    u64                      page_size_;
    std::vector<FrameInfo>   frames_;
    std::vector<u8>          ram_;
    std::vector<frame_id_t>  free_stack_;  // LIFO allocator (same as original freeList)
};

} // namespace paging

#endif // PAGING_CORE_PHYSICAL_MEMORY_H
