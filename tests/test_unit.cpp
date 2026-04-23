/**
 * @file test_unit.cpp
 * @brief Minimal unit test suite for the paging simulator core.
 *
 * Uses simple assert-based testing (no external framework dependency).
 * Each test function exercises one module in isolation, verifying
 * that the refactored code preserves the original behavior.
 *
 * Run: ./build/paging_tests
 * Expected output: all [PASS] messages, exit code 0.
 */

#include "core/types.h"
#include "core/config.h"
#include "core/address_utils.h"
#include "core/physical_memory.h"
#include "core/stats.h"
#include "paging/inverted_pt.h"
#include "paging/multilevel_pt.h"
#include "tlb/tlb_cache.h"
#include "algorithms/lru.h"

#include <iostream>
#include <cassert>
#include <sstream>

using namespace paging;

// ─── Test Helpers ────────────────────────────────────────────

static int tests_passed = 0;
static int tests_total  = 0;

#define TEST(name) \
    do { \
        tests_total++; \
        std::cout << "  Testing: " << #name << "... "; \
        try { \
            test_##name(); \
            std::cout << "\033[1;32m[PASS]\033[0m\n"; \
            tests_passed++; \
        } catch (const std::exception& e) { \
            std::cout << "\033[1;31m[FAIL]\033[0m " << e.what() << "\n"; \
        } catch (...) { \
            std::cout << "\033[1;31m[FAIL]\033[0m Unknown error\n"; \
        } \
    } while(0)

// ─── Address Utilities ───────────────────────────────────────

static void test_vpn_extraction() {
    // VA 0x1000 = page 1, offset 0
    assert(addr::get_vpn(0x1000) == 1);
    assert(addr::get_offset(0x1000) == 0);

    // VA 0x1ABC = page 1, offset 0xABC
    assert(addr::get_vpn(0x1ABC) == 1);
    assert(addr::get_offset(0x1ABC) == 0xABC);

    // VA 0x0 = page 0, offset 0
    assert(addr::get_vpn(0x0) == 0);
    assert(addr::get_offset(0x0) == 0);

    // VA 0xFFFFF = page 255, offset 0xFFF
    assert(addr::get_vpn(0xFFFFF) == 0xFF);
    assert(addr::get_offset(0xFFFFF) == 0xFFF);
}

static void test_pa_construction() {
    // Frame 0, offset 0 -> PA 0
    assert(addr::make_pa(0, 0) == 0);

    // Frame 1, offset 0 -> PA 0x1000
    assert(addr::make_pa(1, 0) == 0x1000);

    // Frame 5, offset 0x100 -> PA 0x5100
    assert(addr::make_pa(5, 0x100) == 0x5100);

    // Roundtrip: construct PA, then extract frame and offset
    pa_t pa = addr::make_pa(42, 0x3FF);
    assert(addr::get_vpn(pa) == 42);
    assert(addr::get_offset(pa) == 0x3FF);
}

static void test_dir_table_index() {
    // VA 0x00400000: dir=1, table=0
    assert(addr::dir_index(0x00400000) == 1);
    assert(addr::table_index(0x00400000) == 0);

    // VA 0x00001000: dir=0, table=1
    assert(addr::dir_index(0x00001000) == 0);
    assert(addr::table_index(0x00001000) == 1);

    // VA 0x00000000: dir=0, table=0
    assert(addr::dir_index(0x00000000) == 0);
    assert(addr::table_index(0x00000000) == 0);
}

static void test_hex_parsing() {
    assert(addr::hex_to_u64("0x1000") == 0x1000);
    assert(addr::hex_to_u64("0xFFFF") == 0xFFFF);
    assert(addr::hex_to_u64("0x0") == 0);
}

// ─── Physical Memory ────────────────────────────────────────

static void test_memory_allocation() {
    PhysicalMemory mem(4);  // 4 frames

    // Should allocate frames 0-3
    assert(mem.allocate() == 0);
    assert(mem.allocate() == 1);
    assert(mem.allocate() == 2);
    assert(mem.allocate() == 3);

    // Should be out of frames
    assert(mem.allocate() == INVALID_FRAME);
    assert(mem.free_count() == 0);

    // Release frame 2 and reallocate
    mem.release(2);
    assert(mem.free_count() == 1);
    assert(mem.allocate() == 2);
}

static void test_memory_store_load() {
    PhysicalMemory mem(2);  // 2 frames, 8192 bytes

    mem.store_byte(0, 'A');
    mem.store_byte(4095, 'B');
    mem.store_byte(4096, 'C');

    assert(mem.load_byte(0) == 'A');
    assert(mem.load_byte(4095) == 'B');
    assert(mem.load_byte(4096) == 'C');
}

