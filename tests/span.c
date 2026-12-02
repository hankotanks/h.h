#define HH_IMPLEMENTATION
#include "h.h"

#include <stdlib.h>

static char*
heap_buf(const char* str, size_t len) {
    char* ret = malloc(len);
    ASSERT(ret != NULL);
    memcpy(ret, str, len);
    return ret;
}

static void
expect_tokens(span it, span_opt opt, const char** expect, size_t n) {
    (void) expect;
    span tok;
    (void) tok;
    for(size_t i = 0; i < n; ++i) {
        tok = HH__span_next_opt(&it, opt);
        ASSERT(tok.ptr != NULL && span_len(tok) == strlen(expect[i]) && strncmp(tok.ptr, expect[i], span_len(tok)) == 0,
            "hh_span_next token %zu: got \"" span_fmt "\", expected \"%s\"", i, span_fmt_args(tok), expect[i]);
    }
    tok = HH__span_next_opt(&it, opt);
    ASSERT(tok.ptr == NULL, "hh_span_next produced extra token \"" span_fmt "\"", span_fmt_args(tok));
}

static void
test_trim(void) {
    char* buf = heap_buf("   \t  ", 6);
    span it = { buf, buf + 6 };
    span tok = span_next(&it, .delim = ",", .trim = 1);
    (void) tok;
    ASSERT(span_len(tok) == 0 && it.ptr == it.end, "hh_span_next failed on all-whitespace span");
    free(buf);
    char ws[] = "    ";
    it = span_from(ws);
    tok = span_next(&it, .delim = ",", .trim = 1);
    ASSERT(span_len(tok) == 0 && it.ptr == it.end, "hh_span_next failed on all-whitespace cstr");
    buf = heap_buf(",b", 2);
    const char* expect_empty[] = { "", "b" };
    expect_tokens((span) { buf, buf + 2 }, (span_opt) { .delim = ",", .trim = 1 }, expect_empty, 2);
    free(buf);
    char text[] = " a , b ,c  ";
    const char* expect[] = { "a", "b", "c" };
    expect_tokens(span_from(text), (span_opt) { .delim = ",", .trim = 1 }, expect, 3);
}

static void
test_delim(void) {
    char* buf = heap_buf("a;b,c", 5);
    const char* expect_set[] = { "a", "b", "c" };
    expect_tokens((span) { buf, buf + 5 }, (span_opt) { .delim = ",;", .delim_as_set = 1 }, expect_set, 3);
    free(buf);
    buf = heap_buf("a::b:", 5);
    const char* expect_seq[] = { "a", "b:" };
    expect_tokens((span) { buf, buf + 5 }, (span_opt) { .delim = "::" }, expect_seq, 2);
    free(buf);
    buf = heap_buf("a b\nc", 5);
    const char* expect_eol[] = { "a", "b", "c" };
    expect_tokens((span) { buf, buf + 5 }, (span_opt) { .delim = " ", .eol = 1 }, expect_eol, 3);
    free(buf);
    char nul[] = { 'a', '\0', 'b' };
    span it = { nul, nul + 3 };
    span tok = span_next(&it, .delim = ",", .delim_as_set = 1);
    (void) tok;
    ASSERT(span_len(tok) == 3, "hh_span_next treated embedded NUL as delimiter");
}

static void
test_comp(void) {
    span empty = { 0 };
    (void) empty;
    char text[] = "abc";
    span abc = span_from(text);
    (void) abc;
    span ab = { text, text + 2 };
    (void) ab;
    ASSERT(span_comp(&empty, &empty, 0) == 0);
    ASSERT(span_comp(&empty, &abc, 0) < 0);
    ASSERT(span_comp(&abc, &empty, 0) > 0);
    ASSERT(span_comp(&ab, &abc, 0) < 0);
    ASSERT(span_comp(&abc, &abc, 0) == 0);
    ASSERT(span_hash(&empty, 0) == hash_djb2(NULL, 0));
}

static void
test_path_join_span(void) {
    char* path = path_alloc("/");
    ASSERT(path != NULL && path_is_root(path), "hh_path_alloc failed on root");
    size_t drive = darrlen(path) - 2;
    (void) drive;
    char seg[] = "/usr/";
    path = path_join_span(path, span_from(seg));
    ASSERT(strcmp(path + drive, "/usr") == 0 && strlen(path) + 1 == darrlen(path),
        "hh_path_join_span failed: path = \"%s\", len = %zu", path, darrlen(path));
    char lib[] = "lib";
    path = path_join_span(path, span_from(lib));
    ASSERT(strcmp(path + drive, "/usr/lib") == 0 && strlen(path) + 1 == darrlen(path),
        "hh_path_join_span failed: path = \"%s\", len = %zu", path, darrlen(path));
    char empty[] = "";
    path = path_join_span(path, span_from(empty));
    ASSERT(strcmp(path + drive, "/usr/lib") == 0 && strlen(path) + 1 == darrlen(path),
        "hh_path_join_span changed path on empty span: path = \"%s\"", path);
    path = path_join_span(path, (span) { 0 });
    ASSERT(path == NULL, "hh_path_join_span returned non-NULL for a NULL span");
    path = path_join_span(path, span_from(lib));
    ASSERT(path == NULL, "hh_path_join_span returned non-NULL for NULL path");
}

int
main(void) {
    test_trim();
    test_delim();
    test_comp();
    test_path_join_span();
    return 0;
}
