#define HH_IMPLEMENTATION
#include "h.h"

#include <math.h>
#include <stdlib.h>

#define FUZZ_RANGE 64
#define FUZZ_OPS 20000

typedef void (*thunk_f)(void);

typedef struct { int key; int val; } int_entry;
typedef struct { char key; char val; } char_entry;
typedef struct { _Bool key; _Bool val; } bool_entry;
typedef struct { uint64_t key; size_t val; } u64_entry;
typedef struct { double key; int val; } double_entry;
typedef struct { void* key; int val; } ptr_entry;
typedef struct { thunk_f key; const char* val; } thunk_entry;
typedef struct { char key[32]; int val; } str32_entry;
typedef struct { char key[8]; int val; } str8_entry;
typedef struct { int key[3]; int val; } vec3_entry;
typedef struct { char tag; int id; short sub; } padded_key;
typedef struct { padded_key key; int val; } padded_entry;
typedef struct { unsigned char bytes[256]; } blob_key;
typedef struct { blob_key key; size_t val; } blob_entry;
typedef struct { span_t key; int val; } span_entry;
typedef struct { const char* key; char* val; } cstr_entry;
typedef struct { char* key; char* val; } heap_entry;
typedef struct { double val; short key; } rev_entry;
typedef struct { int pre; int key; int mid; int val; int post; } extra_entry;
typedef struct { int data[4]; } vec4;
typedef struct { int key; vec4 val; } vec4_entry;
typedef struct { char key; long double val; } ld_entry;
typedef struct { int key; const int* val; } cptr_entry;
typedef struct { int key; thunk_f val; } fpval_entry;

static uint64_t fuzz_state = 1;

static size_t
fuzz_next(size_t n) {
    fuzz_state = fuzz_state * 6364136223846793005ULL + 1442695040888963407ULL;
    return (size_t) ((fuzz_state >> 33) % n);
}

static size_t
hash_zero(const void* ptr, size_t sz) {
    (void) ptr;
    (void) sz;
    return 0;
}

static size_t
hash_padded(const void* ptr, size_t sz) {
    (void) sz;
    const padded_key* key = ptr;
    size_t hash = hash_djb2(&key->tag, sizeof(key->tag));
    hash = hash * 31 + hash_djb2(&key->id, sizeof(key->id));
    return hash * 31 + hash_djb2(&key->sub, sizeof(key->sub));
}

static int
comp_padded(const void* fst, const void* snd, size_t sz) {
    (void) sz;
    const padded_key* key_fst = fst;
    const padded_key* key_snd = snd;
    return !(key_fst->tag == key_snd->tag && key_fst->id == key_snd->id && key_fst->sub == key_snd->sub);
}

static void
thunk_a(void) {}

static void
thunk_b(void) {}

static void
thunk_c(void) {}

static char*
heap_str(const char* str) {
    char* ret = malloc(strlen(str) + 1);
    ASSERT(ret != NULL);
    strcpy(ret, str);
    return ret;
}

static void
check_int_map(const int_entry* map, const _Bool* present, const int* vals, const char* name) {
    (void) vals;
    (void) name;
    size_t count = 0;
    for(int k = 0; k < FUZZ_RANGE; ++k) {
        size_t idx = hmapget(map, &k);
        (void) idx;
        if(present[k]) {
            ++count;
            ASSERT(idx < hmaplen(map) && map[idx].key == k && map[idx].val == vals[k],
                "[%s] hh_hmapget lost key %d", name, k);
        } else {
            ASSERT(idx == SIZE_MAX, "[%s] hh_hmapget found absent key %d", name, k);
        }
    }
    ASSERT(count == hmaplen(map), "[%s] hh_hmaplen = %zu, expected %zu", name, hmaplen(map), count);
}

