#ifndef HH_SPAN__
#define HH_SPAN__

#include "core.h"

// SECTION(HEADER)
// hh_span is a string-view interface
// intended for parsing
typedef struct {
    char* ptr;
    char* end;
} hh_span;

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

// TODO: consider implementing a const version of hh_span
// creates a stack-allocated span from a null-terminated cstr
// the span does NOT contain the null-terminator
hh_span
hh_span_from(char* str);

// grabs the next token from the span
#define hh_span_next(span, ...) HH__span_next_opt((span), (hh_span_opt) { __VA_ARGS__ })

// for use in hh_hmap's .fn.hash and .fn.comp
size_t
hh_span_hash(const void* ptr, size_t sz);
int
hh_span_comp(const void* fst, const void* snd, size_t sz);

// appends a span to a path, consuming it like hh_path_join
// return: the joined path, or NULL if path is NULL or span.ptr is NULL (the path is freed)
// an empty span leaves the path unchanged
HH_NODISCARD char*
hh_path_join_span(char* path, hh_span span);
// SECTION(HEADER, END)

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

// SECTION(HEADER_PRIVATE)
size_t
HH__span_matches(hh_span* span, hh_span_opt opt);
hh_span
HH__span_next_opt(hh_span* span, hh_span_opt opt);
// SECTION(HEADER_PRIVATE, END)

#ifdef HH_IMPLEMENTATION
// SECTION(IMPLEMENTATION)
hh_span
hh_span_from(char* str) {
    if(str == NULL) return (hh_span) {0};
    return (hh_span) { .ptr = str, .end = str + strlen(str) };
}

size_t
HH__span_matches(hh_span* span, hh_span_opt opt) {
    if(span->ptr == span->end) return SIZE_MAX;
    if(opt.eol && span->ptr[0] == '\n') return 1;
    if(opt.delim == NULL) return 0;
    if(opt.delim_as_set) {
        return (span->ptr[0] != '\0' && strchr(opt.delim, span->ptr[0]) != NULL);
    } else {
        size_t count;
        count = strlen(opt.delim);
        if(count > (size_t) (span->end - span->ptr)) return 0;
        return (strncmp(span->ptr, opt.delim, count) == 0) ? count : 0;
    }
}

static inline _Bool
HH__span_is_whitespace(const char* whitespace, char ch) {
    return ch != '\0' && strchr(whitespace, ch) != NULL;
}

hh_span
HH__span_next_opt(hh_span* span, hh_span_opt opt) {
    const char* whitespace = opt.eol ? " \t\r" : " \t\r\n";
    hh_span temp = { .end = span->end };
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
hh_span_hash(const void* ptr, size_t sz) {
    (void) sz;
    const hh_span* s = ptr;
    return hh_hash_djb2(s->ptr, hh_span_len(*s));
}

int
hh_span_comp(const void* fst, const void* snd, size_t sz) {
    (void) sz;
    const hh_span* span_fst = fst;
    const hh_span* span_snd = snd;
    size_t len_fst = hh_span_len(*span_fst);
    size_t len_snd = hh_span_len(*span_snd);
    int ret = (len_fst == 0 || len_snd == 0) ? 0 : memcmp(span_fst->ptr, span_snd->ptr, HH_MIN(len_fst, len_snd));
    if(ret != 0) return ret;
    return (len_fst > len_snd) - (len_fst < len_snd);
}

char*
hh_path_join_span(char* path, hh_span span) {
    if(path == NULL) return NULL;
    if(span.ptr == NULL) {
        hh_darrfree(path);
        return NULL;
    }
    if(hh_span_len(span) == 0) return path;
    return HH__path_append(path, span.ptr, hh_span_len(span));
}
// SECTION(IMPLEMENTATION, END)
#endif // HH_IMPLEMENTATION
#endif // HH_SPAN__

#ifndef HH__APPLY_PREFIXES
#define HH__APPLY_PREFIXES
#ifndef HH_APPLY_PREFIXES
// SECTION(PREFIX)
#define span hh_span
#define span_opt hh_span_opt
#define span_len hh_span_len
#define span_fmt hh_span_fmt
#define span_fmt_args hh_span_fmt_args
#define span_from hh_span_from
#define span_next hh_span_next
#define span_hash hh_span_hash
#define span_comp hh_span_comp
#define path_join_span hh_path_join_span
// SECTION(PREFIX, END)
#endif // not HH_APPLY_PREFIXES
#endif // not HH__APPLY_PREFIXES
