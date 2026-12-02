#ifndef HH__
#define HH__

#ifndef _WIN32
#ifndef _DEFAULT_SOURCE
#define _DEFAULT_SOURCE
#endif // not _DEFAULT_SOURCE
#ifdef _POSIX_C_SOURCE
#undef _POSIX_C_SOURCE
#endif // _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#else
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif // not _WIN32_WINNT
#ifdef __MINGW32__
#ifndef __USE_MINGW_ANSI_STDIO
#define __USE_MINGW_ANSI_STDIO
#endif // not __USE_MINGW_ANSI_STDIO
#endif // __MINGW32__
#endif // _WIN32

#include <stdio.h>
#include <stddef.h>
#include <stdint.h>
#include <assert.h>

#ifndef _WIN32
#include <sys/time.h>
#endif // not _WIN32

// to enable logging, define HH_LOG to be one of the following
#define HH_LOG_ERR (1 << 0) // log only errors
#define HH_LOG_MSG (1 << 1) // log info and errors
#define HH_LOG_DBG (1 << 2) // log everything

// change the streams for different log levels through bitflags:
// hh_log_stream_set(HH_LOG_ERR | HH_LOG_DBG, fopen("log.txt", "a"))
// passing NULL resets the standard log stream for that level
void
hh_log_stream_set(int level, FILE* stream);
// unlike the setter, this does not accept multiple log levels
FILE*
hh_log_stream_get(int level);

// all logging functions have the same behavior as printf,
// HH_ERR logs to stderr instead of stdout
// the block logging functions allow building a log message incrementally,
// useful for printing arrays, etc.
// within the block, HH_LOG_APPEND extends the log
// the log statement produced is automatically newline-terminated 
#if defined(HH_LOG) && HH_LOG >= HH_LOG_DBG
#define HH_DBG(...) do { \
    fprintf(hh_log_stream_get(HH_LOG_DBG), "DEBUG [%s:%d]: ", __FILE__, __LINE__); \
    fprintf(hh_log_stream_get(HH_LOG_DBG), __VA_ARGS__); \
    fputc('\n', hh_log_stream_get(HH_LOG_DBG)); \
} while(0)
#define HH_DBG_BLOCK HH_LOG_BLOCK(hh_log_stream_get(HH_LOG_DBG), "DEBUG")
#else // HH_LOG >= HH_LOG_DBG
#define HH_DBG(...)
#define HH_DBG_BLOCK HH__LOG_BLOCK_OFF
#endif // HH_LOG < HH_LOG_DBG
#if defined(HH_LOG) && HH_LOG >= HH_LOG_MSG
#define HH_MSG(...) do { \
    fprintf(hh_log_stream_get(HH_LOG_MSG), "INFO [%s:%d]: ", __FILE__, __LINE__); \
    fprintf(hh_log_stream_get(HH_LOG_MSG), __VA_ARGS__); \
    fputc('\n', hh_log_stream_get(HH_LOG_MSG)); \
} while(0)
#define HH_MSG_BLOCK HH_LOG_BLOCK(hh_log_stream_get(HH_LOG_MSG), "INFO")
#else // HH_LOG >= HH_LOG_MSG
#define HH_MSG(...)
#define HH_MSG_BLOCK HH__LOG_BLOCK_OFF
#endif // HH_LOG < HH_LOG_MSG
#if defined(HH_LOG) && HH_LOG >= HH_LOG_ERR
#define HH_ERR(...) do { \
    fprintf(hh_log_stream_get(HH_LOG_ERR), "ERROR [%s:%d]: ", __FILE__, __LINE__); \
    fprintf(hh_log_stream_get(HH_LOG_ERR), __VA_ARGS__); \
    fputc('\n', hh_log_stream_get(HH_LOG_ERR)); \
} while(0)
#define HH_ERR_BLOCK HH_LOG_BLOCK(hh_log_stream_get(HH_LOG_ERR), "ERROR")
#else // HH_LOG >= HH_LOG_ERR
#define HH_ERR(...)
#define HH_ERR_BLOCK HH__LOG_BLOCK_OFF
#endif // HH_LOG < HH_LOG_ERR
#define HH_LOG_APPEND(...) fprintf((FILE*) HH_LOG_BLOCK_stream, __VA_ARGS__)

// min and max
#define HH_MAX(x, y) (((x) > (y)) ? (x) : (y))
#define HH_MIN(x, y) (((x) < (y)) ? (x) : (y))

// array length (ONLY for stack-allocated arrays)
#define HH_ARR_LEN(arr) (sizeof(arr) / sizeof((arr)[0]))

// useful attributes for function declarations
#if defined(__GNUC__) || defined(__clang__)
#define HH_UNUSED __attribute__((unused))
#else
#define HH_UNUSED
#endif
#if defined(__GNUC__) || defined(__clang__)
#define HH_FALLTHROUGH __attribute__((fallthrough))
#else
#define HH_FALLTHROUGH
#endif

// stringify
#define HH_STRINGIFY(x) HH__STRINGIFY(x)
// stringify booleans
// example: printf("flag: %s\n", HH_STRINGIFY_BOOL(flag));
#define HH_STRINGIFY_BOOL(x) ((x) ? "true" : "false")

// concatenate two macro arguments
#define HH_CONCATENATE(a, b) HH__CONCATENATE(a, b)

// standard assertion with variadic error message
// assertion failures are the fault of the developer

// accepts a condition expression and an optional format string & args
#define HH_ASSERT(...) HH_CONCATENATE(HH__ASSERT, HH_HAS_ARGS(__VA_ARGS__))(__VA_ARGS__)
// invariant violation assertion failures are the fault of the 'user'
#define HH_ASSERT_INVARIANT(cond) HH_ASSERT(cond, "Invariant violated: %s", HH_STRINGIFY(cond))
// use this for unreachable branches
// for example, default cases in switch blocks
#define HH_UNREACHABLE HH_ASSERT(0, "Unreachable!")

// wrappers that assert allocation success
#define hh_malloc_checked(size) HH__malloc_checked((size), __FILE__, __LINE__)
#define hh_calloc_checked(num, size) HH__calloc_checked((num), (size), __FILE__, __LINE__)
#define hh_realloc_checked(ptr, size) HH__realloc_checked((void**) &(ptr), (size), __FILE__, __LINE__)

// union to easily pass around and store function pointers as data pointers
// without breaking C99 conventions
typedef union {
    const void* _ptr;
    void (*_fp)(void);
} hh_fp_wrap_t;

// accepts a function pointer and returns hh_fp_wrap_t
#define hh_fp_wrap(fp) ((hh_fp_wrap_t) { ._fp = (void(*)(void)) (fp) })
// accepts hh_fp_wrap_t* and returns a function pointer specified by fp_type
#define hh_fp_unwrap(fp_wrap, fp_type) ((fp_type) ((fp_wrap) ? (((hh_fp_wrap_t*) (fp_wrap))->_fp) : NULL))

// returns the number of arguments in __VA_ARGS__
// original source: https://groups.google.com/g/comp.std.c/c/d-6Mj5Lko_s?pli=1
#define HH_ARGS_LENGTH(...) HH__ARGS_LENGTH(__VA_ARGS__, HH__ARGS_LENGTH_JOIN())
// resolves to 0 when __VA_ARGS__ has exactly 1 argument, 0 otherwise
#define HH_HAS_ARGS(...) HH__HAS_ARGS(__VA_ARGS__)

// Adapted from...
// stb_ds.h - v0.67 - public domain data structures - Sean Barrett 2019

// hh_darrclear    sets array length to 0
// hh_darrfree     frees the array and sets it to NULL
// hh_darrlast     returns the last element by value
// hh_darrput      inserts a value, returns assignment result
// hh_darrputstr   pushes cstr to a char array (ensures null-termination), return pointer to start of str
// hh_darrputstrn  same as above, just copies the first n-characters of the string
// hh_darrpop      removes the last element and returns it by value
// hh_darradd      adds n zero-initialized elements to the array, returns the index to the 1st new element
// hh_darrlen      returns array length
// hh_darrcap      returns array capacity
// hh_darrswap     swaps the elements at 2 indices
// hh_darrswapdel  deletes the ith element by swapping it with the last element, then popping

#define hh_darrclear(arr)           (((arr) == NULL) ? 0 : (hh_darrheader(arr)->len = 0))
#define hh_darrfree(arr)            ((void) (((arr) == NULL) ? (void) 0 : free(hh_darrheader(arr))), (arr) = NULL)
#define hh_darrlast(arr)            ((arr)[(assert(hh_darrlen(arr) > 0), hh_darrheader(arr)->len - 1)])
#define hh_darrput(arr, val)        ((void) hh_darrgrow(arr, 1), (arr)[(hh_darrheader(arr)->len)++] = (val))
#define hh_darrputstr(arr, str)     ((void) sizeof(char[(sizeof(*(arr)) == 1) ? 1 : -1]), \
    HH__darrputstr((void**) &(arr), (str)))
#define hh_darrputstrn(arr, str, n) ((void) sizeof(char[(sizeof(*(arr)) == 1) ? 1 : -1]), \
    HH__darrputstrn((void**) &(arr), (str), (n)))
#define hh_darrpop(arr)             ((arr)[(assert(hh_darrlen(arr) > 0), --(hh_darrheader(arr)->len))])
#define hh_darradd(arr, n)          (HH__darraddn((void**) &(arr), (n), sizeof *(arr)))
#define hh_darrlen(arr)             (((arr) == NULL) ? 0 : hh_darrheader(arr)->len)
#define hh_darrcap(arr)             (((arr) == NULL) ? 0 : hh_darrheader(arr)->cap)
#define hh_darrswap(arr, i, j)      (HH__darrswap((arr), (i), (j)))
#define hh_darrswapdel(arr, i)      (HH__darrswap((arr), (i), hh_darrlen(arr) - 1), hh_darrpop(arr))

