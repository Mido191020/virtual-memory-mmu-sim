/**
 * @file multilevel_pt.cpp
 * @brief Implementation of the two-level hierarchical page table.
 */

#include "paging/multilevel_pt.h"
#include "core/address_utils.h"

namespace paging {

MultiLevelPageTable::MultiLevelPageTable() {
    table_arena_.reserve(SimConfig::ENTRIES_PER_TABLE);
}

MultiLevelPageTable::~MultiLevelPageTable() {
    // Vector automatically cleans up PageTables
}

MultiLevelPageTable::LookupResult MultiLevelPageTable::translate(u32 virtual_addr) const {
    int dir_idx = addr::dir_index(virtual_addr);
    int tbl_idx = addr::table_index(virtual_addr);

    int arena_idx = root_.table_indices[dir_idx];
    if (arena_idx == -1) {
        return {false, 0};
    }

    const PageTableEntry& pte = table_arena_[arena_idx].entries[tbl_idx];
    if (!pte.valid) {
        return {false, 0};
    }

    return {true, pte.frame};
}

void MultiLevelPageTable::map(u32 virtual_addr, pfn_t frame) {
    int dir_idx = addr::dir_index(virtual_addr);
    int tbl_idx = addr::table_index(virtual_addr);

    int arena_idx = root_.table_indices[dir_idx];
    if (arena_idx == -1) {
        table_arena_.push_back(PageTable());
        arena_idx = static_cast<int>(table_arena_.size() - 1);
        root_.table_indices[dir_idx] = arena_idx;
    }

    PageTableEntry& pte = table_arena_[arena_idx].entries[tbl_idx];
    pte.frame = frame;
    pte.valid = true;
}

void MultiLevelPageTable::unmap(u32 virtual_addr) {
    int dir_idx = addr::dir_index(virtual_addr);
    int tbl_idx = addr::table_index(virtual_addr);

    int arena_idx = root_.table_indices[dir_idx];
    if (arena_idx == -1) {
        return;
    }

    PageTableEntry& pte = table_arena_[arena_idx].entries[tbl_idx];
    pte.valid = false;
    pte.frame = 0;
}

void MultiLevelPageTable::unmap_vpn(vpn_t vpn) {
    int dir_idx = static_cast<int>((vpn >> 10) & 0x3FF);
    int tbl_idx = static_cast<int>(vpn & 0x3FF);

    int arena_idx = root_.table_indices[dir_idx];
    if (arena_idx == -1) {
        return;
    }

    PageTableEntry& pte = table_arena_[arena_idx].entries[tbl_idx];
    pte.valid = false;
    pte.frame = 0;
}

bool MultiLevelPageTable::is_mapped(u32 virtual_addr) const {
    int dir_idx = addr::dir_index(virtual_addr);
    int tbl_idx = addr::table_index(virtual_addr);

    int arena_idx = root_.table_indices[dir_idx];
    if (arena_idx == -1) {
        return false;
    }

    return table_arena_[arena_idx].entries[tbl_idx].valid;
}

} // namespace paging
