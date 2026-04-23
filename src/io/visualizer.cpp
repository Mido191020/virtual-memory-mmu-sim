/**
 * @file visualizer.cpp
 * @brief Implementation of multi-level page table visualization.
 *
 * The IPT visualizer is a template function defined in the header.
 * This file implements only the non-template multilevel visualizer.
 */

#include "io/visualizer.h"
#include "paging/multilevel_pt.h"
#include "core/address_utils.h"
#include <iomanip>

namespace paging { namespace viz {

void visualize_multilevel_translation(
        u32 va,
        const MultiLevelPageTable& pt,
        std::ostream& out)
{
    int dir_idx = addr::dir_index(va);
    int tbl_idx = addr::table_index(va);
    u64 offset  = addr::get_offset(va);
    vpn_t vpn   = addr::get_vpn(va);

    out << "\n   [VISUALIZER] Inspecting VA: 0x" << std::hex << va << std::dec << "\n";
    out << "   ├── 1. Directory Index: " << dir_idx << "\n";
    out << "   ├── 2. Table Index:     " << tbl_idx << "\n";
    out << "   ├── 3. VPN:             " << vpn << "\n";

    auto result = pt.translate(va);

    if (result.hit) {
        out << "   ├── [\033[1;32mHIT\033[0m] Frame " << result.frame << "\n";
        out << "   └── Physical Address: 0x" << std::hex
            << addr::make_pa(result.frame, offset) << std::dec << "\n";
    } else {
        out << "   ├── [\033[1;31mMISS\033[0m] Page not mapped\n";
        out << "   └── Page Fault would occur here.\n";
    }
}

}} // namespace paging::viz