// hh_path_alloc
// [in const] raw: a cstr representing a raw path
// return: heap-allocated dynamic array containing the normalized path, NULL on failure
// This function creates a normalized path where...
// * relative paths are made absolute using the current working directory
// * components are separated by a single "/" and final slashes are stripped
// * "." components are removed, ".." components are kept verbatim
// * (WINDOWS ONLY) backslashes "\\" are also separators and volume names are capitalized "c:" -> "C:"
// * (WINDOWS ONLY) only drive paths are supported, UNC and device paths return NULL
// Symbolic links are not followed, see hh_path_resolve
char*
hh_path_alloc(const char* raw);
// hh_path_resolve
// [in] path: a path originally constructed with hh_path_alloc
// return: same as [in] path, or NULL on failure (the path is freed)
// Resolves ".." components and every symbolic link in the existing prefix of the path,
// components that do not exist are kept (like `readlink -m`)
// Fails on symbolic link loops, and on Windows when a link resolves to a UNC path
#define hh_path_resolve(path) ((path) = HH__path_resolve(path))
// hh_path_exists
// [in const] path: a path originally constructed with hh_path_alloc
// return: truthy if path exists, false otherwise
// Symbolic links are followed, so a dangling link does not exist
_Bool
hh_path_exists(const char* path);
// hh_path_is_file
// [in const] path: a path originally constructed with hh_path_alloc
// return: truthy if path exists and points to a regular file, false otherwise
// Symbolic links are followed
_Bool
hh_path_is_file(const char* path);
// hh_path_is_root
// [in const] path: a path originally constructed with hh_path_alloc
// return: truthy if path is a root path (eg. "C:/" or "/"), false otherwise
_Bool 
hh_path_is_root(const char* path);
// hh_path_join
// [in] path: a path originally constructed with hh_path_alloc
// [in] ...: any number of path elements that should be joined
// return: same as [in] path
// This is structued as a macro to avoid the case where a reallocation
// causes the input and output pointers to differ.
// Elements are normalized like hh_path_alloc and always treated as relative,
// symbolic links are not followed
// NULL is returned when the provided path is NULL
#define hh_path_join(path, ...) ((path) = HH__path_join((path), __VA_ARGS__, (const char*) NULL))
// hh_path_name
// [in const] path: a path originally constructed with hh_path_alloc
// return: a pointer to the first character of the last path element
// This function does not allocate
const char*
hh_path_name(const char* path);
// hh_path_parent
// [in] path: a path originally constructed with hh_path_alloc
// return: same as [in] path, or NULL if path is NULL or already a root path
// Removes the final element from the path, a final ".." is removed like any other element
// A root path is left unchanged
char*
hh_path_parent(char* path);
// hh_path_free
// [in] path: a path originally constructed with hh_path_alloc
// return: void
// Frees the path and sets it to NULL
#define hh_path_free hh_darrfree

// each value represents a major release of the C standard
// this allows you to check the standard at both compile and runtime
#define HH_EDITION_89 0L
#define HH_EDITION_90 1L
#define HH_EDITION_94 199409L
#define HH_EDITION_99 199901L
#define HH_EDITION_11 201112L
#define HH_EDITION_17 201710L
#define HH_EDITION_23 202311L

typedef long hh_edition_t;

// hh_edition_supported
// [in] ed: the standard you want to check (HH_EDITION_89, etc)
// return: truthy if the standard is supported, false otherwise
_Bool
hh_edition_supported(hh_edition_t ed);

// compile time checking, with identical logic to hh_edition_supported above
#define HH_EDITION_SUPPORTED(ed) (HH_EDITION >= (ed))

// high-precision cross-platform stopwatch
typedef struct HH__stopwatch_t hh_stopwatch_t;

// begin stopwatch
hh_stopwatch_t
hh_stopwatch_start(void);
// get time since hh_stopwatch_start (in milliseconds)
double
hh_stopwatch_duration(hh_stopwatch_t from);

// function types for hashing and comparing hmap keys
// in both cases, the pointers... point to the key's bytes
typedef size_t (*hh_hash_f)(const void* ptr, size_t sz);
typedef int    (*hh_comp_f)(const void* fst, const void* snd, size_t sz);

// default hash implementation
size_t
hh_hash_djb2(const void* ptr, size_t sz);

// implementation for cstr keys
// EXAMPLE:
// struct { const char* key; int val; }* map = NULL;
// hh_hmapconfig(map, .key_f.hash = hh_hash_cstr, .key_f.comp = hh_comp_cstr);
// const char* temp = "hello";
// hh_hmapinsert(map, &temp, 42);
size_t
hh_hash_cstr(const void* ptr, size_t sz);
int
hh_comp_cstr(const void* fst, const void* snd, size_t sz);

// configuration options for hmap
// applied through hh_hmapconfig
// see example for cstr helper functions above
typedef struct {
    struct {
        hh_hash_f hash;
        hh_comp_f comp;
    } key_f;
    size_t reserve;
    size_t bucket_count;
} hh_hmap_opt;

// hh_hmaplen     returns number of entries in the map
// hh_hmapconfig  set custom hh_hmap_opt fields, map must be NULL
// hh_hmapinsert  insert an entry, returns a pointer to the replaced entry if the key was already present
// hh_hmapget     returns the index of the entry with the given key
// hh_hmapfree    frees the hmap and sets it to NULL
// hh_hmapremove  removes an entry and returns a pointer to it

#define hh_hmaplen(map)          (((map) == NULL) ? 0 : hh_hmapheader(map)->len)
#define hh_hmapconfig(map, ...)  ((void) (HH__hmapalloc((void**) &(map), sizeof(*(map))), \
    HH__hmapconfig((void**) &(map), hh_hmapprop(map), (hh_hmap_opt) { __VA_ARGS__ })))
#define hh_hmapinsert(map, key_, val_)  (HH__hmapalloc((void**) &(map), sizeof(*(map))), \
    HH__hmapstage((void**) &(map), hh_hmapprop(map), HH__hmapkey(map, key_)), \
    (map)[hh_hmapheader(map)->len + 1].val = (val_), \
    HH__hmapcommit(map) ? &(map)[hh_hmaplen(map)] : NULL)

#define hh_hmapget(map, key_)    (HH__hmapget((map), HH__hmapkey(map, key_)))
#define hh_hmapremove(map, key_) (HH__hmapremove((map), HH__hmapkey(map, key_)))
#define hh_hmapfree(map)         (HH__hmapfree(map), (map) = NULL)

// NOTE: keys are always passed as a pointer to the type of the key field
// for array keys (eg. char key[32]) pass a pointer to the array (&arr)
// by default keys are hashed and compared bytewise, so every byte must be initialized
// (memset structs with padding, long double, etc.) unless a custom hash/comp is configured
// floating point keys compare by bit pattern (0.0 and -0.0 are distinct keys)
// values are assigned, so array values must be wrapped in a struct
// the map never frees the contents of its entries
// entries returned by hh_hmapinsert and hh_hmapremove are only valid until the next modification

// reads an entire file given by path
// returns a dynamic array with file contents (free with hh_darrfree)
// returns NULL on failure
char* 
hh_read_entire_file(const char* path);
// returns a pointer to the same string that 
// has been advanced past any initial whitespace
const char*
hh_skip_whitespace(const char* str);
// returns truthy when the `str` starts with `prefix`
_Bool
hh_has_prefix(const char* str, const char* prefix);
// returns truthy when the `str` ens with `suffix`
_Bool
hh_has_suffix(const char* str, const char* suffix);
// swaps two blocks of memory (possibly separated by other data)
// accepts differently-sized blocks
void
hh_memswap(char* fst, char* fst_end, char* snd, const char* snd_end);
// reverses bytes between ptr and end, in-place
void 
hh_memflip(char* ptr, const char* end);
// reverses n bytes starting at ptr, in-place
void 
hh_memflipn(char* ptr, size_t n);

// simple struct for calculating an incremental average
typedef struct {
    double mean;
    size_t count;
} hh_bench_t;

// add a data point to the benchmark
void
hh_bench_update(hh_bench_t* bench, double entry);

// struct representing a profiler
typedef struct HH__profiler_t hh_profiler_t;

// create a new profiler, these can be nested
void hh_profiler_start(hh_profiler_t* profiler, const char* name, hh_profiler_t* parent);
// child profilers report their results to the parent, 
// the root profile print their statistics
void
hh_profiler_end(hh_profiler_t* profiler);

// macros to avoid tracking hh_profiler_t variables
// just supply a name for the benchmark and optionally the name of the parent, i.e.
// HH_PROFILE(main);
// ...
//    HH_PROFILE(my_function, main);
//    ...
//    HH_PROFILE_END(my_function);
// ...
// HH_PROFILE_END(main);
#define HH_PROFILE(...) HH__PROFILE(__VA_ARGS__)
#define HH_PROFILE_END(name) hh_profiler_end(&_profiler_##name)

// hh_span_t is a string-view interface
// intended for parsing
typedef struct {
    char* ptr;
    char* end;
} hh_span_t;

// options for the hh_span_next family of functions/macros
// delim: the separator sequence used to split tokens
// delim_as_set: treat `delim` as a set of possible delimiters rather than a sequence
// eol: treat '\n' as a valid delimiter
// trim: trim whitespace around tokens
typedef struct {
    const char* delim;
    _Bool delim_as_set;
    _Bool eol;
    _Bool trim;
} hh_span_opt;

// returns the length of the span
#define hh_span_len(span) (((span).ptr != NULL && (span).end != NULL) ? ((size_t) ((span).end - (span).ptr)) : 0)

// format specifier and arg macro for span's
// printf(hh_span_fmt "\n", hh_span_fmt_args(span));
#define hh_span_fmt "%.*s"
#define hh_span_fmt_args(span) ((int) hh_span_len(span)), ((span).ptr)

// TODO: consider implementing a const version of hh_span_t
// creates a stack-allocated span from a null-terminated cstr
// the span does NOT contain the null-terminator
hh_span_t
hh_span(char* contents);

// grabs the next token from the span
#define hh_span_next(span, ...) HH__span_next_opt((span), (hh_span_opt) { __VA_ARGS__ })

// for use in hh_hmap's .key_f.hash and .key_f.comp
size_t 
hh_hash_span(const void* ptr, size_t sz);
int
hh_comp_span(const void* fst, const void* snd, size_t sz);

