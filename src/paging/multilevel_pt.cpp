/**
 * @file multilevel_pt.cpp
 * @brief Implementation of the two-level hierarchical page table.
 */

#include "paging/multilevel_pt.h"
#include "core/address_utils.h"

namespace paging {

MultiLevelPageTable::MultiLevelPageTable()
    : root_(new PageDirectory())
{
}

MultiLevelPageTable::~MultiLevelPageTable() {
    // Walk the directory and free all allocated page tables
    for (int i = 0; i < SimConfig::ENTRIES_PER_TABLE; ++i) {
        if (root_->tables[i] != nullptr) {
            delete root_->tables[i];
            root_->tables[i] = nullptr;
        }
    }
    delete root_;
}

MultiLevelPageTable::LookupResult MultiLevelPageTable::translate(u32 virtual_addr) const {
    int dir_idx = addr::dir_index(virtual_addr);
    int tbl_idx = addr::table_index(virtual_addr);

    // Check if page table exists at this directory slot
    if (root_->tables[dir_idx] == nullptr) {
        return {false, 0};
    }

    // Check if the PTE is valid
    const PageTableEntry& pte = root_->tables[dir_idx]->entries[tbl_idx];
    if (!pte.valid) {
        return {false, 0};
    }

    return {true, pte.frame};
}

void MultiLevelPageTable::map(u32 virtual_addr, pfn_t frame) {
    int dir_idx = addr::dir_index(virtual_addr);
    int tbl_idx = addr::table_index(virtual_addr);

    // Lazy-allocate page table if needed (demand paging)
    if (root_->tables[dir_idx] == nullptr) {
        root_->tables[dir_idx] = new PageTable();
    }

    // Set the mapping
    PageTableEntry& pte = root_->tables[dir_idx]->entries[tbl_idx];
    pte.frame = frame;
    pte.valid = true;
}

void MultiLevelPageTable::unmap(u32 virtual_addr) {
    int dir_idx = addr::dir_index(virtual_addr);
    int tbl_idx = addr::table_index(virtual_addr);

    if (root_->tables[dir_idx] == nullptr) {
        return;  // Nothing to unmap
    }

    PageTableEntry& pte = root_->tables[dir_idx]->entries[tbl_idx];
    pte.valid = false;
    pte.frame = 0;
}

void MultiLevelPageTable::unmap_vpn(vpn_t vpn) {
    // Reconstruct directory and table indices from VPN
    // VPN = (dir_index << 10) | table_index  (for 10-10-12 split)
    int dir_idx = static_cast<int>((vpn >> 10) & 0x3FF);
    int tbl_idx = static_cast<int>(vpn & 0x3FF);

    if (root_->tables[dir_idx] == nullptr) {
        return;
    }

    PageTableEntry& pte = root_->tables[dir_idx]->entries[tbl_idx];
    pte.valid = false;
    pte.frame = 0;
}

bool MultiLevelPageTable::is_mapped(u32 virtual_addr) const {
    int dir_idx = addr::dir_index(virtual_addr);
    int tbl_idx = addr::table_index(virtual_addr);

    if (root_->tables[dir_idx] == nullptr) {
        return false;
    }

    return root_->tables[dir_idx]->entries[tbl_idx].valid;
}

} // namespace paging
