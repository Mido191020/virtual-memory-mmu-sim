#ifndef PAGING_CORE_STATS_H
#define PAGING_CORE_STATS_H

/**
 * @file stats.h
 * @brief Simulation statistics counters and reporting.
 *
 * Replaces the bare global `int TLB_Hits = 0; int TLB_Misses = 0;`
 * with a structured, printable statistics object.
 */

#include <iostream>
#include <iomanip>

namespace paging {

/**
 * @brief Aggregates simulation performance counters.
 *
 * All counters are zero-initialized. Call print() for a formatted summary.
 */
struct SimStats {
    int tlb_hits    = 0;
    int tlb_misses  = 0;
    int page_faults = 0;
    int evictions   = 0;
    int translations = 0;

    /** TLB hit rate as a percentage (0-100). Returns 0 if no lookups occurred. */
    double tlb_hit_rate() const {
        int total = tlb_hits + tlb_misses;
        if (total == 0) return 0.0;
        return 100.0 * static_cast<double>(tlb_hits) / total;
    }

    /** Page fault rate as a percentage of total translations. */
    double fault_rate() const {
        if (translations == 0) return 0.0;
        return 100.0 * static_cast<double>(page_faults) / translations;
    }

    /** Print a formatted summary to the given output stream. */
    void print(std::ostream& out) const {
        out << "\n=== SIMULATION STATS ===" << std::endl;
        out << "Translations : " << translations << std::endl;
        out << "TLB Hits     : " << tlb_hits << std::endl;
        out << "TLB Misses   : " << tlb_misses << std::endl;
        out << "TLB Hit Rate : " << std::fixed << std::setprecision(1)
            << tlb_hit_rate() << "%" << std::endl;
        out << "Page Faults  : " << page_faults << std::endl;
        out << "Evictions    : " << evictions << std::endl;
        out << "========================" << std::endl;
    }

    /** Reset all counters to zero. */
    void reset() {
        tlb_hits = 0;
        tlb_misses = 0;
        page_faults = 0;
        evictions = 0;
        translations = 0;
    }
};

} // namespace paging

#endif // PAGING_CORE_STATS_H