static void
fuzz_int(const char* name, hh_hmap_opt opt) {
    (void) name;
    int_entry* map = NULL;
    hmapconfig(map, .key_f = opt.key_f, .reserve = opt.reserve, .bucket_count = opt.bucket_count);
    _Bool present[FUZZ_RANGE] = { 0 };
    int vals[FUZZ_RANGE] = { 0 };
    for(int op = 0; op < FUZZ_OPS; ++op) {
        int k = (int) fuzz_next(FUZZ_RANGE);
        if(fuzz_next(3) < 2) {
            int_entry* old = hmapinsert(map, &k, op);
            (void) old;
            if(present[k]) ASSERT(old != NULL && old->key == k && old->val == vals[k],
                "[%s] hh_hmapinsert returned wrong replaced entry for key %d", name, k);
            else ASSERT(old == NULL, "[%s] hh_hmapinsert replaced absent key %d", name, k);
            present[k] = 1;
            vals[k] = op;
        } else {
            int_entry* rem = hmapremove(map, &k);
            (void) rem;
            if(present[k]) ASSERT(rem != NULL && rem->key == k && rem->val == vals[k],
                "[%s] hh_hmapremove returned wrong entry for key %d", name, k);
            else ASSERT(rem == NULL, "[%s] hh_hmapremove removed absent key %d", name, k);
            present[k] = 0;
        }
        check_int_map(map, present, vals, name);
    }
    for(int k = 0; k < FUZZ_RANGE; ++k) {
        if(!present[k]) continue;
        int_entry* rem = hmapremove(map, &k);
        (void) rem;
        ASSERT(rem != NULL && rem->key == k, "[%s] hh_hmapremove failed while draining key %d", name, k);
        present[k] = 0;
    }
    ASSERT(hmaplen(map) == 0, "[%s] hh_hmap not empty after draining", name);
    for(int k = 0; k < FUZZ_RANGE; ++k) {
        int_entry* old = hmapinsert(map, &k, -k);
        (void) old;
        ASSERT(old == NULL, "[%s] hh_hmapinsert replaced key %d after draining", name, k);
        present[k] = 1;
        vals[k] = -k;
    }
    check_int_map(map, present, vals, name);
    hmapfree(map);
}

static void
test_fuzz(void) {
    fuzz_int("default", (hh_hmap_opt) { .reserve = 0 });
    fuzz_int("one bucket", (hh_hmap_opt) { .bucket_count = 1 });
    fuzz_int("prime buckets", (hh_hmap_opt) { .bucket_count = 7, .reserve = 1 });
    fuzz_int("reserved", (hh_hmap_opt) { .reserve = 1000 });
    fuzz_int("degenerate hash", (hh_hmap_opt) { .key_f.hash = hash_zero });
}

