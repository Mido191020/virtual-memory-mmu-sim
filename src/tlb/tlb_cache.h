#ifndef PAGING_TLB_TLB_CACHE_H
#define PAGING_TLB_TLB_CACHE_H

/**
 * @file tlb_cache.h
 * @brief Translation Lookaside Buffer (TLB) with O(1) LRU replacement.
 *
 * A fixed-size, fully-associative cache that maps (PID, VPN) -> PFN.
 * Implemented using a Hash Map + Doubly Linked List for true O(1) 
 * lookups and evictions.
 */

#include <cstddef>
#include <cstdint>
#include <iostream>
#include <list>
#include <unordered_map>
#include <functional>

namespace paging {

// Hash function for (PID, VPN)
struct TlbKey {
    std::uint64_t pid;
    std::uint64_t vpn;
    
    bool operator==(const TlbKey& other) const {
        return pid == other.pid && vpn == other.vpn;
    }
};

struct TlbKeyHash {
    std::size_t operator()(const TlbKey& k) const {
        return std::hash<std::uint64_t>()(k.pid) ^ (std::hash<std::uint64_t>()(k.vpn) << 1);
    }
};

template <std::size_t Size>
class TlbCache {
public:
    struct Entry {
        std::uint64_t pid       = 0;
        std::uint64_t vpn       = 0;
        std::uint64_t pfn       = 0;
        std::uint64_t timestamp = 0;
    };

    /**
     * @brief Look up a TLB entry by (pid, vpn) in O(1).
     */
    bool lookup(std::uint64_t pid, std::uint64_t vpn, bool update_lru,
                std::uint64_t access_time, std::uint64_t& out_pfn) {
        TlbKey key{pid, vpn};
        auto it = map_.find(key);
        if (it == map_.end()) {
            return false;
        }

        // Hit!
        if (update_lru) {
            // Move to front of list (most recently used)
            lru_list_.splice(lru_list_.begin(), lru_list_, it->second);
            it->second->timestamp = access_time;
        }
        
        out_pfn = it->second->pfn;
        return true;
    }

    /**
     * @brief Insert or update a TLB entry in O(1).
     *
     * If at capacity, evicts the LRU entry (back of list).
     */
    void update(std::uint64_t pid, std::uint64_t vpn,
                std::uint64_t pfn, std::uint64_t access_time) {
        TlbKey key{pid, vpn};
        auto it = map_.find(key);
        
        if (it != map_.end()) {
            // Exists, just update and move to front
            it->second->pfn = pfn;
            it->second->timestamp = access_time;
            lru_list_.splice(lru_list_.begin(), lru_list_, it->second);
            return;
        }

        // Doesn't exist. If full, evict from back.
        if (map_.size() >= Size) {
            auto lru = lru_list_.back();
            TlbKey lru_key{lru.pid, lru.vpn};
            map_.erase(lru_key);
            lru_list_.pop_back();
        }

        // Insert new at front
        lru_list_.push_front({pid, vpn, pfn, access_time});
        map_[key] = lru_list_.begin();
    }

    /** @brief Invalidate all TLB entries. */
    void reset() {
        map_.clear();
        lru_list_.clear();
    }

    /** @brief Print TLB state for debugging. */
    void print(std::ostream& out, std::uint64_t current_time) const {
        out << "\n   [DEBUG] TLB State (Current Time: " << current_time << ")\n";
        out << "   --------------------------------------------------------------\n";
        int i = 0;
        for (const auto& entry : lru_list_) {
            out << "   Slot " << i++ << ": ";
            out << "PID:" << entry.pid
                << " | VPN:" << entry.vpn
                << " | PFN:" << entry.pfn
                << " | Time:" << entry.timestamp << "\n";
        }
        for (; i < static_cast<int>(Size); ++i) {
            out << "   Slot " << i << ": [EMPTY]\n";
        }
        out << "   --------------------------------------------------------------\n";
    }

private:
    std::list<Entry> lru_list_; // Front is MRU, back is LRU
    std::unordered_map<TlbKey, typename std::list<Entry>::iterator, TlbKeyHash> map_;
};

} // namespace paging

#endif // PAGING_TLB_TLB_CACHE_H
