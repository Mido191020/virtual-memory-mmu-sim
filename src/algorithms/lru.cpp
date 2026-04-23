/**
 * @file lru.cpp
 * @brief Implementation of the LRU page replacement policy.
 */

#include "algorithms/lru.h"
#include <climits>

namespace paging {

void LruPolicy::on_access(frame_id_t frame, int clock) {
    (void)frame;  // LRU state is stored in PhysicalMemory::FrameInfo
    latest_clock_ = clock;
}

frame_id_t LruPolicy::select_victim(const PhysicalMemory& mem) {
    frame_id_t victim = INVALID_FRAME;
    int min_time = INT_MAX;  // Fixed: original used min_time=0, which was a bug

    for (int i = 0; i < mem.num_frames(); ++i) {
        const auto& fi = mem.info(i);

        // Skip free frames — they don't need eviction
        if (fi.is_free) {
            continue;
        }

        if (fi.last_access_time < min_time) {
            min_time = fi.last_access_time;
            victim = i;
        }
    }

    return victim;
}

} // namespace paging
