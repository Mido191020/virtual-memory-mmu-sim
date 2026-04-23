#ifndef PAGING_ALGORITHMS_LRU_H
#define PAGING_ALGORITHMS_LRU_H

/**
 * @file lru.h
 * @brief Least Recently Used (LRU) page replacement policy.
 *
 * Implements timestamp-based LRU, matching the original project's approach.
 * Each frame's last_access_time is updated on access; eviction selects the
 * frame with the smallest timestamp.
 *
 * Complexity: O(n) per eviction (linear scan over frames).
 * For the educational frame counts used (32-64), this is fine.
 */

#include "replacement.h"
#include "core/physical_memory.h"

namespace paging {

class LruPolicy : public ReplacementPolicy {
public:
    /**
     * @brief Update the frame's access timestamp.
     *
     * Sets frame's last_access_time in PhysicalMemory metadata.
     * Note: This only records the clock value; the actual metadata update
     * is done by the caller (who owns the PhysicalMemory instance).
     * The policy internally tracks the latest clock for its own logic.
     */
    void on_access(frame_id_t frame, int clock) override;

    /**
     * @brief Find the occupied frame with the smallest last_access_time.
     *
     * Scans all frames, skipping free ones. Returns the frame with the
     * oldest timestamp. Fixes the original min_time=0 initialization bug
     * by using the first occupied frame as the initial comparison.
     */
    frame_id_t select_victim(const PhysicalMemory& mem) override;

    const char* name() const override { return "LRU"; }

private:
    int latest_clock_ = 0;
};

} // namespace paging

#endif // PAGING_ALGORITHMS_LRU_H
