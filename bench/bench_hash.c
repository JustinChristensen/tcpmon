#include <unity.h>
#include <hash.h>
#include <bench.h>
#include <stdlib.h>
#include <stdio.h>

void setUp(void) {}
void tearDown(void) {}

struct bench_ctx {
    struct hash_table *ht;
    int count;
    int start_idx;
};

void bench_put_cb(void *ctx) {
    struct bench_ctx *bctx = ctx;
    for (int i = 0; i < bctx->count; i++) {
        int val = bctx->start_idx + i;
        hash_put(bctx->ht, (long)val, &val);
    }
}

void run_doubling_experiment(const char *name, void (*cb)(void *)) {
    printf("\n[DOUBLING EXPERIMENT] %s\n", name);
    printf("%-10s %-15s %-15s %-10s\n", "N", "Total (ns)", "ns/op", "Ratio");
    
    double prev_ns_per_op = 0;
    int n = 1000;
    const int num_buckets = 2000;
    for (int i = 0; i < 8; i++) {
        struct hash_table ht;
        // Use a fixed number of buckets to observe O(N) degradation
        // until we implement auto-resizing.
        hash_init(num_buckets, sizeof(int), &ht);
        
        struct bench_ctx ctx = { .ht = &ht, .count = n, .start_idx = 0 };
        
        uint64_t total_ns = bench(cb, &ctx);
        double ns_per_op = (double)total_ns / n;
        double ratio = (prev_ns_per_op > 0) ? (ns_per_op / prev_ns_per_op) : 1.0;
        
        printf("%-10d %-15lu %-15.2f %-10.2f\n", n, total_ns, ns_per_op, ratio);

        // Assert that the ratio doesn't exceed 1.25 after the initial warming up.
        // For a fixed bucket size (until resizing is added), we expect this to fail.
        if (i > 3) {
            TEST_ASSERT_FLOAT_WITHIN_MESSAGE(0.25f, 1.0f, (float)ratio, "Performance degradation detected: ratio exceeded threshold");
        }
        
        hash_free(&ht, NULL);
        prev_ns_per_op = ns_per_op;
        n *= 2;
    }
}

void test_hash_put_doubling(void) {
    run_doubling_experiment("hash_put", bench_put_cb);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_hash_put_doubling);
    return UNITY_END();
}