static void
test_scalar_keys(void) {
    char_entry* chars = NULL;
    for(int i = 0; i < 256; ++i) {
        char k = (char) i;
        char_entry* old = hmapinsert(chars, &k, (char) (255 - i));
        (void) old;
        ASSERT(old == NULL, "hh_hmapinsert replaced char key %d", i);
    }
    ASSERT(hmaplen(chars) == 256, "char keys wrong len: %zu", hmaplen(chars));
    for(int i = 0; i < 256; ++i) {
        char k = (char) i;
        size_t idx = hmapget(chars, &k);
        (void) idx;
        ASSERT(idx < hmaplen(chars) && chars[idx].val == (char) (255 - i), "hh_hmapget failed for char key %d", i);
    }
    hmapfree(chars);
    bool_entry* bools = NULL;
    _Bool t = 1, f = 0;
    bool_entry* old_bool = hmapinsert(bools, &t, 0);
    (void) old_bool;
    ASSERT(old_bool == NULL);
    old_bool = hmapinsert(bools, &f, 1);
    ASSERT(old_bool == NULL);
    old_bool = hmapinsert(bools, &t, 1);
    ASSERT(old_bool != NULL && old_bool->key == 1 && old_bool->val == 0, "hh_hmapinsert failed to replace _Bool key");
    ASSERT(hmaplen(bools) == 2 && bools[hmapget(bools, &t)].val == 1 && bools[hmapget(bools, &f)].val == 1);
    hmapfree(bools);
    u64_entry* u64s = NULL;
    for(size_t i = 1; i <= 1000; ++i) {
        uint64_t k = (uint64_t) i * 0x9E3779B97F4A7C15ULL;
        u64_entry* old = hmapinsert(u64s, &k, i);
        (void) old;
        ASSERT(old == NULL, "hh_hmapinsert replaced uint64_t key %zu", i);
    }
    uint64_t edge[] = { 0, UINT64_MAX };
    for(size_t i = 0; i < ARR_LEN(edge); ++i) {
        u64_entry* old = hmapinsert(u64s, &edge[i], i);
        (void) old;
        ASSERT(old == NULL);
    }
    for(size_t i = 1; i <= 1000; ++i) {
        uint64_t k = (uint64_t) i * 0x9E3779B97F4A7C15ULL;
        size_t idx = hmapget(u64s, &k);
        (void) idx;
        ASSERT(idx < hmaplen(u64s) && u64s[idx].val == i, "hh_hmapget failed for uint64_t key %zu", i);
    }
    ASSERT(u64s[hmapget(u64s, &edge[0])].val == 0 && u64s[hmapget(u64s, &edge[1])].val == 1);
    hmapfree(u64s);
    double_entry* doubles = NULL;
    double pos_zero = 0.0, neg_zero = -0.0, nan = NAN, one = 1.0;
    double_entry* old_double = hmapinsert(doubles, &pos_zero, 1);
    (void) old_double;
    ASSERT(old_double == NULL);
    old_double = hmapinsert(doubles, &neg_zero, 2);
    ASSERT(old_double == NULL, "0.0 and -0.0 should be distinct keys");
    old_double = hmapinsert(doubles, &nan, 3);
    ASSERT(old_double == NULL);
    old_double = hmapinsert(doubles, &one, 4);
    ASSERT(old_double == NULL);
    ASSERT(hmaplen(doubles) == 4 && doubles[hmapget(doubles, &nan)].val == 3, "NaN key should match its own bit pattern");
    ASSERT(doubles[hmapget(doubles, &neg_zero)].val == 2 && doubles[hmapget(doubles, &pos_zero)].val == 1);
    hmapfree(doubles);
    ptr_entry* ptrs = NULL;
    int objs[16];
    for(int i = 0; i < 16; ++i) {
        void* k = &objs[i];
        ptr_entry* old = hmapinsert(ptrs, &k, i);
        (void) old;
        ASSERT(old == NULL);
    }
    void* null_key = NULL;
    ptr_entry* old_ptr = hmapinsert(ptrs, &null_key, -1);
    (void) old_ptr;
    ASSERT(old_ptr == NULL);
    for(int i = 0; i < 16; ++i) {
        void* k = &objs[i];
        size_t idx = hmapget(ptrs, &k);
        (void) idx;
        ASSERT(idx < hmaplen(ptrs) && ptrs[idx].val == i, "hh_hmapget failed for pointer key %d", i);
    }
    ASSERT(ptrs[hmapget(ptrs, &null_key)].val == -1, "hh_hmapget failed for NULL pointer key");
    hmapfree(ptrs);
    thunk_entry* thunks = NULL;
    thunk_f fns[] = { thunk_a, thunk_b, thunk_c };
    const char* names[] = { "a", "b", "c" };
    for(size_t i = 0; i < ARR_LEN(fns); ++i) {
        thunk_entry* old = hmapinsert(thunks, &fns[i], names[i]);
        (void) old;
        ASSERT(old == NULL);
    }
    thunk_f look = thunk_b;
    size_t idx = hmapget(thunks, &look);
    (void) idx;
    ASSERT(idx < hmaplen(thunks) && strcmp(thunks[idx].val, "b") == 0 && thunks[idx].key == thunk_b,
        "hh_hmapget failed for function pointer key");
    hmapfree(thunks);
}

