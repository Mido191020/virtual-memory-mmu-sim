# Data Flow

## A. Milestone-3 executable (`src/main_m3.cpp`)

### A1. Store path

1. CLI receives `Store(PID, VA, data)`.
2. `Translate_With_TLB(PID, VA)` executes:
   - Extract `VPN` + `offset`.
   - `TLB_Lookup` scans TLB.
   - If hit: PFN returned immediately.
   - If miss: `Translate_Inverted` hashes `(PID, VPN)` into IPT bucket chain.
   - If IPT miss: allocate frame, insert node, compute PA.
   - Update TLB with `(PID, VPN, PFN)`.
3. `Store` writes byte to `RAM[PA]`.

### A2. Load path

1. CLI receives `Load(PID, VA)`.
2. Same translation pipeline as Store.
3. `Load` reads `RAM[PA]` and prints value.

### A3. Visualizer path

1. `Visualize_Translation(PID, VA)` checks TLB then IPT bucket chain.
2. Prints hash index and linked-list traversal.
3. Also updates TLB timestamp when lookup hits (side effect).

---

## B. Milestone-4 executable (`src/main_m4.cpp`)

### B1. Translation path

1. `translate_address(VA)` increments `global_clock`.
2. Parse indexes:
   - `dir_index = (VA >> 22) & 0x3FF`
   - `table_index = (VA >> 12) & 0x3FF`
   - `vpn = VA >> 12`
3. Ensure page table exists at directory slot.
4. If PTE invalid:
   - `allocate_frame(vpn)`:
     - free frame scan, else LRU eviction.
   - map `frame_number`, set `valid = true`.
5. If PTE valid:
   - return existing frame and refresh frame timestamp.

### B2. Eviction path

1. `evict_lru` picks smallest `last_access_time` among occupied frames.
2. Reads `owner_vpn` from victim frame.
3. Reconstructs old dir/table indexes from VPN.
4. Invalidates old PTE in page table tree.
5. Victim frame reused for new VPN.

---

## C. Build and test flow

1. CMake config defines `paging_sim_m3` and `paging_sim_m4`.
2. `tests/test_smoke.sh` expects built binaries in `build/`.
3. Current environment lacks `cmake`, blocking local executable build/run.

---

## D. Artifact/data generation side effects

1. `run_batch_test` in m3 writes `input_tlb.txt`.
2. Milestone archive samples write or depend on local `input.txt`.
3. Visualizer and console output include ANSI colors and debug traces.