// appends a span to an hh_path
#define hh_path_join_span(path, elem) ((path) = HH__path_join_span((path), (elem)))

//
//
//

//
//
//

//
//
//

//
//
//

#define HH_LOG_BLOCK(stream, name) for(uintptr_t \
    HH_LOG_BLOCK_stream  = (uintptr_t) (stream), \
    HH_LOG_BLOCK_toggle  = (uintptr_t) (HH_LOG_APPEND("%s [%s:%d]: ", (name), __FILE__, __LINE__) == 0); \
    HH_LOG_BLOCK_toggle != (uintptr_t) '\n' && HH_LOG_BLOCK_toggle != (uintptr_t) EOF; \
    HH_LOG_BLOCK_toggle  = (uintptr_t) fputc('\n', (FILE*) HH_LOG_BLOCK_stream)) // TODO: Consider if this closing newline should be removed
#define HH__LOG_BLOCK_OFF for(uintptr_t HH_LOG_BLOCK_stream = 0; 0;)

// helper for HH_STRINGIFY
#define HH__STRINGIFY(x) #x

// helper for HH_CONCATENATE
#define HH__CONCATENATE(a, b) a##b

// plain assert (if no format string is passed to HH_ASSERT)
#define HH__ASSERT0(cond) assert(cond)
// assert with message
#ifdef NDEBUG
#define HH__ASSERT1(cond, ...) ((void) 0)
#else
#define HH__ASSERT1(cond, ...) do { \
    _Bool HH__ok = (cond); \
    if(!HH__ok) { HH_ERR(__VA_ARGS__); } \
    assert(HH__ok && #cond); \
} while(0)
#endif // NDEBUG

// helpers for checked allocations
// necessary to ensure the correct line number and file are logged
void*
HH__malloc_checked(size_t size, const char* file, int line);
void*
HH__calloc_checked(size_t num, size_t size, const char* file, int line);
void*
HH__realloc_checked(void** ptr, size_t size, const  char* file, int line);
// aborts when a dynamic array or hmap would exceed SIZE_MAX bytes, regardless of NDEBUG
void
HH__darroverflow(const char* what, const char* file, int line);

// initial capacity of dynamic array
#ifndef HH_DARR_INITIAL_CAPACITY
#define HH_DARR_INITIAL_CAPACITY 16
#endif // not HH_DARR_INITIAL_CAPACITY

// union with the strictest fundamental alignment, as max_align_t is not C99
typedef union {
    long double ld;
    long long ll;
    void* ptr;
    void (*fp)(void);
} HH__max_align_t;

// internal array components
typedef struct { 
    size_t len, cap, elem_size; 
    HH__max_align_t data[];
} hh_darrheader_t;

// helper macros for dynamic array implementation
#define hh_darrheader(arr)  (((hh_darrheader_t*) (arr)) - 1)
#define hh_darrgrow(arr, n) (HH__darrgrow((void**) &(arr), (n), sizeof(*(arr))), (arr))

// helper functions for dynamic array
void 
HH__darrgrow(void** arr_ptr, size_t n, size_t elem_size);
size_t
HH__darraddn(void** arr_ptr, size_t n, size_t elem_size);

// swaps two values, used for darrswap and darrswapdel
void
HH__darrswap(void* arr, size_t i, size_t j);

// ensures null-termination and reallocation
char*
HH__darrputstr(void** arr_ptr, const char* str);
char*
HH__darrputstrn(void** arr_ptr, const char* str, size_t n);

// returns the offset of ptr within [base, base + size), SIZE_MAX if outside
size_t
HH__darroffset(const void* base, size_t size, const void* ptr);

// length of root path is platform-dependent
#ifdef _WIN32
#define HH__PATH_ROOT_LEN 3
#else
#define HH__PATH_ROOT_LEN 1
#endif
// symbolic links followed by hh_path_resolve before failing
#define HH__PATH_LINK_MAX 40

// helper functions for hh_path
char*
HH__path_join(char* path, ...);
char*
HH__path_resolve(char* path);
char*
HH__path_append(char* path, const char* elem, size_t len);

// calculate edition using preprocessor
#if defined(__STDC__) || defined(__STDC_VERSION__)
#define HH_EDITION 0L
#ifdef __STDC_VERSION__
#ifdef HH_EDITION
#undef HH_EDITION
#endif // HH_EDITION
#define HH_EDITION 1L
#if(__STDC_VERSION__ >= 199409L)
#ifdef HH_EDITION
#undef HH_EDITION
#endif // HH_EDITION
#define HH_EDITION 199409L
#endif // 199409L
#if(__STDC_VERSION__ >= 199901L)
#ifdef HH_EDITION
#undef HH_EDITION
#endif // HH_EDITION
#define HH_EDITION 199901L
#endif // 199901L
#if(__STDC_VERSION__ >= 201112L)
#ifdef HH_EDITION
#undef HH_EDITION
#endif // HH_EDITION
#define HH_EDITION 201112L
#endif // 201112L
#if(__STDC_VERSION__ >= 201710L)
#ifdef HH_EDITION
#undef HH_EDITION
#endif // HH_EDITION
#define HH_EDITION 201710L
#endif // 201710L
#if(__STDC_VERSION__ >= 202311L)
#ifdef HH_EDITION
#undef HH_EDITION
#endif // HH_EDITION
#define HH_EDITION 202311L
#endif // 202311L
#endif // __STDC_VERSION__
#endif // __STDC__ or __STDC_VERSION__

struct HH__stopwatch_t {
#ifdef _WIN32
    long long start, freq;
#else // _WIN32
    struct timeval start;
#endif // not _WIN32
};

#define HH__ARGS_LENGTH(...) HH__ARGS_LENGTH_128(__VA_ARGS__)
#define HH__ARGS_LENGTH_128(_1, _2, _3, _4, _5, _6, _7, _8, _9, \
    _10, _11, _12, _13, _14, _15, _16, _17, _18, _19, _20, _21, \
    _22, _23, _24, _25, _26, _27, _28, _29, _30, _31, _32, _33, \
    _34, _35, _36, _37, _38, _39, _40, _41, _42, _43, _44, _45, \
    _46, _47, _48, _49, _50, _51, _52, _53, _54, _55, _56, _57, \
    _58, _59, _60, _61, _62, _63, _64, _65, _66, _67, _68, _69, \
    _70, _71, _72, _73, _74, _75, _76, _77, _78, _79, _80, _81, \
    _82, _83, _84, _85, _86, _87, _88, _89, _90, _91, _92, _93, \
    _94, _95, _96, _97, _98, _99, _100, _101, _102, _103, _104, \
    _105, _106, _107, _108, _109, _110, _111, _112, _113, _114, \
    _115, _116, _117, _118, _119, _120, _121, _122, _123, _124, \
    _125, _126, _127, N, ...) N

#define HH__ARGS_LENGTH_JOIN() \
    127, 126, 125, 124, 123, 122, 121, 120, \
    119, 118, 117, 116, 115, 114, 113, 112, \
    111, 110, 109, 108, 107, 106, 105, 104, \
    103, 102, 101, 100, 99, 98, 97, 96, 95, \
    94, 93, 92, 91, 90, 89, 88, 87, 86, 85, \
    84, 83, 82, 81, 80, 79, 78, 77, 76, 75, \
    74, 73, 72, 71, 70, 69, 68, 67, 66, 65, \
    64, 63, 62, 61, 60, 59, 58, 57, 56, 55, \
    54, 53, 52, 51, 50, 49, 48, 47, 46, 45, \
    44, 43, 42, 41, 40, 39, 38, 37, 36, 35, \
    34, 33, 32, 31, 30, 29, 28, 27, 26, 25, \
    24, 23, 22, 21, 20, 19, 18, 17, 16, 15, \
    14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0

#define HH__HAS_ARGS(...) HH__ARGS_LENGTH_128(__VA_ARGS__, \
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, \
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, \
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, \
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, \
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, \
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, \
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, \
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, )

// the default number of buckets to be used by hh_hmap
#ifndef HH_BUCKET_COUNT
#define HH_BUCKET_COUNT 16
#endif // not HH_BUCKET_COUNT

// descriptor for hmap entry, computed via hh_hmapprop
typedef struct {
    size_t sz_key, off_key;
    size_t sz_val, off_val;
    size_t sz_entry;
} hh_hmapprop_t;
// compute descriptor for hmap entry
#define hh_hmapprop(map) ((hh_hmapprop_t) { \
    .sz_key = sizeof((map)->key), .off_key = (size_t) ((char*)&(map)->key - (char*)(map)), \
    .sz_val = sizeof((map)->val), .off_val = (size_t) ((char*)&(map)->val - (char*)(map)), \
    .sz_entry = sizeof(*(map)) })

// internal hmap components
typedef struct {
    hh_hmapprop_t prop;
    hh_hmap_opt opt;
    size_t len, cap;
    size_t stage_hash, stage_idx;
    size_t** buckets;
    size_t* hashes;
    HH__max_align_t data[];
} hh_hmapheader_t;
// macro for retrieving hmap header
#define hh_hmapheader(map) (((hh_hmapheader_t*) (map)) - 1)

// enforces that a key is passed as a pointer to the key field's type
#define HH__hmapkey(map, key_) (1 ? (key_) : &(map)->key)

// implementations of hmap macros
// HH__hmapalloc allocates an unconfigured map so hh_hmapprop never accesses a NULL map
void
HH__hmapalloc(void** map_ptr, size_t sz_entry);
hh_hmapheader_t*
HH__hmapconfig(void** map_ptr, hh_hmapprop_t prop, hh_hmap_opt opt);
void
HH__hmapstage(void** map_ptr, hh_hmapprop_t prop, const void* key);
_Bool
HH__hmapcommit(void* map);
size_t
HH__hmapget(const void* map, const void* key);
void*
HH__hmapremove(const void* map, const void* key);
void
HH__hmapfree(const void* map);

