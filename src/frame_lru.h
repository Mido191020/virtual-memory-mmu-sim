#ifndef FRAME_LRU_H
#define FRAME_LRU_H

template <typename FrameT, int Size>
int find_free_frame(FrameT (&frames)[Size]) {
    for (int i = 0; i < Size; ++i) {
        if (frames[i].is_free) {
            return i;
        }
    }
    return -1;
}

template <typename FrameT, int Size>
int find_lru_victim(FrameT (&frames)[Size]) {
    int victim_index = -1;
    int min_time = 0;

    for (int i = 0; i < Size; ++i) {
        if (frames[i].is_free) {
            continue;
        }
        if (victim_index == -1 || frames[i].last_access_time < min_time) {
            victim_index = i;
            min_time = frames[i].last_access_time;
        }
    }

    return victim_index;
}

#endif
