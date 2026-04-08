#ifndef BENCH_H
#define BENCH_H

#include <time.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>

/**
 * @brief Benchmark a callback function.
 * 
 * @param callback The function to benchmark.
 * @param ctx The context to pass to the callback.
 * @return uint64_t Nanoseconds elapsed.
 */
static inline uint64_t bench(void (*callback)(void *), void *ctx) {
    struct timespec start, end;
    
    if (clock_gettime(CLOCK_MONOTONIC, &start) == -1) {
        perror("clock_gettime start");
        abort();
    }

    callback(ctx);

    if (clock_gettime(CLOCK_MONOTONIC, &end) == -1) {
        perror("clock_gettime end");
        abort();
    }

    return (uint64_t)(end.tv_sec - start.tv_sec) * 1000000000ULL +
           (uint64_t)(end.tv_nsec - start.tv_nsec);
}

#endif /* BENCH_H */