// NetBSD: getline.c,v 1.2 2014/09/16 17:23:50 christos Exp
ptrdiff_t // NO PREFIX STRIPPING
hh_getdelim(char** buf, size_t* bufsiz, int delimiter, FILE* fp);
ptrdiff_t // NO PREFIX STRIPPING
hh_getline(char** buf, size_t* bufsiz, FILE* fp);
// NetBSD: strnlen.c,v 1.2 2014/01/09 11:25:11 apb Exp
size_t
hh_strnlen(const char *s, size_t maxlen);

struct HH__profiler_t {
    const char* name;
    hh_stopwatch_t stopwatch;
    hh_profiler_t* root;
    union {
        struct {
            struct { const char* key; hh_bench_t val; size_t off; }* inner;
            char* keys;
            const hh_profiler_t* latest;
        } stats;
        hh_profiler_t* parent;
    } inner;
};

#define HH__PROFILE1(name) NULL
#define HH__PROFILE2(name, parent) & _profiler_##parent
#define HH__PROFILE(...) \
    hh_profiler_t HH__PROFILE_VARIABLE(__VA_ARGS__); \
    hh_profiler_start(&HH__PROFILE_VARIABLE(__VA_ARGS__), HH_STRINGIFY(HH__PROFILE_NAME(__VA_ARGS__)), HH_CONCATENATE(HH__PROFILE, HH_ARGS_LENGTH(__VA_ARGS__))(__VA_ARGS__))

#define HH__PROFILE_NAME1(name) name
#define HH__PROFILE_NAME2(name, ...) name
#define HH__PROFILE_NAME(...) HH_CONCATENATE(HH__PROFILE_NAME, HH_ARGS_LENGTH(__VA_ARGS__))(__VA_ARGS__)

#define HH__PROFILE_VARIABLE1(name) _profiler_##name
#define HH__PROFILE_VARIABLE2(name, ...) _profiler_##name
#define HH__PROFILE_VARIABLE(...) HH_CONCATENATE(HH__PROFILE_VARIABLE, HH_ARGS_LENGTH(__VA_ARGS__))(__VA_ARGS__)

size_t
HH__span_matches(hh_span_t* span, hh_span_opt opt);
hh_span_t
HH__span_next_opt(hh_span_t* span, hh_span_opt opt);

char*
HH__path_join_span(char* path, hh_span_t span);

#ifdef HH_IMPLEMENTATION

// implementation-exclusive includes
#include <ctype.h>
#include <errno.h>
#include <string.h>
#include <stdarg.h>
#include <stdlib.h>

// platform-dependent includes
#ifdef _WIN32
#include <io.h>
#include <windows.h>
#else
#include <unistd.h>
#include <sys/stat.h>
#endif // _WIN32

static FILE* HH_DBG_STREAM = NULL;
static FILE* HH_MSG_STREAM = NULL;
static FILE* HH_ERR_STREAM = NULL;

void
hh_log_stream_set(int level, FILE* stream) {
    if(HH_LOG_DBG & level) HH_DBG_STREAM = stream;
    if(HH_LOG_MSG & level) HH_MSG_STREAM = stream;
    if(HH_LOG_ERR & level) HH_ERR_STREAM = stream;
}

FILE*
hh_log_stream_get(int level) {
    if(HH_LOG_DBG & level) return (HH_DBG_STREAM == NULL) ? stdout : HH_DBG_STREAM;
    if(HH_LOG_MSG & level) return (HH_MSG_STREAM == NULL) ? stdout : HH_MSG_STREAM;
    if(HH_LOG_ERR & level) return (HH_ERR_STREAM == NULL) ? stderr : HH_ERR_STREAM;
    return NULL;
}

void*
HH__malloc_checked(size_t size, const char* file, int line) {
    void* ptr = malloc(size);
    if(ptr == NULL) {
        fprintf(hh_log_stream_get(HH_LOG_ERR), "ERROR [%s:%d]: "
            "Failed to allocate %llu bytes\n", 
            file, line, (unsigned long long) size);
        abort();
    }
    return ptr;
}

void*
HH__calloc_checked(size_t num, size_t size, const char* file, int line) {
    void* ptr = calloc(num, size);
    if(ptr == NULL) {
        fprintf(hh_log_stream_get(HH_LOG_ERR), "ERROR [%s:%d]: "
            "Failed to allocate %llu objects [%llu bytes]\n", 
            file, line, (unsigned long long) num, (unsigned long long) (size * num));
        abort();
    }
    return ptr;
}

void*
HH__realloc_checked(void** ptr, size_t size, const char* file, int line) {
    void* tmp = *ptr;
    void* ret = realloc(tmp, size);
    if(ret == NULL) {
        fprintf(hh_log_stream_get(HH_LOG_ERR), "ERROR [%s:%d]: "
            "Failed to allocate %llu bytes\n", 
            file, line, (unsigned long long) size);
        abort();
    }
    *ptr = ret;
    return ret;
}

void
HH__darroverflow(const char* what, const char* file, int line) {
    fprintf(hh_log_stream_get(HH_LOG_ERR), "ERROR [%s:%d]: "
        "%s capacity overflow\n", file, line, what);
    abort();
}

void 
HH__darrgrow(void** arr_ptr, size_t n, size_t elem_size) {
    HH_ASSERT_INVARIANT(arr_ptr != NULL);
    HH_ASSERT_INVARIANT(elem_size > 0);
    hh_darrheader_t* arr_hdr;
    size_t cap;
    if(*arr_ptr == NULL) {
        cap = HH_MAX(n, HH_DARR_INITIAL_CAPACITY);
        if(cap > (SIZE_MAX - sizeof(hh_darrheader_t)) / elem_size) HH__darroverflow("darr", __FILE__, __LINE__);
        arr_hdr = hh_calloc_checked(1, sizeof(hh_darrheader_t) + elem_size * cap);
        arr_hdr->len = 0;
        arr_hdr->cap = cap;
        arr_hdr->elem_size = elem_size;
        *arr_ptr = (void*) (arr_hdr + 1);
        return;
    }
    arr_hdr = hh_darrheader(*arr_ptr);
    if(n > SIZE_MAX - arr_hdr->len) HH__darroverflow("darr", __FILE__, __LINE__);
    size_t need = arr_hdr->len + n;
    if(need < arr_hdr->cap) return;
    size_t max = (SIZE_MAX - sizeof(hh_darrheader_t)) / arr_hdr->elem_size;
    cap = arr_hdr->cap;
    while(need >= cap && cap <= max / 2) cap *= 2;
    if(need >= cap || cap > max) HH__darroverflow("darr", __FILE__, __LINE__);
    void* tmp = arr_hdr;
    hh_realloc_checked(tmp, sizeof(hh_darrheader_t) + cap * arr_hdr->elem_size);
    arr_hdr = tmp;
    arr_hdr->cap = cap;
    *arr_ptr = (void*) (arr_hdr + 1);
}

size_t
HH__darraddn(void** arr_ptr, size_t n, size_t elem_size) {
    HH__darrgrow(arr_ptr, n, elem_size);
    size_t len = hh_darrlen(*arr_ptr);
    if(n > 0) {
        memset((char*) (*arr_ptr) + len * elem_size, 0, elem_size * n);
        hh_darrheader(*arr_ptr)->len = len + n;
    }
    return len;
}

char*
HH__darrputstr(void** arr_ptr, const char* str) {
    HH_ASSERT_INVARIANT(arr_ptr != NULL);
    HH_ASSERT_INVARIANT(arr_ptr[0] == NULL || (arr_ptr[0] != NULL && hh_darrheader(arr_ptr[0])->elem_size == 1));
    char* arr = arr_ptr[0];
    size_t len = (str == NULL) ? 0 : strlen(str);
    size_t off = HH__darroffset(arr, hh_darrcap(arr), str);
    // determine if the array currently ends in a null terminator (n == 0)
    size_t n = (hh_darrlen(arr) == 0 || hh_darrlast(arr) != '\0') ? 1 : 0;
    size_t idx = hh_darrlen(arr) - (n == 0);
    HH__darrgrow(arr_ptr, len + n, 1);
    arr = arr_ptr[0];
    if(off != SIZE_MAX) str = arr + off;
    if(len > 0) memmove(arr + idx, str, len);
    arr[idx + len] = '\0';
    hh_darrheader(arr)->len = idx + len + 1;
    return arr + idx;
}

char*
HH__darrputstrn(void** arr_ptr, const char* str, size_t n) {
    HH_ASSERT_INVARIANT(arr_ptr != NULL);
    HH_ASSERT_INVARIANT(arr_ptr[0] == NULL || (arr_ptr[0] != NULL && hh_darrheader(arr_ptr[0])->elem_size == 1));
    char* arr = arr_ptr[0];
    size_t len = (str == NULL) ? 0 : hh_strnlen(str, n);
    size_t off = HH__darroffset(arr, hh_darrcap(arr), str);
    size_t idx = hh_darrlen(arr);
    if(idx > 0 && arr[idx - 1] == '\0') --idx;
    HH__darrgrow(arr_ptr, len + 1, 1);
    arr = arr_ptr[0];
    if(off != SIZE_MAX) str = arr + off;
    if(len > 0) memmove(arr + idx, str, len);
    arr[idx + len] = '\0';
    hh_darrheader(arr)->len = idx + len + 1;
    return arr + idx;
}

size_t
HH__darroffset(const void* base, size_t size, const void* ptr) {
    if(base == NULL || ptr == NULL) return SIZE_MAX;
    uintptr_t addr_base = (uintptr_t) base;
    uintptr_t addr_ptr = (uintptr_t) ptr;
    if(addr_ptr < addr_base || addr_ptr - addr_base >= size) return SIZE_MAX;
    return (size_t) (addr_ptr - addr_base);
}

void
HH__darrswap(void* arr, size_t i, size_t j) {
    HH_ASSERT_INVARIANT(arr != NULL);
    HH_ASSERT_INVARIANT(hh_darrlen(arr) > 0);
    HH_ASSERT_INVARIANT(i < hh_darrlen(arr) && j < hh_darrlen(arr));
    if(i == j) return;
    size_t elem_size = hh_darrheader(arr)->elem_size;
    char* elem_i = ((char*) arr) + i * elem_size;
    char* elem_j = ((char*) arr) + j * elem_size;
    for(size_t k = 0; k < elem_size; ++k) {
        elem_i[k] = elem_i[k] ^ elem_j[k];
        elem_j[k] = elem_i[k] ^ elem_j[k];
        elem_i[k] = elem_i[k] ^ elem_j[k];
    }
}