static void test_memory_bounds_check() {
    PhysicalMemory mem(1);  // 1 frame = 4096 bytes

    bool threw = false;
    try {
        mem.store_byte(4096, 'X');  // Out of bounds
    } catch (const std::out_of_range&) {
        threw = true;
    }
    assert(threw);
}

static void test_frame_metadata() {
    PhysicalMemory mem(4);

    frame_id_t f = mem.allocate();
    auto& fi = mem.info(f);
    fi.owner_vpn = 42;
    fi.owner_pid = 1;
    fi.last_access_time = 100;

    assert(mem.info(f).owner_vpn == 42);
    assert(mem.info(f).owner_pid == 1);
    assert(mem.info(f).last_access_time == 100);
}

// ─── Inverted Page Table ─────────────────────────────────────

static void test_ipt_insert_lookup() {
    InvertedPageTable ipt(10);

    // Insert and find
    ipt.insert(1, 5, 10);  // PID=1, VPN=5, PFN=10
    auto result = ipt.lookup(1, 5);
    assert(result.has_value());
    assert(result.value() == 10);

    // Miss for different PID
    assert(!ipt.lookup(2, 5).has_value());

    // Miss for different VPN
    assert(!ipt.lookup(1, 6).has_value());
}

static void test_ipt_collision() {
    InvertedPageTable ipt(10);

    // Force collision: (1^10)%10 = 11%10 = 1, (1^0)%10 = 1%10 = 1
    ipt.insert(1, 10, 100);
    ipt.insert(1, 0, 200);

    assert(ipt.lookup(1, 10).value() == 100);
    assert(ipt.lookup(1, 0).value() == 200);
}

static void test_ipt_update() {
    InvertedPageTable ipt(10);

    ipt.insert(1, 5, 10);
    assert(ipt.lookup(1, 5).value() == 10);

    // Update same key with new PFN
    ipt.insert(1, 5, 20);
    assert(ipt.lookup(1, 5).value() == 20);
}

static void test_ipt_remove() {
    InvertedPageTable ipt(10);

    ipt.insert(1, 5, 10);
    assert(ipt.lookup(1, 5).has_value());

    bool removed = ipt.remove(1, 5);
    assert(removed);
    assert(!ipt.lookup(1, 5).has_value());

    // Remove non-existent
    assert(!ipt.remove(1, 5));
}

// ─── Multi-Level Page Table ──────────────────────────────────

static void test_multilevel_map_translate() {
    MultiLevelPageTable pt;

    // Initially unmapped
    auto r1 = pt.translate(0x1000);
    assert(!r1.hit);

    // Map and verify
    pt.map(0x1000, 42);
    auto r2 = pt.translate(0x1000);
    assert(r2.hit);
    assert(r2.frame == 42);
}

static void test_multilevel_unmap() {
    MultiLevelPageTable pt;

    pt.map(0x1000, 42);
    assert(pt.translate(0x1000).hit);

    pt.unmap(0x1000);
    assert(!pt.translate(0x1000).hit);
}

static void test_multilevel_unmap_vpn() {
    MultiLevelPageTable pt;

    // VPN 1 = VA 0x1000
    pt.map(0x1000, 42);
    assert(pt.translate(0x1000).hit);

    pt.unmap_vpn(1);  // VPN 1
    assert(!pt.translate(0x1000).hit);
}

static void test_multilevel_lazy_alloc() {
    MultiLevelPageTable pt;

    // Map to a distant directory index
    pt.map(0x00400000, 7);  // dir_index=1
    auto r = pt.translate(0x00400000);
    assert(r.hit);
    assert(r.frame == 7);
}

// ─── TLB Cache ───────────────────────────────────────────────

static void test_tlb_hit_miss() {
    TlbCache<4> tlb;
    u64 pfn = 0;

    // Miss on empty TLB
    assert(!tlb.lookup(1, 5, true, 1, pfn));

    // Insert and hit
    tlb.update(1, 5, 42, 1);
    assert(tlb.lookup(1, 5, true, 2, pfn));
    assert(pfn == 42);
}

