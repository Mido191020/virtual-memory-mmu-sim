# How to Add a New Page Replacement Algorithm

This guide walks you through adding a custom page replacement algorithm to the paging simulator. The pluggable `ReplacementPolicy` interface means **zero changes to existing code**.

---

## Step 1: Understand the Interface

Every algorithm implements `ReplacementPolicy` from `src/algorithms/replacement.h`:

```cpp
class ReplacementPolicy {
public:
    virtual void on_access(frame_id_t frame, int clock) = 0;
    virtual frame_id_t select_victim(const PhysicalMemory& mem) = 0;
    virtual const char* name() const = 0;
};
```

| Method | When Called | What to Do |
|--------|-----------|------------|
| `on_access()` | Every translation (hit or allocation) | Update your internal state |
| `select_victim()` | When memory is full and a new frame is needed | Return the frame ID to evict |
| `name()` | For logging/display | Return a string like `"FIFO"` |

---

## Step 2: Create Your Algorithm

Create `src/algorithms/fifo.h`:

```cpp
#ifndef PAGING_ALGORITHMS_FIFO_H
#define PAGING_ALGORITHMS_FIFO_H

#include "replacement.h"
#include "core/physical_memory.h"
#include <queue>

namespace paging {

class FifoPolicy : public ReplacementPolicy {
public:
    void on_access(frame_id_t frame, int clock) override {
        // Only track the first insertion (FIFO ignores re-access)
        if (!tracked_[frame]) {
            order_.push(frame);
            tracked_[frame] = true;
        }
    }

    frame_id_t select_victim(const PhysicalMemory& mem) override {
        while (!order_.empty()) {
            frame_id_t candidate = order_.front();
            order_.pop();
            tracked_[candidate] = false;
            if (!mem.info(candidate).is_free) {
                return candidate;
            }
        }
        return INVALID_FRAME;
    }

    const char* name() const override { return "FIFO"; }

private:
    std::queue<frame_id_t> order_;
    std::unordered_map<frame_id_t, bool> tracked_;
};

} // namespace paging
#endif
```

## Step 3: Use It

In your main program, change one line:

```cpp
// Before:
LruPolicy policy;

// After:
FifoPolicy policy;
```

**That's it.** The translation core, page tables, TLB, and all other components remain untouched.

---

## Testing Your Algorithm

Add tests to `tests/test_unit.cpp`:

```cpp
static void test_fifo_eviction_order() {
    PhysicalMemory mem(3);
    FifoPolicy policy;
    
    // Allocate frames 0, 1, 2 in that order
    for (int i = 0; i < 3; i++) {
        frame_id_t f = mem.allocate();
        policy.on_access(f, i);
    }
    
    // Victim should be frame 0 (first in)
    assert(policy.select_victim(mem) == 0);
}
```
