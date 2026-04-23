/**
 * @file sim_ipt.cpp
 * @brief Inverted Page Table + TLB Simulator (replaces main_m3.cpp)
 *
 * This is the main entry point for the IPT+TLB simulation mode.
 * It combines:
 *   - Inverted Page Table (hash-based VPN->PFN mapping)
 *   - Translation Lookaside Buffer (associative cache with LRU)
 *   - Interactive CLI with Store/Load/Visualize/Batch modes
 *
 * Architecture: Zero global state. All simulation components are
 * instantiated in main() and passed by reference where needed.
 *
 * This file is a thin composition layer — all logic lives in the modules:
 *   core/       — types, config, physical memory, stats
 *   paging/     — inverted page table
 *   tlb/        — TLB cache
 *   algorithms/ — LRU replacement policy
 *   io/         — trace reader, visualizer
 */

#include "core/types.h"
#include "core/config.h"
#include "core/physical_memory.h"
#include "core/address_utils.h"
#include "core/stats.h"
#include "paging/inverted_pt.h"
#include "tlb/tlb_cache.h"
#include "io/trace_reader.h"
#include "io/visualizer.h"

#include <iostream>
#include <string>
#include <iomanip>
#include <atomic>
#include <shared_mutex>
#include <mutex>

using namespace paging;

// --- TLB size is a compile-time constant (template parameter) ---
constexpr std::size_t TLB_SIZE = 4;

// --- Global Simulation Lock ---
static std::shared_mutex sim_mutex;

/**
 * @brief Translate a virtual address through the TLB + IPT pipeline.
 *
 * Fast path: TLB hit -> return PA immediately.
 * Slow path: TLB miss -> IPT lookup -> allocate on fault -> update TLB.
 *
 * @return Physical address, or empty optional on OOM.
 */
static TranslationResult translate_with_tlb(
        proc_id_t pid, u64 va,
        TlbCache<TLB_SIZE>& tlb,
        InvertedPageTable& ipt,
        PhysicalMemory& mem,
        SimStats& stats,
        std::atomic<int>& clock)
{
    // Write lock because we update clock, stats, and potentially tlb/mem
    std::unique_lock<std::shared_mutex> lock(sim_mutex);
    
    int current_clock = ++clock;
    stats.translations++;

    vpn_t vpn   = addr::get_vpn(va);
    u64   offset = addr::get_offset(va);

    // Step 1: TLB fast path
    u64 tlb_pfn = 0;
    if (tlb.lookup(pid, vpn, true, current_clock, tlb_pfn)) {
        stats.tlb_hits++;
        return addr::make_pa(tlb_pfn, offset);
    }

    // Step 2: TLB miss -> IPT slow path
    stats.tlb_misses++;

    auto ipt_result = ipt.lookup(pid, vpn);
    pfn_t pfn;

    if (ipt_result.has_value()) {
        pfn = ipt_result.value();
    } else {
        // Page fault -> allocate a new frame
        stats.page_faults++;
        frame_id_t new_frame = mem.allocate();

        if (new_frame == INVALID_FRAME) {
            std::cout << "CRITICAL ERROR: Out of RAM!\n";
            return std::nullopt;
        }

        // Record ownership
        auto& fi = mem.info(new_frame);
        fi.owner_vpn = vpn;
        fi.owner_pid = pid;
        fi.last_access_time = current_clock;

        ipt.insert(pid, vpn, static_cast<pfn_t>(new_frame));
        pfn = static_cast<pfn_t>(new_frame);
    }

    // Step 3: Update TLB with the new/found mapping
    tlb.update(pid, vpn, pfn, current_clock);

    return addr::make_pa(pfn, offset);
}

/**
 * @brief Store a byte at a virtual address.
 */
static void store(proc_id_t pid, u64 va, char data,
                  TlbCache<TLB_SIZE>& tlb, InvertedPageTable& ipt,
                  PhysicalMemory& mem, SimStats& stats, std::atomic<int>& clock)
{
    auto result = translate_with_tlb(pid, va, tlb, ipt, mem, stats, clock);
    if (result.has_value()) {
        mem.store_byte(result.value(), static_cast<u8>(data));
        std::cout << "   [RAM] PID " << pid << " Stored '" << data
                  << "' at PA 0x" << std::hex << result.value() << std::dec << "\n";
    }
}

