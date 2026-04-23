#ifndef PAGING_CORE_TYPES_H
#define PAGING_CORE_TYPES_H

/**
 * @file types.h
 * @brief Unified type aliases and constants for the paging simulator.
 *
 * Centralizes all type definitions that were previously scattered across
 * monolithic source files. Uses std::optional for translation results,
 * eliminating the ERR_PAGE_FAULT = (u64)-1 bug where -1 wraps to UINT64_MAX.
 */

#include <cstdint>
#include <optional>

namespace paging {

// --- Standardized Width Types ---
using u64 = std::uint64_t;
using u32 = std::uint32_t;
using u16 = std::uint16_t;
using u8  = std::uint8_t;

// --- Semantic Type Aliases ---
// These make function signatures self-documenting:
//   translate(proc_id_t, vpn_t) -> pfn_t   vs   translate(u64, u64) -> u64
using proc_id_t = u64;    // Process identifier
using vpn_t   = u64;    // Virtual Page Number
using pfn_t   = u64;    // Physical Frame Number
using pa_t    = u64;    // Physical Address

// --- Frame Identifier ---
// Signed so that -1 is a valid "no frame" sentinel for internal use.
using frame_id_t = int;
constexpr frame_id_t INVALID_FRAME = -1;

// --- Translation Result ---
// Functions that translate addresses return this instead of magic error codes.
// Empty optional = page fault / translation failure.
using TranslationResult = std::optional<pa_t>;

} // namespace paging

#endif // PAGING_CORE_TYPES_H