static void
test_array_keys(void) {
    const char* words[] = { "red", "orange", "yellow", "green", "blue", "indigo", "violet", "a much longer key of 31 chars!!" };
    str32_entry* map = NULL;
    for(size_t i = 0; i < ARR_LEN(words); ++i) {
        char k[32];
        memset(k, 0, sizeof(k));
        strcpy(k, words[i]);
        str32_entry* old = hmapinsert(map, &k, (int) i);
        (void) old;
        ASSERT(old == NULL, "hh_hmapinsert replaced char[32] key \"%s\"", words[i]);
    }
    for(size_t i = 0; i < ARR_LEN(words); ++i) {
        char look[32] = { 0 };
        strcpy(look, words[i]);
        size_t idx = hmapget(map, &look);
        (void) idx;
        ASSERT(idx < hmaplen(map) && strcmp(map[idx].key, words[i]) == 0 && map[idx].val == (int) i,
            "hh_hmapget failed for char[32] key \"%s\"", words[i]);
    }
    for(size_t i = 0; i < ARR_LEN(words); i += 2) {
        char look[32] = { 0 };
        strcpy(look, words[i]);
        str32_entry* rem = hmapremove(map, &look);
        (void) rem;
        ASSERT(rem != NULL && strcmp(rem->key, words[i]) == 0, "hh_hmapremove failed for char[32] key \"%s\"", words[i]);
    }
    ASSERT(hmaplen(map) == ARR_LEN(words) / 2, "char[32] keys wrong len: %zu", hmaplen(map));
    hmapfree(map);
    str8_entry* small = NULL;
    const char* shorts[] = { "abcdefg", "abcdef", "", "zzzzzzz" };
    for(size_t i = 0; i < ARR_LEN(shorts); ++i) {
        char k[8] = { 0 };
        strcpy(k, shorts[i]);
        str8_entry* old = hmapinsert(small, &k, (int) i);
        (void) old;
        ASSERT(old == NULL, "hh_hmapinsert replaced char[8] key \"%s\"", shorts[i]);
    }
    for(size_t i = 0; i < ARR_LEN(shorts); ++i) {
        char look[8] = { 0 };
        strcpy(look, shorts[i]);
        size_t idx = hmapget(small, &look);
        (void) idx;
        ASSERT(idx < hmaplen(small) && small[idx].val == (int) i, "hh_hmapget failed for char[8] key \"%s\"", shorts[i]);
    }
    hmapfree(small);
    vec3_entry* vecs = NULL;
    for(int i = 0; i < 100; ++i) {
        int k[3] = { i, i * 2, -i };
        vec3_entry* old = hmapinsert(vecs, &k, i);
        (void) old;
        ASSERT(old == NULL, "hh_hmapinsert replaced int[3] key %d", i);
    }
    for(int i = 0; i < 100; ++i) {
        int look[3] = { i, i * 2, -i };
        size_t idx = hmapget(vecs, &look);
        (void) idx;
        ASSERT(idx < hmaplen(vecs) && vecs[idx].val == i && vecs[idx].key[1] == i * 2, "hh_hmapget failed for int[3] key %d", i);
    }
    int miss[3] = { 1, 2, 3 };
    (void) miss;
    ASSERT(hmapget(vecs, &miss) == SIZE_MAX, "hh_hmapget found absent int[3] key");
    hmapfree(vecs);
}