static inline _Bool
HH__path_is_sep(char ch) {
#ifdef _WIN32
    return ch == '/' || ch == '\\';
#else
    return ch == '/';
#endif
}

static char*
HH__path_root(char drive) {
    char* path = NULL;
#ifdef _WIN32
    char root[] = { (char) toupper((unsigned char) drive), ':', '/', '\0' };
    (void) hh_darrputstr(path, root);
#else
    (void) drive;
    (void) hh_darrputstr(path, "/");
#endif
    return path;
}

#ifdef _WIN32
static char*
HH__path_cwd(const char* drive) {
    char* buf = NULL;
    DWORD size = (drive == NULL) ? GetCurrentDirectoryA(0, NULL) : GetFullPathNameA(drive, 0, NULL, NULL);
    while(size > 0) {
        hh_darrclear(buf);
        (void) hh_darradd(buf, size);
        DWORD got = (drive == NULL) ? GetCurrentDirectoryA(size, buf) : GetFullPathNameA(drive, size, buf, NULL);
        if(got == 0) break;
        if(got < size) {
            hh_darrheader(buf)->len = (size_t) got + 1;
            if(!isalpha((unsigned char) buf[0]) || buf[1] != ':') break;
            return buf;
        }
        size = got + 1;
    }
    hh_darrfree(buf);
    return NULL;
}
#else
static char*
HH__path_cwd(void) {
    char* buf = NULL;
    size_t size = 256;
    do {
        hh_darrclear(buf);
        (void) hh_darradd(buf, size);
        if(getcwd(buf, size) != NULL) break;
        if(errno != ERANGE || size > SIZE_MAX / 2) {
            hh_darrfree(buf);
            return NULL;
        }
        size *= 2;
    } while(1);
    hh_darrheader(buf)->len = strlen(buf) + 1;
    if(buf[0] != '/') hh_darrfree(buf);
    return buf;
}

static _Bool
HH__path_readlink(const char* path, char** target) {
    size_t size = 64;
    do {
        hh_darrclear(*target);
        (void) hh_darradd(*target, size);
        ssize_t got = readlink(path, *target, size);
        if(got < 0) return 0;
        if((size_t) got < size) {
            (*target)[got] = '\0';
            hh_darrheader(*target)->len = (size_t) got + 1;
            return 1;
        }
        if(size > SIZE_MAX / 2) return 0;
        size *= 2;
    } while(1);
}
#endif // _WIN32

char* 
hh_path_alloc(const char *raw) {
    if(raw == NULL || raw[0] == '\0') return NULL;
    char* path = NULL;
#ifdef _WIN32
    if(HH__path_is_sep(raw[0]) && HH__path_is_sep(raw[1])) return NULL;
    char* cwd = NULL;
    const char* rest = raw;
    if(isalpha((unsigned char) raw[0]) && raw[1] == ':') {
        rest = raw + 2;
        if(!HH__path_is_sep(raw[2])) {
            char drive[] = { raw[0], ':', '\0' };
            cwd = HH__path_cwd(drive);
            if(cwd == NULL) return NULL;
        }
        path = HH__path_root(raw[0]);
    } else {
        cwd = HH__path_cwd(NULL);
        if(cwd == NULL) return NULL;
        path = HH__path_root(cwd[0]);
        if(HH__path_is_sep(raw[0])) hh_darrfree(cwd);
    }
    if(cwd != NULL) {
        path = HH__path_append(path, cwd + 2, strlen(cwd + 2));
        hh_darrfree(cwd);
    }
    return HH__path_append(path, rest, strlen(rest));
#else
    path = HH__path_root('/');
    if(raw[0] != '/') {
        char* cwd = HH__path_cwd();
        if(cwd == NULL) {
            hh_darrfree(path);
            return NULL;
        }
        path = HH__path_append(path, cwd, strlen(cwd));
        hh_darrfree(cwd);
    }
    return HH__path_append(path, raw, strlen(raw));
#endif // _WIN32
}

#ifdef _WIN32
char*
HH__path_resolve(char* path) {
    if(path == NULL) return NULL;
    HH_ASSERT_INVARIANT(hh_darrlen(path) > HH__PATH_ROOT_LEN && hh_darrlast(path) == '\0');
    char* full = NULL;
    char* final = NULL;
    DWORD size = GetFullPathNameA(path, 0, NULL, NULL);
    while(size > 0) {
        hh_darrclear(full);
        (void) hh_darradd(full, size);
        DWORD got = GetFullPathNameA(path, size, full, NULL);
        if(got == 0) size = 0;
        else if(got < size) break;
        else size = got + 1;
    }
    if(size == 0 || !isalpha((unsigned char) full[0]) || full[1] != ':') goto failure;
    size_t len = strlen(full);
    size_t prefix = len;
    do {
        char saved = full[prefix];
        full[prefix] = '\0';
        HANDLE file = CreateFileA(full, 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
            NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
        full[prefix] = saved;
        if(file != INVALID_HANDLE_VALUE) {
            DWORD final_size = GetFinalPathNameByHandleA(file, NULL, 0, FILE_NAME_NORMALIZED | VOLUME_NAME_DOS);
            while(final_size > 0) {
                hh_darrclear(final);
                (void) hh_darradd(final, final_size);
                DWORD got = GetFinalPathNameByHandleA(file, final, final_size, FILE_NAME_NORMALIZED | VOLUME_NAME_DOS);
                if(got == 0) final_size = 0;
                else if(got < final_size) break;
                else final_size = got + 1;
            }
            CloseHandle(file);
            if(final_size == 0) goto failure;
            break;
        }
        if(prefix <= HH__PATH_ROOT_LEN) break;
        while(prefix > HH__PATH_ROOT_LEN && !HH__path_is_sep(full[prefix - 1])) --prefix;
        while(prefix > HH__PATH_ROOT_LEN && HH__path_is_sep(full[prefix - 1])) --prefix;
    } while(1);
    const char* resolved = (final == NULL) ? full : final;
    if(strncmp(resolved, "\\\\?\\", 4) == 0) resolved += 4;
    if(!isalpha((unsigned char) resolved[0]) || resolved[1] != ':') goto failure;
    hh_darrfree(path);
    path = HH__path_root(resolved[0]);
    path = HH__path_append(path, resolved + 2, (final == NULL) ? prefix - 2 : strlen(resolved + 2));
    path = HH__path_append(path, full + prefix, len - prefix);
    hh_darrfree(full);
    hh_darrfree(final);
    return path;
failure:
    hh_darrfree(full);
    hh_darrfree(final);
    hh_darrfree(path);
    return NULL;
}
#else
char*
HH__path_resolve(char* path) {
    if(path == NULL) return NULL;
    HH_ASSERT_INVARIANT(hh_darrlen(path) > HH__PATH_ROOT_LEN && hh_darrlast(path) == '\0' && path[0] == '/');
    char* rest = NULL;
    char* next_rest = NULL;
    char* target = NULL;
    (void) hh_darrputstr(rest, path + HH__PATH_ROOT_LEN);
    hh_darrheader(path)->len = HH__PATH_ROOT_LEN;
    hh_darrput(path, '\0');
    size_t links = 0;
    size_t pos = 0;
    while(rest[pos] != '\0') {
        size_t end = pos;
        while(rest[end] != '\0' && rest[end] != '/') ++end;
        size_t next = (rest[end] == '/') ? end + 1 : end;
        size_t len = end - pos;
        if(len == 0 || (len == 1 && rest[pos] == '.')) {
            pos = next;
            continue;
        }
        if(len == 2 && rest[pos] == '.' && rest[pos + 1] == '.') {
            if(!hh_path_is_root(path)) (void) hh_path_parent(path);
            pos = next;
            continue;
        }
        size_t mark = hh_darrlen(path);
        path = HH__path_append(path, rest + pos, len);
        struct stat st;
        if(lstat(path, &st) != 0 || !S_ISLNK(st.st_mode) || !HH__path_readlink(path, &target)) {
            pos = next;
            continue;
        }
        if(++links > HH__PATH_LINK_MAX) {
            hh_darrfree(path);
            break;
        }
        hh_darrheader(path)->len = (target[0] == '/') ? HH__PATH_ROOT_LEN : mark - 1;
        hh_darrput(path, '\0');
        hh_darrclear(next_rest);
        (void) hh_darrputstr(next_rest, target);
        (void) hh_darrputstr(next_rest, "/");
        (void) hh_darrputstr(next_rest, rest + next);
        char* swap = rest;
        rest = next_rest;
        next_rest = swap;
        pos = 0;
    }
    hh_darrfree(rest);
    hh_darrfree(next_rest);
    hh_darrfree(target);
    return path;
}
#endif // _WIN32

_Bool
hh_path_exists(const char* path) {
    if(path == NULL) return 0;
#ifdef _WIN32
    return _access(path, 0) == 0;
#else
    return access(path, 0) == 0;
#endif
}

_Bool
hh_path_is_file(const char* path) {
    if(path == NULL) return 0;
#ifdef _WIN32
    DWORD attr = GetFileAttributesA(path);
    return (attr != INVALID_FILE_ATTRIBUTES) && !(attr & FILE_ATTRIBUTE_DIRECTORY);
#else
    struct stat st;
    return stat(path, &st) == 0 && S_ISREG(st.st_mode);
#endif
}

_Bool 
hh_path_is_root(const char* path) {
    if(path == NULL) return 0;
#ifdef _WIN32
    if(hh_darrlen(path) != 4) return 0;
    if(path[0] < 'A' || path[0] > 'Z') return 0;
    return path[1] == ':' && path[2] == '/';
#else
    return hh_darrlen(path) == 2 && path[0] == '/';
#endif
}

char* 
HH__path_join(char* path, ...) {
    if(path == NULL) return NULL;
    va_list args;
    va_start(args, path);
    const char* sub;
    while((sub = va_arg(args, const char*)) != NULL) path = HH__path_append(path, sub, strlen(sub));
    va_end(args);
    return path;
}

char*
HH__path_append(char* path, const char* elem, size_t len) {
    HH_ASSERT_INVARIANT(path != NULL && hh_darrlen(path) > HH__PATH_ROOT_LEN && hh_darrlast(path) == '\0');
    size_t off = HH__darroffset(path, hh_darrcap(path), elem);
    (void) hh_darrgrow(path, len + 2);
    if(off != SIZE_MAX) elem = path + off;
    (void) hh_darrpop(path);
    size_t pos = 0;
    while(pos < len) {
        while(pos < len && HH__path_is_sep(elem[pos])) ++pos;
        size_t end = pos;
        while(end < len && !HH__path_is_sep(elem[end])) ++end;
        if(end > pos && !(end - pos == 1 && elem[pos] == '.')) {
            if(hh_darrlast(path) != '/') hh_darrput(path, '/');
            for(size_t i = pos; i < end; ++i) hh_darrput(path, elem[i]);
        }
        pos = end;
    }
    hh_darrput(path, '\0');
    return path;
}

const char*
hh_path_name(const char* path) {
    if(path == NULL) return NULL;
    const char *prev = path;
    for(const char *p = path; *p; ++p) if(*p == '/') prev = p + 1;
    if(prev[0] == '\0') return NULL;
    return prev;
}

char*
hh_path_parent(char* path) {
    if(path == NULL) return NULL;
    if(hh_path_is_root(path)) return NULL;
    HH_ASSERT_INVARIANT(strchr(path, '/') != NULL);
    while(hh_darrlast(path) != '/') (void) hh_darrpop(path);
    if(hh_darrlen(path) > HH__PATH_ROOT_LEN) (void) hh_darrpop(path);
    hh_darrput(path, '\0');
    return path;
}

_Bool
hh_edition_supported(hh_edition_t ed) {
#ifdef HH_EDITION
    return HH_EDITION >= ed;
#else
    (void) ed;
    return 0;
#endif // HH_EDITION
}

hh_stopwatch_t
hh_stopwatch_start(void) {
    hh_stopwatch_t stopwatch;
#ifdef _WIN32
    LARGE_INTEGER freq, start;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&start);
    stopwatch.freq = freq.QuadPart;
    stopwatch.start = start.QuadPart;
#else // _WIN32
    gettimeofday(&stopwatch.start, NULL);
#endif // not _WIN32
    return stopwatch;
}

