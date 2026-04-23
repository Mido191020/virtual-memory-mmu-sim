# Improvement Plan (Prioritized)

## Prioritization model

- **Impact**: effect on correctness, maintainability, and simulation quality
- **Effort**: relative implementation cost
- Priority: `P0` highest -> `P2` lower

## P0 (high impact / low-medium effort)

1. **Fix TLB clock semantics (`src/main_m3.cpp`)**
   - Make access clock monotonic per request, not only on hit.
   - Keep LRU order deterministic and meaningful.
   - Impact: high | Effort: low
   - Status: done (local branch)

2. **Make visualizers side-effect free**
   - Add `TLB_Peek` / non-mutating lookup path for debug printing.
   - Impact: high | Effort: low
   - Status: done (local branch)

3. **Normalize naming and typo cleanup**
   - `is_valid`, `timestamp`, consistent function casing.
   - Impact: medium-high | Effort: low
   - Status: done (local branch)

4. **Documentation repair**
   - Rewrite malformed `docs/TLB_IMPLEMENTATION.md`.
   - Add active/archival code ownership notes.
   - Impact: medium | Effort: low
   - Status: in progress

## P1 (high impact / medium effort)

1. **Modularize simulator internals**
   - Extract TLB/IPT/memory/page-table logic from monolithic mains into headers/source modules.
   - Keep CLI as composition layer.
   - Impact: high | Effort: medium
   - Status: in progress (TLB and frame-LRU helpers extracted)

2. **Add test harness (unit + integration)**
   - Deterministic traces and assertions for translation and eviction behavior.
   - Impact: high | Effort: medium
   - Status: in progress (script-level deterministic + edge-case checks added)

3. **Cross-platform test scripts**
   - Add PowerShell equivalent for smoke tests.
   - Impact: medium-high | Effort: medium
   - Status: done (PowerShell smoke script added)

## P2 (medium impact / medium-high effort)

1. **IPT physical replacement policy**
   - Add configurable replacement strategy when frame pool is full.
   - Impact: medium-high | Effort: medium-high

2. **Config-driven simulation**
   - Externalize page size/frame count/TLB size/hash size into config.
   - Impact: medium | Effort: medium

3. **Metrics and observability layer**
   - Structured counters and optional CSV/json output.
   - Impact: medium | Effort: medium

---

## Suggested execution order

1. P0 correctness fixes
2. P0 docs cleanup
3. P1 modularization
4. P1 tests + cross-platform scripts
5. P2 feature expansion

## Validation checkpoints (once toolchain is available)

1. Build succeeds for both targets.
2. Existing behavior preserved for baseline traces.
3. LRU behavior verified by deterministic tests.
4. Visualizer produces identical analysis output without state mutation.