static void
test_struct_keys(void) {
    padded_entry* zeroed = NULL;
    for(int i = 0; i < 100; ++i) {
        padded_key k;
        memset(&k, 0, sizeof(k));
        k.tag = (char) ('a' + i % 26);
        k.id = i;
        k.sub = (short) -i;
        padded_entry* old = hmapinsert(zeroed, &k, i);
        (void) old;
        ASSERT(old == NULL, "hh_hmapinsert replaced memset padded key %d", i);
    }
    for(int i = 0; i < 100; ++i) {
        padded_key look;
        memset(&look, 0, sizeof(look));
        look.tag = (char) ('a' + i % 26);
        look.id = i;
        look.sub = (short) -i;
        size_t idx = hmapget(zeroed, &look);
        (void) idx;
        ASSERT(idx < hmaplen(zeroed) && zeroed[idx].val == i, "hh_hmapget failed for memset padded key %d", i);
    }
    hmapfree(zeroed);
    padded_entry* fieldwise = NULL;
    hmapconfig(fieldwise, .key_f.hash = hash_padded, .key_f.comp = comp_padded);
    for(int i = 0; i < 100; ++i) {
        padded_key k;
        k.tag = (char) ('a' + i % 26);
        k.id = i;
        k.sub = (short) -i;
        padded_entry* old = hmapinsert(fieldwise, &k, i);
        (void) old;
        ASSERT(old == NULL, "hh_hmapinsert replaced field-wise padded key %d", i);
    }
    for(int i = 0; i < 100; i += 3) {
        padded_key look;
        look.tag = (char) ('a' + i % 26);
        look.id = i;
        look.sub = (short) -i;
        padded_entry* rem = hmapremove(fieldwise, &look);
        (void) rem;
        ASSERT(rem != NULL && rem->val == i, "hh_hmapremove failed for field-wise padded key %d", i);
    }
    for(int i = 0; i < 100; ++i) {
        padded_key look;
        look.tag = (char) ('a' + i % 26);
        look.id = i;
        look.sub = (short) -i;
        size_t idx = hmapget(fieldwise, &look);
        (void) idx;
        if(i % 3 == 0) ASSERT(idx == SIZE_MAX, "hh_hmapremove left field-wise padded key %d", i);
        else ASSERT(idx < hmaplen(fieldwise) && fieldwise[idx].val == i, "hh_hmapget failed for field-wise padded key %d", i);
    }
    hmapfree(fieldwise);
    blob_entry* blobs = NULL;
    blob_key k;
    for(size_t i = 0; i < 200; ++i) {
        for(size_t j = 0; j < sizeof(k.bytes); ++j) k.bytes[j] = (unsigned char) (i * 7 + j);
        blob_entry* old = hmapinsert(blobs, &k, i);
        (void) old;
        ASSERT(old == NULL, "hh_hmapinsert replaced blob key %zu", i);
    }
    for(size_t i = 0; i < 200; i += 2) {
        for(size_t j = 0; j < sizeof(k.bytes); ++j) k.bytes[j] = (unsigned char) (i * 7 + j);
        blob_entry* rem = hmapremove(blobs, &k);
        (void) rem;
        ASSERT(rem != NULL && rem->val == i && memcmp(&rem->key, &k, sizeof(k)) == 0, "hh_hmapremove failed for blob key %zu", i);
    }
    for(size_t i = 1; i < 200; i += 2) {
        for(size_t j = 0; j < sizeof(k.bytes); ++j) k.bytes[j] = (unsigned char) (i * 7 + j);
        size_t idx = hmapget(blobs, &k);
        (void) idx;
        ASSERT(idx < hmaplen(blobs) && blobs[idx].val == i, "hh_hmapget failed for blob key %zu", i);
    }
    hmapfree(blobs);
    char text[] = "one two three two one";
    span_entry* spans = NULL;
    hmapconfig(spans, .key_f.hash = span_hash, .key_f.comp = span_comp);
    span_t it = span(text);
    span_t tok;
    while(tok = span_next(&it, .delim = " "), tok.ptr != NULL) {
        size_t idx = hmapget(spans, &tok);
        if(idx == SIZE_MAX) (void) hmapinsert(spans, &tok, 1);
        else spans[idx].val++;
    }
    ASSERT(hmaplen(spans) == 3, "span keys wrong len: %zu", hmaplen(spans));
    tok = span("one");
    ASSERT(spans[hmapget(spans, &tok)].val == 2);
    tok = span("three");
    ASSERT(spans[hmapget(spans, &tok)].val == 1);
    hmapfree(spans);
}