double
hh_stopwatch_duration(hh_stopwatch_t stopwatch) {
#ifdef _WIN32
    LARGE_INTEGER end;
    QueryPerformanceCounter(&end);
    // compute and print the elapsed time in millisec
    return (double) (end.QuadPart - stopwatch.start) * 1000.0 / (double) stopwatch.freq;
#else // _WIN32
    struct timeval end;
    gettimeofday(&end, NULL);
    struct timeval dur;
    dur.tv_usec = end.tv_usec - stopwatch.start.tv_usec;
    dur.tv_sec = end.tv_sec - stopwatch.start.tv_sec;
    return (double) (dur.tv_sec * 1000) + ((double) (dur.tv_usec)) / 1000.0;
#endif // not _WIN32
}

size_t
hh_hash_djb2(const void* ptr, size_t sz) {
    size_t hash = 5381;
    for(size_t i = 0; i < sz; ++i) hash = ((hash << 5) + hash) + (size_t) ((char*) ptr)[i];
    return hash;
}

size_t
hh_hash_cstr(const void* ptr, size_t sz) {
    (void) sz;
    const char* str = *((const char**) ptr);
    if(str == NULL) return 0;
    return hh_hash_djb2(str, strlen(str));
}

int
hh_comp_cstr(const void* fst, const void* snd, size_t sz) {
    (void) sz;
    const char* str_fst = *((const char**) fst);
    const char* str_snd = *((const char**) snd);
    if(str_fst == NULL || str_snd == NULL) return (str_fst != NULL) - (str_snd != NULL);
    return strcmp(str_fst, str_snd);
}

static inline void*
HH__hmapgrow(void** map_ptr, size_t n) {
    HH_ASSERT_INVARIANT(map_ptr != NULL);
    hh_hmapheader_t* map_hdr = hh_hmapheader(map_ptr[0]);
    if(n > SIZE_MAX - map_hdr->len) HH__darroverflow("hmap", __FILE__, __LINE__);
    size_t need = map_hdr->len + n;
    if(need < map_hdr->cap) return map_hdr;
    size_t max = (SIZE_MAX - sizeof(hh_hmapheader_t)) / map_hdr->prop.sz_entry;
    size_t cap = map_hdr->cap;
    while(need >= cap && cap <= max / 2) cap *= 2;
    if(need >= cap || cap > max) HH__darroverflow("hmap", __FILE__, __LINE__);
    void* tmp = map_hdr;
    hh_realloc_checked(tmp, sizeof(hh_hmapheader_t) + cap * map_hdr->prop.sz_entry);
    map_hdr = tmp;
    map_hdr->cap = cap;
    *map_ptr = (void*) (map_hdr + 1);
    return map_hdr;
}

void
HH__hmapalloc(void** map_ptr, size_t sz_entry) {
    HH_ASSERT_INVARIANT(map_ptr != NULL);
    HH_ASSERT_INVARIANT(sz_entry > 0);
    if(map_ptr[0] != NULL) return;
    hh_hmapheader_t* map_hdr = hh_calloc_checked(1, sizeof(hh_hmapheader_t) + sz_entry * HH_DARR_INITIAL_CAPACITY);
    map_hdr->cap = HH_DARR_INITIAL_CAPACITY;
    map_ptr[0] = (void*) (map_hdr + 1);
}

hh_hmapheader_t*
HH__hmapconfig(void** map_ptr, hh_hmapprop_t prop, hh_hmap_opt opt) {
    HH_ASSERT_INVARIANT(map_ptr != NULL && map_ptr[0] != NULL);
    hh_hmapheader_t* map_hdr = hh_hmapheader(map_ptr[0]);
    HH_ASSERT(map_hdr->prop.sz_entry == 0, "hh_hmapconfig requires a NULL map");
    if(opt.reserve > map_hdr->cap) {
        if(opt.reserve > (SIZE_MAX - sizeof(hh_hmapheader_t)) / prop.sz_entry) HH__darroverflow("hmap", __FILE__, __LINE__);
        void* tmp = map_hdr;
        hh_realloc_checked(tmp, sizeof(hh_hmapheader_t) + prop.sz_entry * opt.reserve);
        map_hdr = tmp;
        map_hdr->cap = opt.reserve;
    }
    map_hdr->prop = prop;
    map_hdr->opt = opt;
    if(opt.key_f.hash == NULL) map_hdr->opt.key_f.hash = hh_hash_djb2;
    if(opt.key_f.comp == NULL) map_hdr->opt.key_f.comp = memcmp;
    map_hdr->stage_idx = SIZE_MAX;
    if(opt.bucket_count == 0) map_hdr->opt.bucket_count = HH_BUCKET_COUNT;
    map_hdr->buckets = hh_calloc_checked(map_hdr->opt.bucket_count, sizeof(size_t*));
    map_ptr[0] = (void*) (map_hdr + 1);
    return map_hdr;
}

static inline size_t*
HH__hmapbucket(const hh_hmapheader_t* map_hdr, size_t hash) {
    return map_hdr->buckets[hash % map_hdr->opt.bucket_count];
}

static inline size_t
HH__hmapfind(const void* map, const hh_hmapheader_t* map_hdr, const void* key, size_t hash) {
    size_t* bucket = HH__hmapbucket(map_hdr, hash);
    const char* other;
    for(size_t i = 0; i < hh_darrlen(bucket); ++i) {
        other = (const char*) map + bucket[i] * map_hdr->prop.sz_entry + map_hdr->prop.off_key;
        if((map_hdr->opt.key_f.comp)(key, other, map_hdr->prop.sz_key) == 0) 
            return bucket[i];
    }
    return SIZE_MAX;
}

void
HH__hmapstage(void** map_ptr, hh_hmapprop_t prop, const void* key) {
    HH_ASSERT_INVARIANT(map_ptr != NULL);
    if(hh_hmapheader(map_ptr[0])->prop.sz_entry == 0) (void) HH__hmapconfig(map_ptr, prop, (hh_hmap_opt) {0});
    hh_hmapheader_t* map_hdr = hh_hmapheader(map_ptr[0]);
    // check if element exists in the map
    map_hdr->stage_hash = (map_hdr->opt.key_f.hash)(key, map_hdr->prop.sz_key);
    map_hdr->stage_idx = HH__hmapfind(map_ptr[0], map_hdr, key, map_hdr->stage_hash);
    // the key may point into the map, so locate it before growing
    size_t key_off = HH__darroffset(map_ptr[0], map_hdr->cap * map_hdr->prop.sz_entry, key);
    // slot len holds a replaced entry, slot len + 1 holds the staged entry
    map_hdr = HH__hmapgrow(map_ptr, 2);
    if(key_off != SIZE_MAX) key = (char*) map_ptr[0] + key_off;
    char* staged = ((char*) map_ptr[0]) + map_hdr->prop.sz_entry * (map_hdr->len + 1);
    memset(staged, 0, map_hdr->prop.sz_entry);
    memcpy(staged + map_hdr->prop.off_key, key, map_hdr->prop.sz_key);
}

_Bool
HH__hmapcommit(void* map) {
    hh_hmapheader_t* map_hdr = hh_hmapheader(map);
    size_t sz_entry = map_hdr->prop.sz_entry;
    char* spare = (char*) map + sz_entry * map_hdr->len;
    char* staged = spare + sz_entry;
    if(map_hdr->stage_idx != SIZE_MAX) {
        // copy the replaced element to the end so we can return it
        char* entry_old = (char*) map + sz_entry * map_hdr->stage_idx;
        memcpy(spare, entry_old, sz_entry);
        memcpy(entry_old, staged, sz_entry);
        return 1;
    }
    memcpy(spare, staged, sz_entry);
    hh_darrput(map_hdr->buckets[map_hdr->stage_hash % map_hdr->opt.bucket_count], map_hdr->len);
    hh_darrput(map_hdr->hashes, map_hdr->stage_hash);
    ++(map_hdr->len);
    return 0;
}

