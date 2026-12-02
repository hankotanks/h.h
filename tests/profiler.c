#define HH_IMPLEMENTATION
#include "h.h"

#define FIBONACCI_MAX 1000000
#define CHILD_COUNT 64

static void
test_many_children(void) {
    char names[CHILD_COUNT][48];
    hh_profiler_t children[CHILD_COUNT];
    PROFILE(many);
    for(int round = 0; round < 2; ++round) {
        for(int i = 0; i < CHILD_COUNT; ++i) {
            snprintf(names[i], sizeof(names[i]), "a_fairly_long_profiler_name_%02d", i);
            profiler_start(&children[i], names[i], &HH__profiler_many);
            profiler_end(&children[i]);
        }
    }
    ASSERT(hmaplen(HH__profiler_many.inner.stats.inner) == CHILD_COUNT, "profiler names were duplicated or lost");
    for(size_t i = 0; i < CHILD_COUNT; ++i) {
        ASSERT(HH__profiler_many.inner.stats.inner[i].val.count == 2, "profiler child %zu has %zu samples", i, 
            HH__profiler_many.inner.stats.inner[i].val.count);
    }
    PROFILE_END(many);
}

int
main(void) {
    test_many_children();
    PROFILE(root);
    MSG_BLOCK
    for(size_t fib[2] = {0, 1}; fib[0] < FIBONACCI_MAX; 
        memswap((char*) fib, (char*) &fib[1], (char*) &fib[1], (char*) &fib[2]), 
        fib[0] += fib[1]) {
        PROFILE(add, root);
        size_t sum = 0;
        for(size_t i = 0; i <= fib[0]; sum += (i++)) {
            PROFILE(inner, add);
            PROFILE_END(inner);
        }
        PROFILE(second, add);
        PROFILE_END(second);
        PROFILE_END(add);
        LOG_APPEND("%zu [%zu], ", fib[0], sum);
    }
    PROFILE_END(root);
    return 0;
}