static void
test_cstr_keys(void) {
    const char* keys[] = { "alpha", "beta", "gamma", "delta", "epsilon" };
    cstr_entry* map = NULL;
    hmapconfig(map, .key_f.hash = cstr_hash, .key_f.comp = cstr_comp);
    for(size_t i = 0; i < ARR_LEN(keys); ++i) {
        cstr_entry* old = hmapinsert(map, &keys[i], heap_str(keys[i]));
        (void) old;
        ASSERT(old == NULL, "hh_hmapinsert replaced cstr key \"%s\"", keys[i]);
    }
    char buf[16];
    strcpy(buf, "gamma");
    const char* look = buf;
    size_t idx = hmapget(map, &look);
    (void) idx;
    ASSERT(idx < hmaplen(map) && strcmp(map[idx].val, "gamma") == 0, "hh_hmapget failed for distinct cstr pointer");
    cstr_entry* old = hmapinsert(map, &keys[1], heap_str("BETA"));
    ASSERT(old != NULL && strcmp(old->val, "beta") == 0, "hh_hmapinsert returned wrong replaced entry");
    free(old->val);
    cstr_entry* rem = hmapremove(map, &keys[0]);
    ASSERT(rem != NULL && strcmp(rem->val, "alpha") == 0, "hh_hmapremove returned wrong entry");
    free(rem->val);
    idx = hmapget(map, &keys[1]);
    ASSERT(idx < hmaplen(map) && strcmp(map[idx].val, "BETA") == 0, "hh_hmapinsert did not replace value");
    for(size_t i = 0; i < hmaplen(map); ++i) free(map[i].val);
    hmapfree(map);
    heap_entry* heap = NULL;
    hmapconfig(heap, .key_f.hash = cstr_hash, .key_f.comp = cstr_comp);
    for(int i = 0; i < 64; ++i) {
        char tmp[16];
        snprintf(tmp, sizeof(tmp), "key%d", i);
        char* k = heap_str(tmp);
        heap_entry* prev = hmapinsert(heap, &k, heap_str(tmp));
        (void) prev;
        ASSERT(prev == NULL, "hh_hmapinsert replaced heap key \"%s\"", tmp);
    }
    char* k = heap_str("key5");
    heap_entry* prev = hmapinsert(heap, &k, heap_str("five"));
    ASSERT(prev != NULL && strcmp(prev->key, "key5") == 0 && prev->key != k, "hh_hmapinsert returned wrong heap entry");
    free(prev->key);
    free(prev->val);
    char lookup[] = "key10";
    char* lookup_ptr = lookup;
    heap_entry* gone = hmapremove(heap, &lookup_ptr);
    ASSERT(gone != NULL && strcmp(gone->key, "key10") == 0, "hh_hmapremove returned wrong heap entry");
    free(gone->key);
    free(gone->val);
    ASSERT(hmaplen(heap) == 63, "heap keys wrong len: %zu", hmaplen(heap));
    for(size_t i = 0; i < hmaplen(heap); ++i) {
        free(heap[i].key);
        free(heap[i].val);
    }
    hmapfree(heap);
    cstr_entry* nulls = NULL;
    hmapconfig(nulls, .key_f.hash = cstr_hash, .key_f.comp = cstr_comp);
    const char* null_key = NULL;
    const char* empty_key = "";
    cstr_entry* null_old = hmapinsert(nulls, &null_key, NULL);
    (void) null_old;
    ASSERT(null_old == NULL, "hh_hmapinsert replaced NULL cstr key");
    null_old = hmapinsert(nulls, &empty_key, NULL);
    ASSERT(null_old == NULL && hmaplen(nulls) == 2, "NULL and empty cstr keys collided");
    const char* other_null = NULL;
    idx = hmapget(nulls, &other_null);
    ASSERT(idx < hmaplen(nulls) && nulls[idx].key == NULL, "hh_hmapget failed for NULL cstr key");
    null_old = hmapinsert(nulls, &other_null, NULL);
    ASSERT(null_old != NULL && hmaplen(nulls) == 2, "NULL cstr key was not replaced");
    cstr_entry* null_rem = hmapremove(nulls, &null_key);
    (void) null_rem;
    ASSERT(null_rem != NULL && hmaplen(nulls) == 1, "hh_hmapremove failed for NULL cstr key");
    hmapfree(nulls);
}

