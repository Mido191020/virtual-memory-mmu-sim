/**
 * @file inverted_pt.cpp
 * @brief Implementation of the InvertedPageTable class.
 *
 * Hash function: (PID ^ VPN) % bucket_count
 * Collision resolution: linked-list chaining with head insertion.
 */

#include "paging/inverted_pt.h"

namespace paging {

InvertedPageTable::InvertedPageTable(int bucket_count)
    : bucket_count_(bucket_count)
    , size_(0)
    , buckets_(bucket_count)
{
}

InvertedPageTable::~InvertedPageTable() {
    // Vector of Entry structs cleans itself up automatically.
    // Zero dynamic allocations!
}

int InvertedPageTable::hash(proc_id_t pid, vpn_t vpn) const {
    // Simple XOR hash, same as original
    u64 combined = pid ^ vpn;
    return static_cast<int>(combined % bucket_count_);
}

int InvertedPageTable::find_index(proc_id_t pid, vpn_t vpn) const {
    int start_idx = hash(pid, vpn);
    int idx = start_idx;
    
    do {
        const Entry& entry = buckets_[idx];
        if (!entry.is_valid && !entry.is_tombstone) {
            return -1; // Reached an empty slot
        }
        if (entry.is_valid && entry.pid == pid && entry.vpn == vpn) {
            return idx; // Found it
        }
        idx = (idx + 1) % bucket_count_;
    } while (idx != start_idx);
    
    return -1;
}

std::optional<pfn_t> InvertedPageTable::lookup(proc_id_t pid, vpn_t vpn) const {
    int idx = find_index(pid, vpn);
    if (idx != -1) {
        return buckets_[idx].pfn;
    }
    return std::nullopt;
}

void InvertedPageTable::insert(proc_id_t pid, vpn_t vpn, pfn_t pfn) {
    // Check if it already exists to update in place
    int existing_idx = find_index(pid, vpn);
    if (existing_idx != -1) {
        buckets_[existing_idx].pfn = pfn;
        return;
    }
    
    // We assume the table is never completely full because it's sized by physical frames
    // (In a real system, IPT size == physical memory size, or slightly larger)
    if (size_ >= bucket_count_) {
        std::cerr << "CRITICAL ERROR: Inverted Page Table is full!" << std::endl;
        return;
    }
    
    int start_idx = hash(pid, vpn);
    int idx = start_idx;
    
    do {
        Entry& entry = buckets_[idx];
        if (!entry.is_valid) {
            entry.pid = pid;
            entry.vpn = vpn;
            entry.pfn = pfn;
            entry.is_valid = true;
            entry.is_tombstone = false;
            size_++;
            return;
        }
        idx = (idx + 1) % bucket_count_;
    } while (idx != start_idx);
}

bool InvertedPageTable::remove(proc_id_t pid, vpn_t vpn) {
    int idx = find_index(pid, vpn);
    if (idx != -1) {
        buckets_[idx].is_valid = false;
        buckets_[idx].is_tombstone = true; // Mark as deleted so linear probing doesn't break
        size_--;
        return true;
    }
    return false;
}

void InvertedPageTable::print_bucket(int index, std::ostream& out) const {
    if (index < 0 || index >= bucket_count_) {
        out << "   [ERROR] Invalid bucket index: " << index << "\n";
        return;
    }

    const Entry& current = buckets_[index];
    if (!current.is_valid) {
        if (current.is_tombstone) out << "      └── [TOMBSTONE]\n";
        else out << "      └── [EMPTY]\n";
        return;
    }

    out << "      └── Slot " << index
        << ": [PID:" << current.pid
        << ", VPN:" << current.vpn
        << ", PFN:" << current.pfn << "]\n";
}

} // namespace paging
