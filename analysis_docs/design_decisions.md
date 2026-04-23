# Design Decisions Observed

## 1. Educational-first implementation style

Decision:
- Keep paging algorithms in single files with verbose console output.

Why:
- Fast iteration for learning and demonstrability.

Tradeoff:
- Easier concept tracing, harder long-term maintenance.

## 2. Global mutable state

Decision:
- Use global RAM, global clocks, and global tables.

Why:
- Simplifies function signatures and command-loop integration.

Tradeoff:
- Harder to test in isolation and reason about side effects.

## 3. Fixed-size, small tables for forced behavior visibility

Decision:
- Small TLB and hash table sizes.

Why:
- Intentionally forces misses/collisions/evictions in demonstrations.

Tradeoff:
- Good for pedagogy, not representative for realistic workloads.

## 4. Lazy allocation over eager allocation

Decision:
- Page structures and frames are allocated on demand.

Why:
- Aligns with OS demand paging behavior and shows fault handling flow.

Tradeoff:
- Additional fault-handling branches and state transitions.

## 5. LRU replacement for temporal locality modeling

Decision:
- Timestamp-based LRU in both TLB and frame management paths.

Why:
- Mirrors a familiar replacement policy and exposes recency effects.

Tradeoff:
- Requires consistent clock semantics to remain correct.

## 6. Reverse mapping for fast invalidation in m4

Decision:
- Frame stores owning VPN, then eviction invalidates old PTE.

Why:
- Avoids scanning the whole table tree on eviction.

Tradeoff:
- Requires strict owner metadata correctness.

## 7. Milestone archive retention in repository

Decision:
- Keep older milestone implementations in `milestones/`.

Why:
- Preserves evolution and learning path.

Tradeoff:
- Increases repo noise and can confuse active path ownership.
