#ifndef PAGING_IO_VISUALIZER_H
#define PAGING_IO_VISUALIZER_H

/**
 * @file visualizer.h
 * @brief Debug visualization for paging internals.
 *
 * Provides side-effect-free inspection of the translation pipeline:
 *   - TLB state dump
 *   - IPT hash-chain traversal display
 *   - Multi-level page tree walk display
 *
 * All functions are read-only — they never modify simulation state.
 * This was a bug in the original code where Visualize_Translation()
 * called TLB_Lookup with mutation enabled.
 */

#include "core/types.h"
#include "paging/inverted_pt.h"
#include "tlb/tlb_cache.h"
#include "paging/multilevel_pt.h"
#include <iostream>

namespace paging { namespace viz {

/**
 * @brief Visualize the full IPT+TLB translation path for a given address.
 *
 * Shows:
 *   1. TLB lookup result (hit/miss) — non-mutating
 *   2. Hash computation and bucket index
 *   3. Chain traversal with match/no-match annotations
 *
 * @param pid   Process ID
 * @param va    Virtual address to inspect
 * @param tlb   TLB cache (peeked without LRU update)
 * @param ipt   Inverted page table (read-only lookup)
 * @param clock Current global clock
 * @param out   Output stream
 */
template <std::size_t TlbSize>
void visualize_ipt_translation(
        proc_id_t pid, u64 va,
        TlbCache<TlbSize>& tlb,
        const InvertedPageTable& ipt,
        u64 clock,
        std::ostream& out = std::cout)
{
    vpn_t vpn = va >> 12;

    out << "\n   [VISUALIZER] Inspecting PID: " << pid
        << " VA: 0x" << std::hex << va << std::dec << "\n";

    // Step 1: TLB check (non-mutating peek)
    u64 tlb_pfn = 0;
    if (tlb.lookup(pid, vpn, false, clock, tlb_pfn)) {
        out << "   └── TLB: HIT! \xF0\x9F\x8E\xAF -> Frame " << tlb_pfn << "\n";
    } else {
        out << "   └── TLB: MISS \xE2\x9D\x8C -> Searching Inverted Page Table...\n";

        // Step 2: Show hash computation
        int idx = ipt.hash(pid, vpn);
        out << "       └── Hashing: (" << pid << "^" << vpn
            << ") % " << ipt.bucket_count() << " = Bucket " << idx << "\n";

        // Step 3: Show bucket chain
        auto result = ipt.lookup(pid, vpn);
        if (result.has_value()) {
            out << "           └── MATCH found! (Frame " << result.value() << ")\n";
        } else {
            out << "           └── Not found (Page Fault will trigger).\n";
        }
    }
}

/**
 * @brief Visualize a multi-level page table walk.
 *
 * Shows the two-level tree traversal:
 *   1. Directory index extraction
 *   2. Page table lookup
 *   3. PTE validity check
 *   4. Frame result or fault indication
 */
void visualize_multilevel_translation(
        u32 va,
        const MultiLevelPageTable& pt,
        std::ostream& out = std::cout);

}} // namespace paging::viz

#endif // PAGING_IO_VISUALIZER_H
