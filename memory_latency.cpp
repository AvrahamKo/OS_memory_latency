// OS 2025 EX1

#include "memory_latency.h"
#include "measure.h"

#include <algorithm>
#include <cerrno>
#include <chrono>
#include <cinttypes>
#include <cmath>
#include <limits>

/**
 * Converts the struct timespec to time in nano-seconds.
 * @param t - the struct timespec to convert.
 * @return - the value of time in nano-seconds.
 */
uint64_t nanosectime(struct timespec t)
{
    return static_cast<uint64_t>(t.tv_sec) * 1000000000ULL + t.tv_nsec;
}

/**
* Measures the average latency of accessing a given array in a sequential order.
* @param repeat - the number of times to repeat the measurement for and average on.
* @param arr - an allocated (not empty) array to preform measurement on.
* @param arr_size - the length of the array arr.
* @param zero - a variable containing zero in a way that the compiler doesn't "know" it in compilation time.
* @return struct measurement containing the measurement with the following fields:
*      double baseline - the average time (ns) taken to preform the measured operation without memory access.
*      double access_time - the average time (ns) taken to preform the measured operation with memory access.
*      uint64_t rnd - the accumulated value, returned to keep the measured work observable.
*/
struct measurement measure_sequential_latency(uint64_t repeat, array_element_t* arr, uint64_t arr_size, uint64_t zero)
{
    using Clock = std::chrono::steady_clock;
    using Nanoseconds = std::chrono::duration<double, std::nano>;
    repeat = std::max(repeat, arr_size);

    uint64_t rnd = 0;
    uint64_t index = 0;
    const auto baseline_start = Clock::now();
    for (uint64_t i = 0; i < repeat; ++i)
    {
        rnd ^= index & zero;
        if (++index == arr_size)
        {
            index = 0;
        }
    }
    const auto baseline_end = Clock::now();

    index = 0;
    const auto access_start = Clock::now();
    for (uint64_t i = 0; i < repeat; ++i)
    {
        rnd ^= arr[index] & zero;
        if (++index == arr_size)
        {
            index = 0;
        }
    }
    const auto access_end = Clock::now();

    return {Nanoseconds(baseline_end - baseline_start).count() / repeat,
            Nanoseconds(access_end - access_start).count() / repeat,
            rnd};
}

static bool parse_positive_integer(const char* text, uint64_t& value)
{
    if (*text < '0' || *text > '9')
    {
        return false;
    }

    char* end;
    errno = 0;
    const unsigned long long parsed = strtoull(text, &end, 10);
    if (errno == ERANGE || *end != '\0' || parsed == 0 ||
        parsed > std::numeric_limits<uint64_t>::max())
    {
        return false;
    }
    value = parsed;
    return true;
}

/**
 * Runs the logic of the memory_latency program. Measures the access latency for random and sequential memory access
 * patterns.
 * Usage: './memory_latency max_size factor repeat' where:
 *      - max_size - the maximum size in bytes of the array to measure access latency for.
 *      - factor - the factor in the geometric series representing the array sizes to check.
 *      - repeat - the number of times each measurement should be repeated for and averaged on.
 * The program will print output to stdout in the following format:
 *      mem_size_1,offset_1,offset_sequential_1
 *      mem_size_2,offset_2,offset_sequential_2
 *              ...
 *              ...
 *              ...
 */
int main(int argc, char* argv[])
{
    if (argc != 4)
    {
        fprintf(stderr, "Usage: %s <max_size> <factor> <repeat>\n", argv[0]);
        return EXIT_FAILURE;
    }

    uint64_t max_size;
    if (!parse_positive_integer(argv[1], max_size) ||
        max_size < sizeof(array_element_t) || max_size > std::numeric_limits<size_t>::max())
    {
        fprintf(stderr, "max_size must be a supported byte count of at least %zu.\n",
                sizeof(array_element_t));
        return EXIT_FAILURE;
    }

    char* factor_end;
    const long double factor = strtold(argv[2], &factor_end);
    if (*factor_end != '\0' || !std::isfinite(factor) || factor <= 1)
    {
        fprintf(stderr, "factor must be a finite number greater than 1.\n");
        return EXIT_FAILURE;
    }

    uint64_t repeat;
    if (!parse_positive_integer(argv[3], repeat))
    {
        fprintf(stderr, "repeat must be a positive integer.\n");
        return EXIT_FAILURE;
    }

    // Read zero at runtime so the optimizer keeps the masked loads in both benchmarks.
    const volatile uint64_t runtime_zero = 0;
    const uint64_t zero = runtime_zero;
    const uint64_t max_elements = max_size / sizeof(array_element_t);
    for (uint64_t elements = 1; elements <= max_elements;)
    {
        const uint64_t bytes = elements * sizeof(array_element_t);
        auto* arr = static_cast<array_element_t*>(malloc(static_cast<size_t>(bytes)));
        if (arr == nullptr)
        {
            fprintf(stderr, "Could not allocate %" PRIu64 " bytes.\n", bytes);
            return EXIT_FAILURE;
        }
        for (uint64_t i = 0; i < elements; ++i)
        {
            arr[i] = i;
        }

        const auto random = measure_latency(repeat, arr, elements, zero);
        const auto sequential = measure_sequential_latency(repeat, arr, elements, zero);
        const volatile uint64_t checksum = random.rnd ^ sequential.rnd;
        (void)checksum;
        free(arr);

        printf("%" PRIu64 ",%.6f,%.6f\n", bytes,
               random.access_time - random.baseline,
               sequential.access_time - sequential.baseline);

        const long double next = std::ceil(elements * factor);
        if (next > max_elements)
        {
            break;
        }
        elements = std::max(elements + 1, static_cast<uint64_t>(next));
    }

    return EXIT_SUCCESS;
}
