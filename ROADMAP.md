# Paging Simulator — Roadmap

## Current State (v2.0) ✅

- Modular architecture with 6 isolated components
- Zero global state — all state local to `main()`
- Pluggable `ReplacementPolicy` interface + LRU
- Type-safe error handling (`std::optional`)
- RAII memory management (no leaks)
- Bounds-checked RAM access
- 23 unit tests
- Compiler warnings enabled

## Future Work

### P1 — Near-Term

| Feature | Complexity |
|---------|------------|
| FIFO page replacement | Low |
| Clock algorithm | Medium |
| CLI config args (`--frames 64`) | Low |
| CI pipeline (GitHub Actions) | Low |

### P2 — Medium-Term

| Feature | Complexity |
|---------|------------|
| Optimal (Bélády's) algorithm | Medium |
| N-level generic paging (port from M5) | Medium |
| Multi-process support | High |
| CSV/JSON stats export | Low |

### P3 — Long-Term

| Feature | Complexity |
|---------|------------|
| Real memory trace replay | Medium |
| Web-based step-through visualizer | High |
| Copy-on-write / shared memory | High |
| TLB shootdown (multi-core) | High |
