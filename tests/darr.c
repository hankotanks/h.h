#define HH_IMPLEMENTATION
#include "h.h"

#include <stdint.h>

static void
test_putstr(void) {
    char* str = NULL;
    char* sub = darrputstr(str, "Hello");
    (void) sub;
    ASSERT(strcmp(sub, "Hello") == 0 && strlen(str) + 1 == darrlen(str),
        "hh_darrputstr failed on NULL array: str = \"%s\", len = %zu", str, darrlen(str));
    sub = darrputstr(str, NULL);
    ASSERT(sub[0] == '\0' && strcmp(str, "Hello") == 0 && strlen(str) + 1 == darrlen(str),
        "hh_darrputstr failed with NULL str: str = \"%s\", len = %zu", str, darrlen(str));
    sub = darrputstr(str, ", World");
    ASSERT(strcmp(sub, ", World") == 0 && strcmp(str, "Hello, World") == 0 && strlen(str) + 1 == darrlen(str),
        "hh_darrputstr failed to append: str = \"%s\", len = %zu", str, darrlen(str));
    darrfree(str);
    char* raw = NULL;
    darrput(raw, 'a');
    darrput(raw, 'b');
    sub = darrputstr(raw, "cd");
    ASSERT(sub == raw + 2 && strcmp(raw, "abcd") == 0 && darrlen(raw) == 5,
        "hh_darrputstr failed on unterminated array: str = \"%s\", len = %zu", raw, darrlen(raw));
    darrfree(raw);
}

static void
test_putstrn(void) {
    char* str = NULL;
    char* sub = darrputstrn(str, "Hello", 0);
    (void) sub;
    ASSERT(sub != NULL && sub[0] == '\0' && darrlen(str) == 1,
        "hh_darrputstrn failed with n = 0: len = %zu", darrlen(str));
    sub = darrputstrn(str, "Hello", 3);
    ASSERT(strcmp(sub, "Hel") == 0 && strcmp(str, "Hel") == 0 && strlen(str) + 1 == darrlen(str),
        "hh_darrputstrn failed with n < strlen: str = \"%s\", len = %zu", str, darrlen(str));
    sub = darrputstrn(str, "lo", 8);
    ASSERT(strcmp(sub, "lo") == 0 && strcmp(str, "Hello") == 0 && strlen(str) + 1 == darrlen(str),
        "hh_darrputstrn failed with n > strlen: str = \"%s\", len = %zu", str, darrlen(str));
    sub = darrputstrn(str, NULL, 4);
    ASSERT(sub[0] == '\0' && strcmp(str, "Hello") == 0 && strlen(str) + 1 == darrlen(str),
        "hh_darrputstrn failed with NULL str: str = \"%s\", len = %zu", str, darrlen(str));
    darrfree(str);
}

static void
test_aliasing(void) {
    char* str = NULL;
    (void) darrputstr(str, "0123456789abc");
    (void) darrputstr(str, str);
    ASSERT(strcmp(str, "0123456789abc0123456789abc") == 0 && strlen(str) + 1 == darrlen(str),
        "hh_darrputstr with self source failed: str = \"%s\"", str);
    while(darrlen(str) + 4 < darrcap(str)) (void) darrputstr(str, "x");
    size_t len = strlen(str);
    (void) len;
    char expected[256];
    strcpy(expected, str);
    strcat(expected, str + 10);
    (void) darrputstr(str, str + 10);
    ASSERT(strcmp(str, expected) == 0 && strlen(str) + 1 == darrlen(str) && len < strlen(str),
        "hh_darrputstr with self suffix across growth failed: str = \"%s\"", str);
    strcpy(expected, str);
    strncat(expected, str, 5);
    (void) darrputstrn(str, str, 5);
    ASSERT(strcmp(str, expected) == 0 && strlen(str) + 1 == darrlen(str),
        "hh_darrputstrn with self source failed: str = \"%s\"", str);
    strcpy(expected, str);
    strcat(expected, str);
    (void) darrputstrn(str, str, 1000);
    ASSERT(strcmp(str, expected) == 0 && strlen(str) + 1 == darrlen(str),
        "hh_darrputstrn with self source and large n failed: str = \"%s\"", str);
    darrfree(str);
}

static void
test_capacity_source(void) {
    char* str = NULL;
    (void) darrputstr(str, "hello");
    darrclear(str);
    char* sub = darrputstr(str, str);
    (void) sub;
    ASSERT(strcmp(str, "hello") == 0 && darrlen(str) == 6 && sub == str,
        "hh_darrputstr from the capacity region failed: str = \"%s\"", str);
    sub = darrputstr(str, str + 5);
    ASSERT(strcmp(str, "hello") == 0 && darrlen(str) == 6 && sub == str + 5,
        "hh_darrputstr from the trailing NUL failed: str = \"%s\"", str);
    (void) darrputstr(str, "abcdefgh");
    darrclear(str);
    sub = darrputstrn(str, str + 7, 3);
    ASSERT(strcmp(str, "cde") == 0 && darrlen(str) == 4,
        "hh_darrputstrn from the capacity region failed: str = \"%s\"", str);
    darrfree(str);
}

