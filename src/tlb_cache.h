#ifndef TLB_CACHE_H
#define TLB_CACHE_H

#include <cstddef>
#include <cstdint>
#include <iostream>

template <std::size_t Size>
class TlbCache {
public:
    struct Entry {
        std::uint64_t pid = 0;
        std::uint64_t vpn = 0;
        std::uint64_t pfn = 0;
        bool is_valid = false;
        std::uint64_t timestamp = 0;
    };

    bool lookup(std::uint64_t pid, std::uint64_t vpn, bool update_lru, std::uint64_t access_time, std::uint64_t& out_pfn) {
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

    void update(std::uint64_t pid, std::uint64_t vpn, std::uint64_t pfn, std::uint64_t access_time) {
        for (std::size_t i = 0; i < Size; ++i) {
            Entry& entry = entries_[i];
            if (!entry.is_valid) {
                entry.pid = pid;
                entry.vpn = vpn;
                entry.pfn = pfn;
                entry.is_valid = true;
                entry.timestamp = access_time;
                return;
            }
        }

        std::size_t victim_index = 0;
        std::uint64_t min_time = entries_[0].timestamp;
        for (std::size_t i = 1; i < Size; ++i) {
            if (entries_[i].timestamp < min_time) {
                min_time = entries_[i].timestamp;
                victim_index = i;
            }
        }

        Entry& victim = entries_[victim_index];
        victim.pid = pid;
        victim.vpn = vpn;
        victim.pfn = pfn;
        victim.is_valid = true;
        victim.timestamp = access_time;
    }

    void reset() {
        for (std::size_t i = 0; i < Size; ++i) {
            entries_[i] = Entry{};
        }
    }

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

#endif
