/**
 * @file physical_memory.cpp
 * @brief Implementation of the PhysicalMemory class.
 */

#include "core/physical_memory.h"
#include <stdexcept>

namespace paging {

PhysicalMemory::PhysicalMemory(int num_frames, u64 page_size)
    : num_frames_(num_frames)
    , page_size_(page_size)
    , frames_(num_frames)
    , ram_(num_frames * page_size, 0)
{
    // Initialize the free stack with all frames (push in reverse order
    // so that frame 0 is allocated first, matching original behavior).
    free_stack_.reserve(num_frames);
    for (int i = num_frames - 1; i >= 0; --i) {
        free_stack_.push_back(i);
    }
}

frame_id_t PhysicalMemory::allocate() {
    if (free_stack_.empty()) {
        return INVALID_FRAME;
    }
    frame_id_t frame = free_stack_.back();
    free_stack_.pop_back();
    frames_[frame].is_free = false;
    return frame;
}

void PhysicalMemory::release(frame_id_t frame) {
    assert(frame >= 0 && frame < num_frames_);
    frames_[frame] = FrameInfo{};  // Reset to default (free, no owner)
    free_stack_.push_back(frame);
}

PhysicalMemory::FrameInfo& PhysicalMemory::info(frame_id_t frame) {
    assert(frame >= 0 && frame < num_frames_);
    return frames_[frame];
}

const PhysicalMemory::FrameInfo& PhysicalMemory::info(frame_id_t frame) const {
    assert(frame >= 0 && frame < num_frames_);
    return frames_[frame];
}

void PhysicalMemory::store_byte(pa_t address, u8 data) {
    if (address >= ram_.size()) {
        throw std::out_of_range(
            "PhysicalMemory::store_byte: address " + std::to_string(address) +
            " exceeds RAM size " + std::to_string(ram_.size()));
    }
    ram_[address] = data;
}

u8 PhysicalMemory::load_byte(pa_t address) const {
    if (address >= ram_.size()) {
        throw std::out_of_range(
            "PhysicalMemory::load_byte: address " + std::to_string(address) +
            " exceeds RAM size " + std::to_string(ram_.size()));
    }
    return ram_[address];
}

} // namespace paging