static void
test_grow(void) {
    int* arr = NULL;
    size_t off = darradd(arr, 0);
    ASSERT(off == 0 && arr != NULL && darrlen(arr) == 0,
        "hh_darradd failed with n = 0");
    for(int i = 0; i < 10000; ++i) darrput(arr, i);
    for(int i = 0; i < 10000; ++i) ASSERT(arr[i] == i, "hh_darrput lost element %d", i);
    ASSERT(darrlen(arr) == 10000 && darrcap(arr) > darrlen(arr),
        "hh_darrput broke len/cap: len = %zu, cap = %zu", darrlen(arr), darrcap(arr));
    off = darradd(arr, 100);
    ASSERT(off == 10000 && darrlen(arr) == 10100, "hh_darradd returned wrong offset");
    for(size_t i = off; i < darrlen(arr); ++i) ASSERT(arr[i] == 0, "hh_darradd did not zero element %zu", i);
    darrclear(arr);
    ASSERT(darrlen(arr) == 0, "hh_darrclear failed");
    darrput(arr, 42);
    int popped = darrpop(arr);
    (void) popped;
    ASSERT(popped == 42 && darrlen(arr) == 0, "hh_darrpop failed");
    darrfree(arr);
    ASSERT(arr == NULL, "hh_darrfree did not set NULL");
}

static void
test_align(void) {
    struct align_probe { char c; long double ld; };
    long double* arr = NULL;
    for(int i = 0; i < 64; ++i) darrput(arr, (long double) i);
    ASSERT(((uintptr_t) arr) % offsetof(struct align_probe, ld) == 0,
        "hh_darr data misaligned for long double: %p", (void*) arr);
    for(int i = 0; i < 64; ++i) ASSERT(arr[i] == (long double) i, "hh_darrput lost element %d", i);
    darrfree(arr);
}

static void
test_read_entire_file(void) {
    char* file = read_entire_file(PROJECT_ROOT "h.h.m4");
    ASSERT(file != NULL, "hh_read_entire_file failed");
    ASSERT(strlen(file) + 1 == darrlen(file),
        "hh_read_entire_file did not return a darr: strlen = %zu, len = %zu", strlen(file), darrlen(file));
    darrfree(file);
    file = read_entire_file(PROJECT_ROOT "does/not/exist");
    ASSERT(file == NULL,
        "hh_read_entire_file returned non-NULL for missing file");
}

int
main(void) {
    test_putstr();
    test_putstrn();
    test_grow();
    test_aliasing();
    test_capacity_source();
    test_align();
    test_read_entire_file();
    char** arr = NULL, fst[6], snd[6];
    darrput(arr, "Hello");
    darrput(arr, "World");
    darrput(arr, "This");
    darrput(arr, "is");
    darrput(arr, "a");
    darrput(arr, "test");
    DBG_BLOCK {
        LOG_APPEND("Original: arr = \"");
        for(size_t i = 0; i < darrlen(arr); ++i) {
            LOG_APPEND("%s", arr[i]);
            if(i + 1 < darrlen(arr)) LOG_APPEND(" ");
        }
        LOG_APPEND("\"");
    }
    // randomly swap a few times
    size_t i, j, k;
    for(i = 0; i < darrlen(arr); ++i) {
        j = (size_t) ((uint64_t) rand() * darrlen(arr) / (RAND_MAX + 1ULL));
        k = (size_t) ((uint64_t) rand() * darrlen(arr) / (RAND_MAX + 1ULL));
        strcpy(fst, arr[j]);
        strcpy(snd, arr[k]);
        darrswap(arr, j, k);
        DBG_BLOCK {
            LOG_APPEND("Swapped \"%s\" and \"%s\": arr = \"", fst, snd);
            for(size_t i = 0; i < darrlen(arr); ++i) {
                LOG_APPEND("%s", arr[i]);
                if(i + 1 < darrlen(arr)) LOG_APPEND(" ");
            }
            LOG_APPEND("\"");
        }
        ASSERT(strcmp(fst, arr[k]) == 0 && strcmp(snd, arr[j]) == 0, 
            "hh_darrswap failed to swap elements");
    }
    // pop swap
    for(i = 0, j = darrlen(arr); i < j; ++i) {
        k = (size_t) ((uint64_t) rand() * darrlen(arr) / (RAND_MAX + 1ULL));
        char* tmp = darrswapdel(arr, k);
        DBG_BLOCK {
            LOG_APPEND("Removed \"%s\": len = %zu, idx = %zu, arr = \"", tmp, darrlen(arr), k);
            for(size_t i = 0; i < darrlen(arr); ++i) {
                LOG_APPEND("%s", arr[i]);
                if(i + 1 < darrlen(arr)) LOG_APPEND(" ");
            }
            LOG_APPEND("\"");
        }
        (void) tmp;
        ASSERT(darrlen(arr) + 1 == (j - i), 
            "hh_darrswapdel failed to remove element: len = %zu, expected = %zu", darrlen(arr), j - i - 1);
    }
    ASSERT(darrlen(arr) == 0, 
        "hh_darrswapdel failed to remove all elements");
    darrfree(arr);
    return 0;
}
