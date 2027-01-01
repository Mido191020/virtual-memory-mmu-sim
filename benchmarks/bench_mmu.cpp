#include "core/address_utils.h"
#include "core/config.h"
#include "core/physical_memory.h"
#include "paging/inverted_pt.h"
#include "tlb/tlb_cache.h"
#include <chrono>
#include <cstdint>
#include <cstdio>

static void run_workload(const char *label, int working_pages, int ops) {
    using clock = std::chrono::steady_clock;
    using namespace paging;

    SimConfig cfg;
    PhysicalMemory mem(cfg.total_frames, cfg.page_size);
    InvertedPageTable ipt(cfg.ipt_bucket_count);
    TlbCache<4> tlb;

    /* Pre-populate pages in IPT so we benchmark steady-state translation + TLB eviction */
    for (int p = 0; p < working_pages; ++p) {
        frame_id_t frame = mem.allocate();
        if (frame != INVALID_FRAME) {
            ipt.insert(1, static_cast<u64>(p), static_cast<pfn_t>(frame));
        }
    }

    uint64_t hits = 0, sink = 0, access_clock = 0;
    uint32_t state = 0x12345678u;
    auto t0 = clock::now();
    for (int i = 0; i < ops; ++i) {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;

        u64 vpn = (working_pages == 4)
                      ? (state & 3u)
                      : ((state % 100u) < 80u ? (state & 3u) : (state % static_cast<u32>(working_pages)));
        u64 va = (vpn << 12) | (state & 0xFFFu);

        u64 tlb_pfn = 0;
        access_clock++;
        if (tlb.lookup(1, vpn, true, access_clock, tlb_pfn)) {
            hits++;
            sink += addr::make_pa(tlb_pfn, addr::get_offset(va));
        } else {
            auto ipt_pfn = ipt.lookup(1, vpn);
            if (ipt_pfn) {
                tlb.update(1, vpn, *ipt_pfn, access_clock);
                sink += addr::make_pa(*ipt_pfn, addr::get_offset(va));
            }
        }
    }
    auto t1 = clock::now();
    double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    double mops = (ops / 1e6) / (ms / 1000.0);
    double hit_rate = (100.0 * static_cast<double>(hits)) / static_cast<double>(ops);

    std::printf("%-28s | %d ops | %.2f ms | %.2f M trans/s | TLB hit: %.2f%% [sink=%llu]\n",
                label, ops, ms, mops, hit_rate, static_cast<unsigned long long>(sink));
}

int main() {
    constexpr int kOps = 1000000;
    run_workload("Hot working set (4 pages)", 4, kOps);
    run_workload("80/20 locality (16 pages)", 16, kOps);
    run_workload("Thrashing set (32 pages)", 32, kOps);
    return 0;
}
