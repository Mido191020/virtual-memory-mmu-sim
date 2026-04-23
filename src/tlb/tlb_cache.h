#ifndef PAGING_TLB_TLB_CACHE_H
#define PAGING_TLB_TLB_CACHE_H

/**
 * @file tlb_cache.h
 * @brief Translation Lookaside Buffer (TLB) with LRU replacement.
 *
 * A fixed-size, fully-associative cache that maps (PID, VPN) -> PFN.
 * Supports both mutating lookups (for real translation) and non-mutating
 * lookups (for debug visualization without disturbing LRU ordering).
 *
 * This module was identified as the best-written component in the original
 * project. Changes from the original src/tlb_cache.h are minimal:
 *   - Added paging namespace
 *   - Combined the two-pass update() into a single pass
 *   - Added Doxygen documentation
 *
 * Template parameter Size controls the number of TLB entries.
 * Small sizes (e.g., 4) are intentional — they force LRU eviction
 * for educational visibility.
 */

#include <cstddef>
#include <cstdint>
#include <iostream>

namespace paging {

template <std::size_t Size>
class TlbCache {
public:
    struct Entry {
        std::uint64_t pid       = 0;
        std::uint64_t vpn       = 0;
        std::uint64_t pfn       = 0;
        bool          is_valid  = false;
        std::uint64_t timestamp = 0;
    };

    /**
     * @brief Look up a TLB entry by (pid, vpn).
     * @param pid          Process identifier
     * @param vpn          Virtual page number
     * @param update_lru   If true, refresh the entry's timestamp (normal access).
     *                     If false, read-only peek (for visualization/debug).
     * @param access_time  Current global clock value
     * @param out_pfn      [out] Set to the physical frame number on hit
     * @return true on hit, false on miss
     */
    bool lookup(std::uint64_t pid, std::uint64_t vpn, bool update_lru,
                std::uint64_t access_time, std::uint64_t& out_pfn) {
        for (std::size_t i = 0; i < Size; ++i) {
            Entry& entry = entries_[i];
            if (entry.is_valid && entry.pid == pid && entry.vpn == vpn) {
                if (update_lru) {
                    entry.timestamp = access_time;
                }
                out_pfn = entry.pfn;
                return true;
            }
        }
        return false;
    }

    /**
     * @brief Insert or update a TLB entry.
     *
     * If an empty slot exists, use it. Otherwise, evict the LRU entry
     * (smallest timestamp). Combined into a single pass for efficiency.
     */
    void update(std::uint64_t pid, std::uint64_t vpn,
                std::uint64_t pfn, std::uint64_t access_time) {
        // Single-pass: find either an empty slot or the LRU victim
        std::size_t target_index = 0;
        std::uint64_t min_time = entries_[0].timestamp;
        bool found_empty = false;

        for (std::size_t i = 0; i < Size; ++i) {
            Entry& entry = entries_[i];

            // Prefer empty slots
            if (!entry.is_valid && !found_empty) {
                target_index = i;
                found_empty = true;
                break;  // Empty slot found, no need to continue
            }

            // Track LRU victim (smallest timestamp among valid entries)
            if (entry.is_valid && entry.timestamp < min_time) {
                min_time = entry.timestamp;
                target_index = i;
            }
        }

        // Write the new entry
        Entry& target = entries_[target_index];
        target.pid       = pid;
        target.vpn       = vpn;
        target.pfn       = pfn;
        target.is_valid  = true;
        target.timestamp = access_time;
    }

    /** @brief Invalidate all TLB entries. */
    void reset() {
        for (std::size_t i = 0; i < Size; ++i) {
            entries_[i] = Entry{};
        }
    }

    /** @brief Print TLB state for debugging. */
    void print(std::ostream& out, std::uint64_t current_time) const {
        out << "\n   [DEBUG] TLB State (Current Time: " << current_time << ")\n";
        out << "   --------------------------------------------------------------\n";
        for (std::size_t i = 0; i < Size; ++i) {
            const Entry& entry = entries_[i];
            out << "   Slot " << i << ": ";
            if (entry.is_valid) {
                out << "PID:" << entry.pid
                    << " | VPN:" << entry.vpn
                    << " | PFN:" << entry.pfn
                    << " | Time:" << entry.timestamp << "\n";
            } else {
                out << "[EMPTY]\n";
            }
        }
        out << "   --------------------------------------------------------------\n";
    }

private:
    Entry entries_[Size]{};
};

} // namespace paging

#endif // PAGING_TLB_TLB_CACHE_H
