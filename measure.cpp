// OS 2025 EX1

#include "memory_latency.h"
#include "measure.h"

#include <chrono>

#define GALOIS_POLYNOMIAL ((1ULL << 63) | (1ULL << 62) | (1ULL << 60) | (1ULL << 59))

/**
 * Measures the average latency of accessing a given array.
 * @param repeat - the number of times to repeat the measurement for and average on.
 * @param arr - an allocated (not empty) array to preform measurement on.
 * @param arr_size - the length of the array arr.
 * @param zero - a variable containing zero in a way that the compiler doesn't "know" it in compilation time.
 * @return struct measurement containing the measurement with the following fields:
 *      double baseline - the average time (ns) taken to preform the measured operation without memory access.
 *      double access_time - the average time (ns) taken to preform the measured operation with memory access.
 *      uint64_t rnd - the variable used to randomly access the array, returned to prevent compiler optimizations.
 */
struct measurement measure_latency(uint64_t repeat, array_element_t* arr, uint64_t arr_size, uint64_t zero){
    using Clock = std::chrono::steady_clock;
    using Nanoseconds = std::chrono::duration<double, std::nano>;
    repeat = arr_size > repeat ? arr_size:repeat; // Make sure repeat >= arr_size

    // Baseline measurement:
    const auto t0 = Clock::now();
    uint64_t rnd=12345;
    for (uint64_t i = 0; i < repeat; i++)
    {
        const uint64_t index = rnd % arr_size;
        rnd ^= index & zero;
        rnd = (rnd >> 1) ^ ((0-(rnd & 1)) & GALOIS_POLYNOMIAL);  // Advance rnd pseudo-randomly (using Galois LFSR)
    }
    const auto t1 = Clock::now();

    // Memory access measurement:
    rnd=(rnd & zero) ^ 12345;
    const auto t2 = Clock::now();
    for (uint64_t i = 0; i < repeat; i++)
    {
        const uint64_t index = rnd % arr_size;
        rnd ^= arr[index] & zero;
        rnd = (rnd >> 1) ^ ((0-(rnd & 1)) & GALOIS_POLYNOMIAL);  // Advance rnd pseudo-randomly (using Galois LFSR)
    }
    const auto t3 = Clock::now();

    // Calculate baseline and memory access times:
    const double baseline_per_cycle = Nanoseconds(t1 - t0).count() / repeat;
    const double memory_per_cycle = Nanoseconds(t3 - t2).count() / repeat;
    struct measurement result;

    result.baseline = baseline_per_cycle;
    result.access_time = memory_per_cycle;
    result.rnd = rnd;
    return result;
}
