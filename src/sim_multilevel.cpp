/**
 * @file sim_multilevel.cpp
 * @brief Multi-Level Paging + LRU Eviction Simulator (replaces main_m4.cpp)
 *
 * This is the main entry point for the two-level paging simulation mode.
 * It combines:
 *   - Two-level page table (Page Directory -> Page Table, 10-10-12 split)
 *   - Physical frame table with reverse-map ownership
 *   - LRU page replacement with automatic PTE invalidation
 *
 * Runs a deterministic 3-phase scenario:
 *   Phase 1: Fill all frames (saturate memory)
 *   Phase 2: Refresh VPN 0 (update its LRU timestamp)
 *   Phase 3: Access VPN 64 (force eviction — VPN 1 should be the victim)
 *
 * Architecture: Zero global state. All simulation components are
 * instantiated in main() and passed by reference where needed.
 */

#include "core/types.h"
#include "core/config.h"
#include "core/physical_memory.h"
#include "core/address_utils.h"
#include "core/stats.h"
#include "paging/multilevel_pt.h"
#include "algorithms/lru.h"

#include <iostream>
#include <iomanip>
#include <cstdio>
#include <cstdint>
#include <atomic>
#include <shared_mutex>
#include <mutex>

using namespace paging;

// --- M4 uses 64 frames (larger than M3's 32) ---
constexpr int NUM_FRAMES = 64;

// --- Global Simulation Lock ---
static std::shared_mutex sim_mutex;

/**
 * @brief Evict the LRU frame and invalidate its old PTE.
 *
 * Uses the reverse-map pattern: each frame stores its owner VPN,
 * so we can find and invalidate the old PTE in O(1) without
 * scanning the entire page table tree.
 *
 * @return The frame ID of the evicted (now-free) frame.
 */
static frame_id_t evict_lru(
        PhysicalMemory& mem,
        MultiLevelPageTable& pt,
        LruPolicy& policy,
        SimStats& stats)
{
    frame_id_t victim = policy.select_victim(mem);

    if (victim == INVALID_FRAME) {
        std::cerr << "Error: Memory is full but no pages to evict!" << std::endl;
        exit(1);
    }

    const auto& fi = mem.info(victim);
    int min_time = fi.last_access_time;
    vpn_t old_vpn = fi.owner_vpn;

    // Invalidate the old PTE using the reverse map
    pt.unmap_vpn(old_vpn);

    std::cout << "\033[1;33m  [EVICT] Frame " << victim
              << " was owning VPN " << old_vpn
              << " (Time: " << min_time << ")\033[0m" << std::endl;

    stats.evictions++;
    return victim;
}

/**
 * @brief Allocate a frame for a given VPN, evicting if necessary.
 */
static frame_id_t allocate_frame_for(
        vpn_t vpn,
        PhysicalMemory& mem,
        MultiLevelPageTable& pt,
        LruPolicy& policy,
        SimStats& stats,
        int current_clock)
{
    // Try free frame first
    frame_id_t frame = mem.allocate();

    if (frame == INVALID_FRAME) {
        // No free frames -> evict LRU victim
        frame = evict_lru(mem, pt, policy, stats);
    }
    
    auto& fi = mem.info(frame);
    fi.is_free = false;
    fi.owner_vpn = vpn;
    fi.owner_pid = 0;
    fi.last_access_time = current_clock;

    return frame;
}

/**
 * @brief Translate a virtual address through the two-level page table.
 *
 * On miss: allocates a frame (with eviction if needed) and maps the PTE.
 * On hit: refreshes the frame's LRU timestamp.
 *
 * @return The physical frame number.
 */
static pfn_t translate_address(
        uint32_t virtual_addr,
        MultiLevelPageTable& pt,
        PhysicalMemory& mem,
        LruPolicy& policy,
        SimStats& stats,
        std::atomic<int>& clock)
{
    std::unique_lock<std::shared_mutex> lock(sim_mutex);
    
    int current_clock = ++clock;
    stats.translations++;

    vpn_t vpn = addr::get_vpn(virtual_addr);

    std::cout << "Time: " << std::setw(3) << current_clock
              << " | Req: 0x" << std::hex << virtual_addr << std::dec
              << " (VPN: " << vpn << ") ... ";

    // 1. Try translation
    auto result = pt.translate(virtual_addr);

    if (!result.hit) {
        // MISS -> allocate frame and map
        std::cout << "\033[1;31mMISS\033[0m -> ";
        stats.page_faults++;

        frame_id_t new_frame = allocate_frame_for(vpn, mem, pt, policy, stats, current_clock);
        pt.map(virtual_addr, static_cast<pfn_t>(new_frame));

        policy.on_access(new_frame, current_clock);

        std::cout << "Allocated Frame " << new_frame << std::endl;
        return static_cast<pfn_t>(new_frame);
    }

    // HIT -> update LRU timestamp
    pfn_t frame = result.frame;
    mem.info(static_cast<frame_id_t>(frame)).last_access_time = current_clock;
    policy.on_access(static_cast<frame_id_t>(frame), current_clock);

    std::cout << "\033[1;32mHIT\033[0m  -> Frame " << frame << std::endl;
    return frame;
}

// ============================================================
//   Main Entry Point
// ============================================================

int main() {
    printf("=== Milestone 4: Multi-Level Paging + LRU ===\n");
    printf("RAM Size: %d Frames\n\n", NUM_FRAMES);

    // --- Instantiate all components (no globals) ---
    PhysicalMemory mem(NUM_FRAMES);
    MultiLevelPageTable pt;
    LruPolicy policy;
    SimStats stats;
    std::atomic<int> clock(0);

    // Phase 1: Fill up memory (VPN 0 to 63)
    printf("--- Phase 1: Filling Memory ---\n");
    for (int i = 0; i < NUM_FRAMES; i++) {
        translate_address(i * 4096, pt, mem, policy, stats, clock);
    }

    // Phase 2: Access VPN 0 again to make it "Recent"
    // If LRU works, VPN 0 should NOT be evicted next. VPN 1 should be the victim.
    printf("\n--- Phase 2: Update VPN 0 Timestamp ---\n");
    translate_address(0x00000000, pt, mem, policy, stats, clock);

    // Phase 3: Force eviction (access VPN 64)
    // Memory is full. Who gets kicked out?
    // It should be VPN 1 (Time 2), because VPN 0 was just refreshed.
    printf("\n--- Phase 3: Force Eviction ---\n");
    translate_address(64 * 4096, pt, mem, policy, stats, clock);

    return 0;
}
