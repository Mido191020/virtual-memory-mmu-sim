cmake_minimum_required(VERSION 3.10)
project(PagingSimulator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ─── Compiler Warnings ───────────────────────────────────────
# Catch bugs like the original u64/-1 mismatch at compile time.
if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# ─── Core Library ─────────────────────────────────────────────
# Shared simulation kernel used by both executables and unit tests.
add_library(paging_core STATIC
    src/core/physical_memory.cpp
    src/paging/inverted_pt.cpp
    src/paging/multilevel_pt.cpp
    src/algorithms/lru.cpp
    src/io/visualizer.cpp
    src/io/trace_reader.cpp
)
target_include_directories(paging_core PUBLIC src)

# ─── Simulator Executables ────────────────────────────────────

# IPT + TLB Simulator (formerly paging_sim_m3)
add_executable(paging_sim_ipt src/sim_ipt.cpp)
target_link_libraries(paging_sim_ipt paging_core)

# Multi-Level Paging + LRU Simulator (formerly paging_sim_m4)
add_executable(paging_sim_multilevel src/sim_multilevel.cpp)
target_link_libraries(paging_sim_multilevel paging_core)

# ─── Legacy Targets (backward compatibility) ──────────────────
# Keep old target names working during transition.
# These build the same new modular code.
add_executable(paging_sim_m3 src/sim_ipt.cpp)
target_link_libraries(paging_sim_m3 paging_core)

add_executable(paging_sim_m4 src/sim_multilevel.cpp)
target_link_libraries(paging_sim_m4 paging_core)

# ─── Unit Tests ───────────────────────────────────────────────
add_executable(paging_tests tests/test_unit.cpp)
target_link_libraries(paging_tests paging_core)

# ─── Microbenchmark ───────────────────────────────────────────
add_executable(paging_bench benchmarks/bench_mmu.cpp)
target_link_libraries(paging_bench paging_core)