static void
test_aliasing(void) {
    _Bool present[FUZZ_RANGE] = {0};
    int vals[FUZZ_RANGE] = {0};
    int_entry* map = NULL;
    for(int k = 0; k < 14; ++k) {
        (void) hmapinsert(map, &k, k);
        present[k] = 1;
        vals[k] = k;
    }
    int_entry* old = hmapinsert(map, &map[3].key, 99);
    ASSERT(old != NULL && old->key == 3 && old->val == 3, "self-aliased replace across grow returned wrong entry");
    vals[3] = 99;
    check_int_map(map, present, vals, "alias grow");
    for(int i = 0; i < 200; ++i) {
        size_t idx = (size_t) i % hmaplen(map);
        int key = map[idx].key;
        old = hmapinsert(map, &map[idx].key, i);
        ASSERT(old != NULL && old->key == key, "self-aliased replace returned wrong entry");
        vals[key] = i;
    }
    check_int_map(map, present, vals, "alias replace");
    int k = 40;
    (void) hmapinsert(map, &k, 1);
    old = hmapinsert(map, &k, 2);
    ASSERT(old != NULL, "replace before returned-entry reinsert failed");
    int_entry* again = hmapinsert(map, &old->key, 3);
    (void) again;
    ASSERT(again != NULL && again->key == 40 && again->val == 2, "reinsert from returned entry failed");
    present[40] = 1;
    vals[40] = 3;
    check_int_map(map, present, vals, "alias returned replace");
    int_entry* rem = hmapremove(map, &k);
    ASSERT(rem != NULL && rem->key == 40, "hh_hmapremove before returned-entry reinsert failed");
    again = hmapinsert(map, &rem->key, 4);
    ASSERT(again == NULL, "reinsert of removed entry replaced something");
    vals[40] = 4;
    check_int_map(map, present, vals, "alias returned remove");
    hmapfree(map);
    ASSERT(map == NULL, "hh_hmapfree did not set map to NULL");
}

static void
test_value_order(void) {
    int_entry* map = NULL;
    int k = 7;
    (void) hmapinsert(map, &k, 1);
    for(int i = 0; i < 40; ++i) {
        int other = 100 + i;
        (void) hmapinsert(map, &other, i);
        (void) hmapinsert(map, &k, map[hmapget(map, &k)].val + 1);
    }
    size_t idx = hmapget(map, &k);
    ASSERT(idx < hmaplen(map) && map[idx].val == 41, "counter idiom lost increments: %d", map[idx].val);
    int_entry* old = hmapinsert(map, &k, map[idx].val * 2);
    (void) old;
    ASSERT(old != NULL && old->val == 41 && map[hmapget(map, &k)].val == 82, "value read from replaced entry was wrong");
    hmapfree(map);
}

static void
test_layout(void) {
    rev_entry* rev = NULL;
    for(short i = 0; i < 50; ++i) {
        rev_entry* old = hmapinsert(rev, &i, (double) i / 4.0);
        (void) old;
        ASSERT(old == NULL);
    }
    for(short i = 0; i < 50; ++i) {
        size_t idx = hmapget(rev, &i);
        (void) idx;
        ASSERT(idx < hmaplen(rev) && rev[idx].key == i && rev[idx].val == (double) i / 4.0,
            "hh_hmapget failed with val before key: %d", i);
    }
    hmapfree(rev);
    extra_entry* extra = NULL;
    for(int i = 0; i < 10; ++i) {
        extra_entry* old = hmapinsert(extra, &i, i * 10);
        (void) old;
        ASSERT(old == NULL);
    }
    for(size_t i = 0; i < hmaplen(extra); ++i)
        ASSERT(extra[i].pre == 0 && extra[i].mid == 0 && extra[i].post == 0, "hh_hmapinsert did not zero extra fields");
    int k = 4;
    size_t idx = hmapget(extra, &k);
    extra[idx].pre = 7;
    extra[idx].post = 9;
    extra_entry* old = hmapinsert(extra, &k, -1);
    (void) old;
    ASSERT(old != NULL && old->pre == 7 && old->post == 9 && old->val == 40, "hh_hmapinsert returned wrong replaced extra entry");
    idx = hmapget(extra, &k);
    ASSERT(extra[idx].pre == 0 && extra[idx].post == 0 && extra[idx].val == -1, "hh_hmapinsert did not reset replaced entry");
    hmapfree(extra);
}