size_t
HH__hmapget(const void* map, const void* key) {
    HH_ASSERT_INVARIANT(key != NULL);
    if(map == NULL) return SIZE_MAX;
    hh_hmapheader_t* map_hdr = hh_hmapheader(map);
    return HH__hmapfind(map, map_hdr, key, (map_hdr->opt.key_f.hash)(key, map_hdr->prop.sz_key));
}

void
HH__hmapfree(const void* map) {
    if(map == NULL) return;
    hh_hmapheader_t* map_hdr = hh_hmapheader(map);
    for(size_t i = 0; i < map_hdr->opt.bucket_count; ++i) {
        hh_darrfree(map_hdr->buckets[i]);
    }
    free(map_hdr->buckets);
    hh_darrfree(map_hdr->hashes);
    free(map_hdr);
}

void*
HH__hmapremove(const void* map, const void* key) {
    HH_ASSERT_INVARIANT(key != NULL);
    if(map == NULL) return NULL;
    if(hh_hmaplen(map) == 0) return NULL;
    // make sure key exists in the map
    size_t idx = HH__hmapget(map, key);
    if(idx == SIZE_MAX) return NULL;
    // perform deletion
    hh_hmapheader_t* map_hdr = hh_hmapheader(map);
    (map_hdr->len)--;
    char* fst = (char*) map + idx * map_hdr->prop.sz_entry;
    char* snd = (char*) map + map_hdr->len * map_hdr->prop.sz_entry;
    // remove the bucket entry for the deleted entry
    size_t* bucket = HH__hmapbucket(map_hdr, map_hdr->hashes[idx]);
    size_t i = 0;
    while(i < hh_darrlen(bucket) && bucket[i] != idx) ++i;
    HH_ASSERT(i < hh_darrlen(bucket));
    hh_darrswapdel(bucket, i);
    // if there are >1 elements in the map we do swap deletion
    _Bool swap = (idx < map_hdr->len);
    if(swap) {
        char* fst_end = fst + map_hdr->prop.sz_entry;
        char* snd_end = snd + map_hdr->prop.sz_entry;
        hh_memswap(fst, fst_end, snd, snd_end);
        // update the bucket entry for the moved entry
        bucket = HH__hmapbucket(map_hdr, map_hdr->hashes[map_hdr->len]);
        i = 0;
        while(i < hh_darrlen(bucket) && bucket[i] != map_hdr->len) ++i;
        HH_ASSERT(i < hh_darrlen(bucket));
        bucket[i] = idx;
    }
    hh_darrswapdel(map_hdr->hashes, idx);
    // return pointer to the removed entry
    return swap ? snd : fst;
}

char* 
hh_read_entire_file(const char* path) {
    HH_ASSERT_INVARIANT(path != NULL);
    FILE* f = fopen(path, "rb");
    char* buf = NULL;
    if(f == NULL) {
        HH_ERR("Failed to open file at path [%s].", path);
        return NULL;
    }
    if(fseek(f, 0, SEEK_END)) {
        HH_ERR("Failed to seek to end of file while reading [%s].", path);
        goto failure;
    }
    long size_temp = ftell(f);
    if(size_temp < 0) {
        HH_ERR("Failed to read file size [%s].", path);
        goto failure;
    }
    size_t size = (size_t) size_temp;
    rewind(f);
    (void) hh_darradd(buf, size + 1);
    size_t read_size = fread(buf, 1, size, f);
    if(read_size != size) {
        HH_ERR("Failed to read entire file into buffer [%s].", path);
        goto failure;
    }
    fclose(f);
    return buf;
failure:
    fclose(f);
    hh_darrfree(buf);
    return NULL;
}

const char*
hh_skip_whitespace(const char* ptr) {
    while(strchr(" \t\r\n", *ptr) && (*ptr) != '\0') ++ptr;
    return ptr;
}

_Bool
hh_has_prefix(const char* str, const char* prefix) {
    return strncmp(str, prefix, strlen(prefix)) == 0;
}

_Bool
hh_has_suffix(const char* str, const char* suffix) {
    size_t len_str = strlen(str);
    size_t len_suffix = strlen(suffix);
    return len_suffix <= len_str && !strcmp(str + len_str - len_suffix, suffix);
}

// NOTE: Great information by Raymond Chen found here:
// https://devblogs.microsoft.com/oldnewthing/20260101-00/?p=111955
void
hh_memswap(char* fst, char* fst_end, char* snd, const char* snd_end) {
    HH_ASSERT_INVARIANT(fst != NULL);
    HH_ASSERT_INVARIANT(fst_end != NULL);
    HH_ASSERT_INVARIANT(snd != NULL);
    HH_ASSERT_INVARIANT(snd_end != NULL);
    HH_ASSERT_INVARIANT(fst <= fst_end);
    HH_ASSERT_INVARIANT(fst_end <= snd);
    HH_ASSERT_INVARIANT(snd <= snd_end);
    hh_memflip(fst, fst_end);
    hh_memflip(fst_end, snd);
    hh_memflip(snd, snd_end);
    hh_memflip(fst, snd_end);
}

void 
hh_memflip(char* ptr, const char* end) {
    HH_ASSERT_INVARIANT(ptr != NULL);
    HH_ASSERT_INVARIANT(end != NULL);
    HH_ASSERT_INVARIANT(ptr <= end);
    hh_memflipn(ptr, (size_t) (end - ptr));
}

void 
hh_memflipn(char* ptr, size_t n) {
    HH_ASSERT_INVARIANT(ptr != NULL);
    if(n == 0) return;
    char temp;
    for(size_t i = 0; i < n / 2; ++i) {
        temp = ptr[i];
        ptr[i] = ptr[n - 1 - i];
        ptr[n - 1 - i] = temp;
    }
}

/*-
 * Copyright (c) 2011 The NetBSD Foundation, Inc.
 * All rights reserved.
 *
 * This code is derived from software contributed to The NetBSD Foundation
 * by Christos Zoulas.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE NETBSD FOUNDATION, INC. AND CONTRIBUTORS
 * ``AS IS'' AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
 * TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE FOUNDATION OR CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

ptrdiff_t
hh_getdelim(char** buf, size_t* bufsiz, int delimiter, FILE* fp) {
    char *ptr, *eptr;
    if(*buf == NULL || *bufsiz == 0) {
        *bufsiz = BUFSIZ;
        if((*buf = (char*) malloc(*bufsiz)) == NULL) return -1;
    }
    for(ptr = *buf, eptr = *buf + *bufsiz;;) {
        int c = fgetc(fp);
        if(c == -1) {
            if(feof(fp)) {
                ptrdiff_t diff = ptr - *buf;
                if(diff != 0) {
                    *ptr = '\0';
                    return diff;
                }
            }
            return -1;
        }
        *ptr++ = (char) c;
        if(c == delimiter) {
            *ptr = '\0';
            return ptr - *buf;
        }
        if(ptr + 2 >= eptr) {
            char *nbuf;
            size_t nbufsiz = *bufsiz * 2;
            ptrdiff_t d = ptr - *buf;
            if((nbuf = (char*) realloc(*buf, nbufsiz)) == NULL) return -1;
            *buf = nbuf;
            *bufsiz = nbufsiz;
            eptr = nbuf + nbufsiz;
            ptr = nbuf + d;
        }
    }
}

ptrdiff_t
hh_getline(char** buf, size_t* bufsiz, FILE* fp) {
    return hh_getdelim(buf, bufsiz, '\n', fp);
}

/*-
 * Copyright (c) 2009 David Schultz <das@FreeBSD.org>
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE AUTHOR OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */

size_t
hh_strnlen(const char *s, size_t maxlen) {
	size_t len;
	for(len = 0; len < maxlen; len++, s++) {
		if(!*s) break;
	}
	return (len);
}

void
hh_bench_update(hh_bench_t* bench, double entry) {
    bench->count++;
    bench->mean += (entry - bench->mean) / (double) bench->count; 
}

void 
hh_profiler_start(hh_profiler_t* profiler, const char* name, hh_profiler_t* parent) {
    HH_ASSERT_INVARIANT(name != NULL);
    HH_ASSERT_INVARIANT(strlen(name) > 0);
    profiler->name = name;
    profiler->stopwatch = hh_stopwatch_start();
    profiler->root = (parent == NULL) ? NULL : ((parent->root == NULL) ? parent : parent->root);
    if(profiler->root == NULL) {
        profiler->inner.stats.inner = NULL;
        hh_hmapconfig(profiler->inner.stats.inner, .key_f = {
                .hash = hh_hash_cstr,
                .comp = hh_comp_cstr
            });
        profiler->inner.stats.keys = NULL;
        profiler->inner.stats.latest = profiler;
    } else {
        HH_ASSERT(profiler->root->inner.stats.latest == parent, 
            "Profiler '%s' is improperly nested or an hh_profiler_end call was forgotten", name);
        profiler->root->inner.stats.latest = profiler;
        profiler->inner.parent = parent;
    }
}

static inline void
HH__profiler_full_name(const hh_profiler_t* profiler) {
    HH_ASSERT_INVARIANT(profiler != NULL);
    if(profiler->root != NULL) {
        HH__profiler_full_name(profiler->inner.parent);
        hh_darrputstr(profiler->root->inner.stats.keys, "/");
        hh_darrputstr(profiler->root->inner.stats.keys, profiler->name);
    } else {
        hh_darrputstr(profiler->inner.stats.keys, profiler->name);
    }
}

