#ifndef PAGING_PAGING_INVERTED_PT_H
#define PAGING_PAGING_INVERTED_PT_H

/**
 * @file inverted_pt.h
 * @brief Hash-based Inverted Page Table with collision chaining.
 *
 * Extracted from the monolithic main_m3.cpp. The IPT maps (PID, VPN) -> PFN
 * using a hash table with linked-list chaining for collision resolution.
 *
 * Key improvements over the original:
 *   - Class-based ownership: destructor cleans up all Node allocations
 *   - lookup() is const (no side effects)
 *   - remove() method enables eviction support (missing in original M3)
 *   - Hash table size is configurable at construction
 */

#include "core/types.h"
#include <vector>
#include <iostream>
#include <optional>

namespace paging {

class InvertedPageTable {
public:
    /**
     * @brief Construct an IPT with the given number of hash buckets.
     * @param bucket_count  Number of hash buckets (small values force collisions)
     */
    explicit InvertedPageTable(int bucket_count);

    /** @brief Destructor: frees all linked-list nodes. */
    ~InvertedPageTable();

    // Non-copyable (owns heap nodes)
    InvertedPageTable(const InvertedPageTable&) = delete;
    InvertedPageTable& operator=(const InvertedPageTable&) = delete;

    /**
     * @brief Look up a (PID, VPN) mapping.
     * @return PFN if found, nullopt on miss
     *
     * This is a const operation — no side effects, safe for visualization.
     */
    std::optional<pfn_t> lookup(proc_id_t pid, vpn_t vpn) const;

    /**
     * @brief Insert or update a mapping.
     *
     * If (PID, VPN) already exists, updates the PFN.
     * Otherwise, inserts a new node at the head of the bucket chain.
     */
    void insert(proc_id_t pid, vpn_t vpn, pfn_t pfn);

    /**
     * @brief Remove a (PID, VPN) mapping.
     * @return true if the mapping was found and removed, false otherwise
     *
     * Used during eviction: when a frame is reclaimed, the old mapping
     * must be removed from the IPT to prevent stale translations.
     */
    bool remove(proc_id_t pid, vpn_t vpn);

    /**
     * @brief Print the chain of a specific bucket (for visualization).
     */
    void print_bucket(int index, std::ostream& out) const;

    /** @brief Number of hash buckets. */
    int bucket_count() const { return bucket_count_; }

    /** @brief Compute hash index for a (PID, VPN) pair. */
    int hash(proc_id_t pid, vpn_t vpn) const;

private:
    struct Entry {
        proc_id_t  pid;
        vpn_t  vpn;
        pfn_t  pfn;
        bool   is_valid = false;
        bool   is_tombstone = false;
    };

    int bucket_count_;
    int size_; // Number of active elements
    std::vector<Entry> buckets_;

    /** Find an entry matching (pid, vpn) using linear probing. Returns index or -1 if not found. */
    int find_index(proc_id_t pid, vpn_t vpn) const;
};

} // namespace paging

#endif // PAGING_PAGING_INVERTED_PT_H