static void
test_value_types(void) {
    vec4_entry* vecs = NULL;
    for(int i = 0; i < 20; ++i) {
        vec4 v = { { i, i + 1, i + 2, i + 3 } };
        vec4_entry* old = hmapinsert(vecs, &i, v);
        (void) old;
        ASSERT(old == NULL);
    }
    for(int i = 0; i < 20; ++i) {
        size_t idx = hmapget(vecs, &i);
        (void) idx;
        ASSERT(idx < hmaplen(vecs) && vecs[idx].val.data[0] == i && vecs[idx].val.data[3] == i + 3,
            "hh_hmap lost struct-wrapped array value %d", i);
    }
    hmapfree(vecs);
    struct ld_probe { char c; long double ld; };
    ld_entry* lds = NULL;
    for(int i = 0; i < 100; ++i) {
        char k = (char) i;
        ld_entry* old = hmapinsert(lds, &k, (long double) i / 3.0L);
        (void) old;
        ASSERT(old == NULL);
    }
    for(size_t i = 0; i < hmaplen(lds); ++i)
        ASSERT(((uintptr_t) &lds[i].val) % offsetof(struct ld_probe, ld) == 0, "long double value misaligned at %zu", i);
    for(int i = 0; i < 100; ++i) {
        char k = (char) i;
        size_t idx = hmapget(lds, &k);
        (void) idx;
        ASSERT(idx < hmaplen(lds) && lds[idx].val == (long double) i / 3.0L, "hh_hmap lost long double value %d", i);
    }
    hmapfree(lds);
    static const int targets[4] = { 10, 20, 30, 40 };
    cptr_entry* cptrs = NULL;
    for(int i = 0; i < 4; ++i) {
        cptr_entry* old = hmapinsert(cptrs, &i, &targets[i]);
        (void) old;
        ASSERT(old == NULL);
    }
    for(int i = 0; i < 4; ++i) {
        size_t idx = hmapget(cptrs, &i);
        (void) idx;
        ASSERT(idx < hmaplen(cptrs) && cptrs[idx].val == &targets[i] && *cptrs[idx].val == (i + 1) * 10);
    }
    hmapfree(cptrs);
    fpval_entry* fps = NULL;
    thunk_f fns[] = { thunk_a, thunk_b, thunk_c };
    for(int i = 0; i < 3; ++i) {
        fpval_entry* old = hmapinsert(fps, &i, fns[i]);
        (void) old;
        ASSERT(old == NULL);
    }
    for(int i = 0; i < 3; ++i) {
        size_t idx = hmapget(fps, &i);
        ASSERT(idx < hmaplen(fps) && fps[idx].val == fns[i], "hh_hmap lost function pointer value %d", i);
        fps[idx].val();
    }
    hmapfree(fps);
}

static void
test_edges(void) {
    int_entry* map = NULL;
    int k = 3;
    ASSERT(hmaplen(map) == 0);
    ASSERT(hmapget(map, &k) == SIZE_MAX, "hh_hmapget on NULL map");
    ASSERT(hmapremove(map, &k) == NULL, "hh_hmapremove on NULL map");
    hmapfree(map);
    int_entry* old = hmapinsert(map, &k, 1);
    (void) old;
    ASSERT(old == NULL);
    old = hmapinsert(map, &k, 2);
    ASSERT(old != NULL && old->key == 3 && old->val == 1, "hh_hmapinsert returned entry unreadable");
    int_entry* rem = hmapremove(map, &k);
    (void) rem;
    ASSERT(rem != NULL && rem->val == 2 && hmaplen(map) == 0, "hh_hmapremove failed on single entry");
    rem = hmapremove(map, &k);
    ASSERT(rem == NULL, "hh_hmapremove on emptied map");
    ASSERT(hmapget(map, &k) == SIZE_MAX, "hh_hmapget on emptied map");
    old = hmapinsert(map, &k, 3);
    ASSERT(old == NULL && hmaplen(map) == 1 && map[0].val == 3, "hh_hmapinsert failed after emptying");
    hmapfree(map);
    int_entry* configured = NULL;
    hmapconfig(configured, .reserve = 3, .bucket_count = 2);
    ASSERT(configured != NULL && hmaplen(configured) == 0, "hh_hmapconfig did not allocate");
    ASSERT(hmapget(configured, &k) == SIZE_MAX, "hh_hmapget on configured empty map");
    hmapfree(configured);
    ASSERT(configured == NULL, "hh_hmapfree did not set map to NULL");
    hmapfree(configured);
}

int
main(void) {
    test_fuzz();
    test_scalar_keys();
    test_array_keys();
    test_struct_keys();
    test_cstr_keys();
    test_layout();
    test_value_types();
    test_edges();
    test_aliasing();
    test_value_order();
    return 0;
}