void
hh_profiler_end(hh_profiler_t* profiler) {
    HH_ASSERT_INVARIANT(profiler != NULL);
    HH_ASSERT_INVARIANT(profiler->name != NULL);
    double elapsed = hh_stopwatch_duration(profiler->stopwatch);
    if(profiler->root == NULL) {
        // dump results
        HH_DBG_BLOCK {
            HH_LOG_APPEND("Results from \"%s\" profiler...\n", profiler->name);
            HH_LOG_APPEND("  %s: %.2lfms [1 sample]\n", profiler->name, elapsed);
            hh_bench_t bench;
            for(size_t i = 0; i < hh_hmaplen(profiler->inner.stats.inner); ++i) {
                bench = profiler->inner.stats.inner[i].val;
                HH_LOG_APPEND("  %s: %.2lfms [%zu sample%s]\n", 
                    profiler->inner.stats.inner[i].key, 
                    bench.mean, bench.count, bench.count == 1 ? "" : "s");
            }
            (void) bench;
        }
        hh_hmapfree(profiler->inner.stats.inner);
        hh_darrfree(profiler->inner.stats.keys);
    } else {
        // find the root profiler
        hh_profiler_t* root = profiler->root;
        // construct the current profiler's full name
        size_t offset = hh_darrlen(root->inner.stats.keys);
        size_t cap = hh_darrcap(root->inner.stats.keys);
        // NOTE: this is done under the assumption that hh_darrputstr 
        // only strips one instance of '\0' at the end of the string
        hh_darrput(root->inner.stats.keys, '\0');
        HH__profiler_full_name(profiler);
        // keys point into the name buffer, so rebase them if it moved
        if(cap != hh_darrcap(root->inner.stats.keys)) {
            for(size_t i = 0; i < hh_hmaplen(root->inner.stats.inner); ++i) {
                root->inner.stats.inner[i].key = root->inner.stats.keys + root->inner.stats.inner[i].off;
            }
        }
        const char* key = root->inner.stats.keys + offset;
        // check if it's the first iteration
        size_t idx = hh_hmapget(root->inner.stats.inner, &key);
        if(idx == SIZE_MAX) {
            // insert the first data point for this profiler
            hh_bench_t bench = { .mean = elapsed, .count = 1 };
            hh_hmapinsert(root->inner.stats.inner, &key, bench);
            root->inner.stats.inner[hh_hmaplen(root->inner.stats.inner) - 1].off = offset;
        } else {
            // the key already exists, so remove the one we constructed
            hh_darrheader(root->inner.stats.keys)->len = offset;
            // compute incremental mean
            hh_bench_update(&root->inner.stats.inner[idx].val, elapsed);
        }
        // maintain `latest`
        root->inner.stats.latest = profiler->inner.parent;
    }
}


hh_span_t
hh_span(char* str) {
    if(str == NULL) return (hh_span_t) {0};
    return (hh_span_t) { .ptr = str, .end = str + strlen(str) };
}

size_t
HH__span_matches(hh_span_t* span, hh_span_opt opt) {
    if(span->ptr == span->end) return SIZE_MAX;
    if(opt.eol && span->ptr[0] == '\n') return 1;
    if(opt.delim == NULL) return 0;
    if(opt.delim_as_set) {
        return (span->ptr[0] != '\0' && strchr(opt.delim, span->ptr[0]) != 0);
    } else {
        size_t count;
        count = strlen(opt.delim);
        if(count > (size_t) (span->end - span->ptr)) return 0;
        return (strncmp(span->ptr, opt.delim, count) == 0) ? count : 0;
    }
}

static inline _Bool
HH__span_is_whitespace(const char* whitespace, char ch) {
    return ch != '\0' && strchr(whitespace, ch) != 0;
}

hh_span_t
HH__span_next_opt(hh_span_t* span, hh_span_opt opt) {
    const char* whitespace = opt.eol ? " \t\r" : " \t\r\n";
    hh_span_t temp = { .end = span->end };
    if(span->ptr == span->end) return temp;
    if(opt.trim) {
        while(span->ptr < span->end && HH__span_is_whitespace(whitespace, span->ptr[0])) ++(span->ptr);
    }
    size_t count;
    for(char* cur = span->ptr, *adv; cur <= span->end; ++cur) {
        temp.ptr = cur;
        count = HH__span_matches(&temp, opt);
        if(count == SIZE_MAX) {
            if(opt.trim) {
                while(cur > span->ptr && HH__span_is_whitespace(whitespace, cur[-1])) --cur;
            }
            temp.ptr = span->ptr;
            temp.end = cur;
            span->ptr = span->end;
            return temp;
        }
        if(count > 0) {
            adv = cur + count;
            if(opt.trim) {
                while(cur > span->ptr && HH__span_is_whitespace(whitespace, cur[-1])) --cur;
                while(adv < span->end && HH__span_is_whitespace(whitespace, adv[0])) ++adv;
            }
            temp.ptr = span->ptr;
            temp.end = cur;
            span->ptr = adv;
            return temp;
        }
    }
    temp.ptr = NULL;
    return temp;
}

size_t 
hh_hash_span(const void* ptr, size_t sz) {
    (void) sz;
    const hh_span_t* s = ptr;
    return hh_hash_djb2(s->ptr, hh_span_len(*s));
}

int
hh_comp_span(const void* fst, const void* snd, size_t sz) {
    (void) sz;
    const hh_span_t* span_fst = fst;
    const hh_span_t* span_snd = snd;
    size_t len_fst = hh_span_len(*span_fst);
    size_t len_snd = hh_span_len(*span_snd);
    int ret = (len_fst == 0 || len_snd == 0) ? 0 : memcmp(span_fst->ptr, span_snd->ptr, HH_MIN(len_fst, len_snd));
    if(ret != 0) return ret;
    return (len_fst > len_snd) - (len_fst < len_snd);
}

char*
HH__path_join_span(char* path, hh_span_t span) {
    if(path == NULL) return NULL;
    if(hh_span_len(span) == 0) return path;
    return HH__path_append(path, span.ptr, hh_span_len(span));
}
#endif // HH_IMPLEMENTATION
#endif // HH__
#ifndef HH__APPLY_PREFIXES
#define HH__APPLY_PREFIXES
#ifndef HH_APPLY_PREFIXES 

#define DBG HH_DBG
#define MSG HH_MSG
#define ERR HH_ERR
#define DBG_BLOCK HH_DBG_BLOCK
#define MSG_BLOCK HH_MSG_BLOCK
#define ERR_BLOCK HH_ERR_BLOCK
#define LOG_APPEND HH_LOG_APPEND
#ifndef MAX
#define MAX HH_MAX
#endif // not MAX
#ifndef MIN
#define MIN HH_MIN
#endif // not MIN
#define ARR_LEN HH_ARR_LEN
#define UNUSED HH_UNUSED
#define FALLTHROUGH HH_FALLTHROUGH
#define CONCATENATE HH_CONCATENATE
#define STRINGIFY HH_STRINGIFY
#define STRINGIFY_BOOL HH_STRINGIFY_BOOL
#define ASSERT HH_ASSERT
#define ASSERT_INVARIANT HH_ASSERT_INVARIANT
#define UNREACHABLE HH_UNREACHABLE
#define malloc_checked hh_malloc_checked
#define calloc_checked hh_calloc_checked
#define realloc_checked hh_realloc_checked
#define fp_wrap_t hh_fp_wrap_t
#define fp_wrap hh_fp_wrap
#define fp_unwrap hh_fp_unwrap
#define ARGS_LENGTH HH_ARGS_LENGTH
#define darrclear hh_darrclear
#define darrfree hh_darrfree
#define darrlast hh_darrlast
#define darrput hh_darrput
#define darrpop hh_darrpop
#define darradd hh_darradd
#define darrlen hh_darrlen
#define darrcap hh_darrcap
#define darrswap hh_darrswap
#define darrswapdel hh_darrswapdel
#define darrputstr hh_darrputstr
#define darrputstrn hh_darrputstrn
#define path_alloc hh_path_alloc
#define path_exists hh_path_exists
#define path_is_file hh_path_is_file
#define path_is_root hh_path_is_root
#define path_join hh_path_join
#define path_resolve hh_path_resolve
#define path_name hh_path_name
#define path_parent hh_path_parent
#define path_free hh_path_free
#define EDITION_89 HH_EDITION_89
#define EDITION_90 HH_EDITION_90
#define EDITION_94 HH_EDITION_94
#define EDITION_99 HH_EDITION_99
#define EDITION_11 HH_EDITION_11
#define EDITION_17 HH_EDITION_17
#define EDITION_23 HH_EDITION_23
#define edition_t hh_edition_t
#define edition_supported hh_edition_supported
#define EDITION_SUPPORTED HH_EDITION_SUPPORTED
#define stopwatch_t hh_stopwatch_t
#define stopwatch_start hh_stopwatch_start
#define stopwatch_duration hh_stopwatch_duration
#define hash_f hh_hash_f
#define comp_f hh_comp_f
#define hash_djb2 hh_hash_djb2
#define hash_cstr hh_hash_cstr
#define comp_cstr hh_comp_cstr
#define hmap_opt hh_hmap_opt
#define hmapconfig hh_hmapconfig
#define hmaplen hh_hmaplen
#define hmapinsert hh_hmapinsert
#define hmapget hh_hmapget
#define hmapfree hh_hmapfree
#define hmapremove hh_hmapremove
#define read_entire_file hh_read_entire_file
#define skip_whitespace hh_skip_whitespace
#define has_prefix hh_has_prefix
#define has_suffix hh_has_suffix
#define memswap hh_memswap
#define memflip hh_memflip
#define memflipn hh_memflipn

#define bench_t hh_bench_t
#define bench_update hh_bench_update
#define profiler_t hh_profiler_t
#define profiler_start hh_profiler_start
#define profiler_end hh_profiler_end
#define PROFILE HH_PROFILE
#define PROFILE_END HH_PROFILE_END

#define span_t hh_span_t
#define span_opt hh_span_opt
#define span_len hh_span_len
#define span_fmt hh_span_fmt
#define span_fmt_args hh_span_fmt_args
#define span hh_span
#define span_next hh_span_next
#define hash_span hh_hash_span
#define comp_span hh_comp_span
#define path_join_span hh_path_join_span
#endif // HH_APPLY_PREFIXES
#endif // not HH__APPLY_PREFIXES
