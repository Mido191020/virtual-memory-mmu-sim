#ifndef PAGING_IO_TRACE_READER_H
#define PAGING_IO_TRACE_READER_H

/**
 * @file trace_reader.h
 * @brief Batch trace file reader for scripted simulation scenarios.
 *
 * Parses simple text-based trace files with commands:
 *   W <PID> <HEX_ADDR> <CHAR>   — Write (Store) a character
 *   R <PID> <HEX_ADDR>          — Read (Load) a character
 *   V <PID> <HEX_ADDR>          — Visualize translation path
 *
 * Extracted from the inline file I/O scattered across main_m3.cpp
 * and the milestone archive files.
 */

#include "core/types.h"
#include <string>
#include <vector>
#include <functional>

namespace paging { namespace io {

/**
 * @brief A single trace command parsed from a trace file.
 */
struct TraceCommand {
    char   operation = '\0';  // 'W', 'R', or 'V'
    proc_id_t pid       = 0;
    u64    va        = 0;
    char   data      = '\0';  // Only meaningful for 'W'
};

/**
 * @brief Parse a trace file into a vector of commands.
 * @param filepath  Path to the trace file
 * @return Vector of parsed commands (empty if file cannot be opened)
 */
std::vector<TraceCommand> parse_trace_file(const std::string& filepath);

/**
 * @brief Generate a built-in TLB stress-test trace file.
 *
 * Writes the same scenario as the original run_batch_test():
 *   - Fill TLB (4 entries)
 *   - Access 5th entry (force eviction)
 *   - Read back to verify
 *
 * @param filepath  Path to write the trace file
 */
void generate_tlb_batch_trace(const std::string& filepath);

/**
 * @brief Generate a built-in multi-level paging trace.
 *
 * This is not needed for the deterministic m4 scenario
 * (which is hardcoded), but provided for extensibility.
 *
 * @param filepath  Path to write the trace file
 * @param count     Number of sequential page accesses to generate
 */
void generate_sequential_trace(const std::string& filepath, int count);

}} // namespace paging::io

#endif // PAGING_IO_TRACE_READER_H