/**
 * @brief Load a byte from a virtual address.
 */
static char load(proc_id_t pid, u64 va,
                 TlbCache<TLB_SIZE>& tlb, InvertedPageTable& ipt,
                 PhysicalMemory& mem, SimStats& stats, std::atomic<int>& clock)
{
    auto result = translate_with_tlb(pid, va, tlb, ipt, mem, stats, clock);
    if (result.has_value()) {
        char val = static_cast<char>(mem.load_byte(result.value()));
        std::cout << "   [RAM] PID " << pid << " Loaded '" << val
                  << "' from PA 0x" << std::hex << result.value() << std::dec << "\n";
        return val;
    }
    return '?';
}

/**
 * @brief Run the built-in TLB batch test scenario.
 */
static void run_batch_test(TlbCache<TLB_SIZE>& tlb, InvertedPageTable& ipt,
                           PhysicalMemory& mem, SimStats& stats, std::atomic<int>& clock)
{
    std::cout << "\n=== RUNNING TLB BATCH TEST ===\n";

    // Generate the test trace file
    io::generate_tlb_batch_trace("input_tlb.txt");

    // Parse and execute
    auto commands = io::parse_trace_file("input_tlb.txt");

    for (const auto& cmd : commands) {
        std::cout << "\nCMD: " << cmd.operation << " PID:" << cmd.pid
                  << " VA:0x" << std::hex << cmd.va << std::dec << "\n";

        if (cmd.operation == 'W') {
            store(cmd.pid, cmd.va, cmd.data, tlb, ipt, mem, stats, clock);
        } else if (cmd.operation == 'R') {
            load(cmd.pid, cmd.va, tlb, ipt, mem, stats, clock);
        } else if (cmd.operation == 'V') {
            // Read lock for visualization
            std::shared_lock<std::shared_mutex> lock(sim_mutex);
            int current_clock = clock.load();
            viz::visualize_ipt_translation(cmd.pid, cmd.va, tlb, ipt, current_clock);
            tlb.print(std::cout, current_clock);
        }
    }

    std::cout << "\n=== STATS ===\n";
    std::cout << "TLB Hits: " << stats.tlb_hits << "\n";
    std::cout << "TLB Misses: " << stats.tlb_misses << "\n";
}

// ============================================================
//   Main Entry Point
// ============================================================

int main() {
    // --- Instantiate all simulation components (no globals) ---
    SimConfig  config;
    PhysicalMemory mem(config.total_frames, config.page_size);
    InvertedPageTable ipt(config.ipt_bucket_count);
    TlbCache<TLB_SIZE> tlb;
    SimStats stats;
    std::atomic<int> clock(0);

    std::cout << "System Booted. Inverted Page Table + TLB Ready.\n";

    int choice;
    do {
        std::cout << "\n========================================\n";
        std::cout << "   Memory Simulator (IPT + TLB + LRU)   \n";
        std::cout << "========================================\n";
        std::cout << "1. Run TLB/LRU Batch Test\n";
        std::cout << "2. Interactive Mode\n";
        std::cout << "3. Visualize Translation\n";
        std::cout << "0. Exit\n";
        std::cout << "Choice: ";
        std::cin >> choice;

        if (choice == 1) {
            run_batch_test(tlb, ipt, mem, stats, clock);
        }
        else if (choice == 2) {
            u64 pid;
            std::string hexVA;
            char op, val;
            std::cout << "Enter Op (W/R), PID, VA(Hex): ";
            std::cin >> op >> pid >> hexVA;
            u64 va = addr::hex_to_u64(hexVA);

            if (op == 'W' || op == 'w') {
                std::cout << "Value: ";
                std::cin >> val;
                store(pid, va, val, tlb, ipt, mem, stats, clock);
            } else {
                load(pid, va, tlb, ipt, mem, stats, clock);
            }
        }
        else if (choice == 3) {
            u64 pid;
            std::string hexVA;
            std::cout << "Enter PID and VA(Hex): ";
            std::cin >> pid >> hexVA;
            viz::visualize_ipt_translation(pid, addr::hex_to_u64(hexVA), tlb, ipt, clock);
            tlb.print(std::cout, clock);
        }

    } while (choice != 0);

    return 0;
}