static void test_tlb_lru_eviction() {
    TlbCache<4> tlb;
    u64 pfn = 0;

    // Fill TLB: VPN 0,1,2,3 at times 1,2,3,4
    tlb.update(1, 0, 100, 1);
    tlb.update(1, 1, 101, 2);
    tlb.update(1, 2, 102, 3);
    tlb.update(1, 3, 103, 4);

    // Insert 5th entry -> should evict VPN 0 (time=1, oldest)
    tlb.update(1, 4, 104, 5);

    // VPN 0 should be evicted
    assert(!tlb.lookup(1, 0, false, 5, pfn));

    // VPN 4 should be present
    assert(tlb.lookup(1, 4, false, 5, pfn));
    assert(pfn == 104);

    // VPN 1,2,3 should still be present
    assert(tlb.lookup(1, 1, false, 5, pfn));
    assert(tlb.lookup(1, 2, false, 5, pfn));
    assert(tlb.lookup(1, 3, false, 5, pfn));
}

static void test_tlb_non_mutating_peek() {
    TlbCache<4> tlb;
    u64 pfn = 0;

    tlb.update(1, 0, 100, 1);

    // Peek without updating LRU (update_lru = false)
    assert(tlb.lookup(1, 0, false, 999, pfn));
    assert(pfn == 100);

    // The timestamp should NOT have been updated to 999
    // Insert 3 more entries at later times
    tlb.update(1, 1, 101, 10);
    tlb.update(1, 2, 102, 20);
    tlb.update(1, 3, 103, 30);

    // Insert 5th -> should evict VPN 0 (still at time=1, not 999)
    tlb.update(1, 4, 104, 40);
    assert(!tlb.lookup(1, 0, false, 40, pfn));  // VPN 0 was evicted
}

// ─── LRU Policy ──────────────────────────────────────────────

static void test_lru_victim_selection() {
    PhysicalMemory mem(4);

    // Allocate all frames with ascending timestamps
    for (int i = 0; i < 4; i++) {
        frame_id_t f = mem.allocate();
        auto& fi = mem.info(f);
        fi.last_access_time = (i + 1) * 10;  // 10, 20, 30, 40
    }

    LruPolicy policy;
    frame_id_t victim = policy.select_victim(mem);

    // Frame 0 has time=10 (oldest) -> should be the victim
    assert(victim == 0);
}

static void test_lru_refresh_changes_victim() {
    PhysicalMemory mem(4);

    for (int i = 0; i < 4; i++) {
        frame_id_t f = mem.allocate();
        mem.info(f).last_access_time = (i + 1) * 10;
    }

    // Refresh frame 0 to time=50 (most recent)
    mem.info(0).last_access_time = 50;

    LruPolicy policy;
    frame_id_t victim = policy.select_victim(mem);

    // Frame 1 has time=20 (now oldest) -> should be the victim
    assert(victim == 1);
}

// ─── Stats ───────────────────────────────────────────────────

static void test_stats_hit_rate() {
    SimStats stats;
    stats.tlb_hits = 3;
    stats.tlb_misses = 1;

    assert(stats.tlb_hit_rate() == 75.0);

    stats.reset();
    assert(stats.tlb_hits == 0);
    assert(stats.tlb_hit_rate() == 0.0);
}

// ─── Main ────────────────────────────────────────────────────

int main() {
    std::cout << "\n=== Paging Simulator Unit Tests ===\n\n";

    std::cout << "Address Utilities:\n";
    TEST(vpn_extraction);
    TEST(pa_construction);
    TEST(dir_table_index);
    TEST(hex_parsing);

    std::cout << "\nPhysical Memory:\n";
    TEST(memory_allocation);
    TEST(memory_store_load);
    TEST(memory_bounds_check);
    TEST(frame_metadata);

    std::cout << "\nInverted Page Table:\n";
    TEST(ipt_insert_lookup);
    TEST(ipt_collision);
    TEST(ipt_update);
    TEST(ipt_remove);

    std::cout << "\nMulti-Level Page Table:\n";
    TEST(multilevel_map_translate);
    TEST(multilevel_unmap);
    TEST(multilevel_unmap_vpn);
    TEST(multilevel_lazy_alloc);

    std::cout << "\nTLB Cache:\n";
    TEST(tlb_hit_miss);
    TEST(tlb_lru_eviction);
    TEST(tlb_non_mutating_peek);

    std::cout << "\nLRU Policy:\n";
    TEST(lru_victim_selection);
    TEST(lru_refresh_changes_victim);

    std::cout << "\nStats:\n";
    TEST(stats_hit_rate);

    std::cout << "\n=== Results: " << tests_passed << "/" << tests_total
              << " passed ===\n\n";

    return (tests_passed == tests_total) ? 0 : 1;
}
