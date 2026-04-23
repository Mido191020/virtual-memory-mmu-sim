/**
 * @file trace_reader.cpp
 * @brief Implementation of trace file parsing and generation.
 */

#include "io/trace_reader.h"
#include "core/address_utils.h"
#include <fstream>
#include <sstream>
#include <iostream>

namespace paging { namespace io {

std::vector<TraceCommand> parse_trace_file(const std::string& filepath) {
    std::vector<TraceCommand> commands;

    std::ifstream file(filepath);
    if (!file.is_open()) {
        std::cerr << "Warning: Cannot open trace file: " << filepath << "\n";
        return commands;
    }

    char op;
    proc_id_t pid;
    std::string hex_addr;
    char data;

    while (file >> op >> pid >> hex_addr) {
        TraceCommand cmd;
        cmd.operation = op;
        cmd.pid = pid;
        cmd.va = addr::hex_to_u64(hex_addr);

        if (op == 'W' || op == 'w') {
            file >> data;
            cmd.data = data;
        }

        commands.push_back(cmd);
    }

    return commands;
}

void generate_tlb_batch_trace(const std::string& filepath) {
    std::ofstream out(filepath);
    if (!out.is_open()) return;

    // Scenario: Fill 4-entry TLB, force eviction with 5th page,
    // then verify state with reads and visualizations.
    out << "W 1 0x1000 A\n"   // Page 1
        << "W 1 0x2000 B\n"   // Page 2
        << "W 1 0x3000 C\n"   // Page 3
        << "W 1 0x4000 D\n"   // Page 4 (TLB full)
        << "V 1 0x1000\n"     // Visualize Page 1 (should be hit)
        << "W 1 0x5000 E\n"   // Page 5 -> evicts LRU
        << "V 1 0x5000\n"     // Visualize Page 5
        << "R 1 0x2000\n";    // Read Page 2
}

void generate_sequential_trace(const std::string& filepath, int count) {
    std::ofstream out(filepath);
    if (!out.is_open()) return;

    for (int i = 0; i < count; ++i) {
        u64 addr = static_cast<u64>(i) * 4096;
        out << "W 1 0x" << std::hex << addr << " " << static_cast<char>('A' + (i % 26)) << "\n";
    }
}

}} // namespace paging::io
