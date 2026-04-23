#ifndef PAGING_ALGORITHMS_REPLACEMENT_H
#define PAGING_ALGORITHMS_REPLACEMENT_H

/**
 * @file replacement.h
 * @brief Abstract interface for page replacement policies.
 *
 * Designed for the Open/Closed Principle: adding a new algorithm (e.g., FIFO,
 * Clock, Optimal) requires only implementing this interface — no changes to
 * the translation core or any existing code.
 *
 * Usage in the simulator:
 *   LruPolicy policy;
 *   // ...on every memory access:
 *   policy.on_access(frame, clock);
 *   // ...when eviction is needed:
 *   frame_id_t victim = policy.select_victim(mem);
 */

#include "core/types.h"

namespace paging {

// Forward declaration to avoid circular includes
class PhysicalMemory;

/**
 * @brief Abstract base class for page replacement algorithms.
 *
 * Each replacement policy must implement:
 *   - on_access():      update internal state when a frame is accessed
 *   - select_victim():  choose which frame to evict when memory is full
 *   - name():           return a human-readable algorithm name
 */
class ReplacementPolicy {
public:
    virtual ~ReplacementPolicy() = default;

    /**
     * @brief Notify the policy that a frame was accessed.
     * @param frame  The frame that was accessed (hit or newly allocated)
     * @param clock  The current global clock value
     *
     * Called on every translation (both hits and newly allocated frames).
     * The policy uses this to maintain its internal ordering state.
     */
    virtual void on_access(frame_id_t frame, int clock) = 0;

    /**
     * @brief Select a victim frame for eviction.
     * @param mem  Read-only reference to physical memory (for frame metadata)
     * @return     The frame ID to evict, or INVALID_FRAME if eviction is impossible
     *
     * The caller is responsible for actually performing the eviction
     * (invalidating PTEs, updating reverse maps, etc.).
     */
    virtual frame_id_t select_victim(const PhysicalMemory& mem) = 0;

    /** @brief Human-readable name of this algorithm (e.g., "LRU", "FIFO"). */
    virtual const char* name() const = 0;
};

} // namespace paging

#endif // PAGING_ALGORITHMS_REPLACEMENT_H
