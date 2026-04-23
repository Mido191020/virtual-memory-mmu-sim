#ifndef PAGING_CORE_ADDRESS_UTILS_H
#define PAGING_CORE_ADDRESS_UTILS_H

/**
 * @file address_utils.h
 * @brief Bitwise address extraction and construction helpers.
 *
 * These functions were duplicated 5+ times across the codebase
 * (main_m3, main_m4, and all milestone archives). This is the single
 * source of truth for all address arithmetic.
 *
 * All functions are constexpr for compile-time evaluation where possible.
 */

#include "types.h"
#include "config.h"
#include <string>

namespace paging { namespace addr {

// --- Generic Helpers (any paging scheme) ---

/** Extract the Virtual Page Number from a virtual address (drop offset bits). */
constexpr vpn_t get_vpn(u64 va) {
    return va >> 12;
}

/** Extract the page offset (bottom 12 bits). */
constexpr u64 get_offset(u64 va) {
    return va & 0xFFF;
}

/** Construct a physical address from a frame number and offset. */
constexpr pa_t make_pa(pfn_t frame, u64 offset) {
    return (frame << 12) | offset;
}

// --- 32-bit Two-Level Paging Helpers (10-10-12 split) ---

/** Extract the Page Directory index (top 10 bits of 32-bit VA). */
constexpr int dir_index(u32 va) {
    return static_cast<int>((va >> SimConfig::DIR_SHIFT) & 0x3FF);
}

/** Extract the Page Table index (middle 10 bits of 32-bit VA). */
constexpr int table_index(u32 va) {
    return static_cast<int>((va >> SimConfig::TABLE_SHIFT) & 0x3FF);
}

// --- Hex String Parsing ---

/** Convert a hex string (e.g., "0x1000") to a u64 integer. */
inline u64 hex_to_u64(const std::string& hex_str) {
    return std::stoull(hex_str, nullptr, 16);
}

}} // namespace paging::addr

#endif // PAGING_CORE_ADDRESS_UTILS_H
