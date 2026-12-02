#define HH_IMPLEMENTATION
#include "h.h"

static void
expect_path(char* path, const char* expected, const char* what) {
    (void) path;
    (void) what;
    if(expected == NULL) {
        ASSERT(path == NULL, "%s: expected NULL, got \"%s\"", what, path);
        return;
    }
    ASSERT(path != NULL && strcmp(path, expected) == 0 && strlen(path) + 1 == darrlen(path),
        "%s: expected \"%s\", got \"%s\"", what, expected, path ? path : "(null)");
}

#ifndef _WIN32
static char base[4096];
static char base_parent[4096];

static void
expect_alloc(const char* raw, const char* rel, const char* what) {
    char expected[8192];
    if(rel != NULL) snprintf(expected, sizeof(expected), "%s%s%s", base, (rel[0] == '\0') ? "" : "/", rel);
    char* path = path_alloc(raw);
    expect_path(path, (rel == NULL) ? NULL : expected, what);
    path_free(path);
}

static void
expect_resolve(const char* raw, const char* rel, const char* what) {
    char expected[8192];
    if(rel != NULL) snprintf(expected, sizeof(expected), "%s%s%s", base, (rel[0] == '\0') ? "" : "/", rel);
    char* path = path_alloc(raw);
    path = path_resolve(path);
    expect_path(path, (rel == NULL) ? NULL : expected, what);
    if(path != NULL) {
        char* again = path_alloc(path);
        again = path_resolve(again);
        expect_path(again, expected, "hh_path_resolve is not idempotent");
        path_free(again);
    }
    path_free(path);
}

static void
make_file(const char* name) {
    FILE* file = fopen(name, "w");
    ASSERT(file != NULL, "failed to create test file \"%s\"", name);
    if(file != NULL) fclose(file);
}

static void
make_link(const char* target, const char* name) {
    int rc = symlink(target, name);
    (void) rc;
    ASSERT(rc == 0, "failed to create test link \"%s\"", name);
}

static void
setup_tree(char* tmp) {
    char* dir = mkdtemp(tmp);
    char* real = (dir == NULL) ? NULL : realpath(tmp, base);
    (void) real;
    ASSERT(real != NULL, "mkdtemp or realpath failed on test directory");
    strcpy(base_parent, base);
    *strrchr(base_parent, '/') = '\0';
    int rc = chdir(base);
    (void) rc;
    ASSERT(rc == 0, "chdir into test directory failed");
    const char* dirs[] = { "dir", "dir/sub", "sp ace", "locked" };
    for(size_t i = 0; i < ARR_LEN(dirs); ++i) {
        rc = mkdir(dirs[i], 0755);
        ASSERT(rc == 0, "mkdir \"%s\" failed", dirs[i]);
    }
    make_file("file");
    make_file("b\\s");
    make_file("new\nline");
    make_file("locked/inner");
    rc = mkfifo("fifo", 0644);
    ASSERT(rc == 0, "mkfifo failed");
    char abs_target[8192];
    snprintf(abs_target, sizeof(abs_target), "%s/dir", base);
    make_link("dir/sub", "link_rel");
    make_link(abs_target, "link_abs");
    make_link("link_rel", "link_chain");
    make_link("../", "link_up");
    make_link("file", "link_file");
    make_link("missing/x", "dangling");
    make_link("loop", "loop");
    make_link("loop_b", "loop_a");
    make_link("loop_a", "loop_b");
    make_link("../link_abs", "dir/back");
}

static void
teardown_tree(const char* cwd) {
    const char* links[] = { "dir/back", "loop_b", "loop_a", "loop", "dangling", "link_file", "link_up", "link_chain", "link_abs", "link_rel" };
    const char* files[] = { "fifo", "locked/inner", "new\nline", "b\\s", "file" };
    const char* dirs[] = { "locked", "sp ace", "dir/sub", "dir" };
    (void) chmod("locked", 0755);
    for(size_t i = 0; i < ARR_LEN(links); ++i) (void) unlink(links[i]);
    for(size_t i = 0; i < ARR_LEN(files); ++i) (void) unlink(files[i]);
    for(size_t i = 0; i < ARR_LEN(dirs); ++i) (void) rmdir(dirs[i]);
    int rc = chdir(cwd);
    if(rc == 0) rc = rmdir(base);
    (void) rc;
    ASSERT(rc == 0, "failed to clean up test directory");
}

static void
test_lexical(void) {
    expect_alloc("dir/sub", "dir/sub", "relative alloc");
    expect_alloc(".//dir/./sub/", "dir/sub", "alloc did not normalize separators and dots");
    expect_alloc("link_rel/..", "link_rel/..", "alloc did not keep \"..\" verbatim");
    expect_alloc("link_rel", "link_rel", "alloc followed a symbolic link");
    expect_alloc("b\\s", "b\\s", "alloc rewrote a backslash on POSIX");
    expect_alloc("new\nline", "new\nline", "alloc truncated at a newline");
    expect_alloc("sp ace/it's", "sp ace/it's", "alloc mishandled special characters");
    expect_alloc("...", "...", "alloc treated \"...\" as a dot component");
    expect_alloc("", NULL, "alloc accepted an empty path");
    expect_path(path_alloc(NULL), NULL, "alloc accepted NULL");
    char* root = path_alloc("//");
    expect_path(root, "/", "alloc of \"//\"");
    path_free(root);
    char* path = path_alloc(base);
    path = path_join(path, "/x//y/./", "..", "z");
    char expected[8192];
    snprintf(expected, sizeof(expected), "%s/x/y/../z", base);
    expect_path(path, expected, "join did not normalize lexically");
    ASSERT(strcmp(path_name(path), "z") == 0, "hh_path_name failed after join");
    path_free(path);
    path = path_alloc("/a/..");
    ASSERT(path != NULL && !path_is_root(path) && strcmp(path_name(path), "..") == 0, "lexical \"..\" was collapsed");
    path = path_parent(path);
    expect_path(path, "/a", "hh_path_parent on a trailing \"..\"");
    path_free(path);
}

static void
test_resolve(void) {
    expect_resolve("dir/sub", "dir/sub", "resolve of a plain directory");
    expect_resolve("link_rel", "dir/sub", "resolve of a relative link");
    expect_resolve("link_abs", "dir", "resolve of an absolute link");
    expect_resolve("link_chain", "dir/sub", "resolve of a link chain");
    expect_resolve("link_rel/..", "dir", "\"..\" after a link must use the target's parent");
    expect_resolve("link_abs/../file", "file", "resolve through an absolute link and \"..\"");
    expect_resolve("dir/back", "dir", "resolve of a nested relative link to an absolute link");
    expect_resolve("link_file", "file", "resolve of a link to a file");
    expect_resolve("dangling", "missing/x", "resolve of a dangling link");
    expect_resolve("dangling/../y", "missing/y", "resolve beyond a dangling link");
    expect_resolve("missing/a/../b", "missing/b", "resolve of missing components");
    expect_resolve("file/x/..", "file", "resolve through a regular file");
    expect_resolve(".//dir/./sub/", "dir/sub", "resolve of redundant separators");
    expect_resolve("b\\s", "b\\s", "resolve of a backslash name");
    expect_resolve("new\nline", "new\nline", "resolve of a newline name");
    expect_resolve("loop", NULL, "resolve of a self loop");
    expect_resolve("loop_a/x", NULL, "resolve of a two link loop");
    char* path = path_alloc("link_up");
    path = path_resolve(path);
    expect_path(path, base_parent, "resolve of a link to \"../\"");
    path_free(path);
    path = path_alloc("/../..");
    path = path_resolve(path);
    expect_path(path, "/", "resolve above the root");
    ASSERT(path_is_root(path), "resolved root is not root");
    path_free(path);
    char* none = NULL;
    none = path_resolve(none);
    ASSERT(none == NULL, "hh_path_resolve on NULL");
    path = path_alloc(base);
    path = path_join(path, "link_rel");
    path = path_resolve(path);
    path = path_join(path, "..", "..", "link_file");
    path = path_resolve(path);
    char expected[8192];
    snprintf(expected, sizeof(expected), "%s/file", base);
    expect_path(path, expected, "join then resolve");
    path_free(path);
    path = path_resolve(path_join(path_alloc("dir"), "sub", "..", "sub"));
    snprintf(expected, sizeof(expected), "%s/dir/sub", base);
    expect_path(path, expected, "chained alloc, join and resolve");
    path_free(path);
    path = path_join(path_alloc("dir"), "a", NULL, "b");
    expect_path(path, NULL, "join with a NULL element");
    path = path_resolve(path_join(path_alloc(NULL), "x"));
    expect_path(path, NULL, "chain from a NULL alloc");
    path = path_resolve(path_join(path_alloc("loop"), "x"));
    expect_path(path, NULL, "chain through a link loop");
    path = path_parent(path_parent(path_alloc("/a")));
    expect_path(path, NULL, "chained parents past the root");
}

static void
expect_kind(const char* raw, _Bool exists, _Bool is_file) {
    (void) exists;
    (void) is_file;
    char* path = path_alloc(raw);
    ASSERT(path_exists(path) == exists && path_is_file(path) == is_file,
        "\"%s\": exists = %d, is_file = %d, expected %d, %d", raw, path_exists(path), path_is_file(path), exists, is_file);
    path = path_resolve(path);
    ASSERT(path_exists(path) == exists && path_is_file(path) == is_file,
        "resolved \"%s\": exists = %d, is_file = %d, expected %d, %d", raw, path_exists(path), path_is_file(path), exists, is_file);
    path_free(path);
}

static void
test_helpers(void) {
    expect_kind("file", 1, 1);
    expect_kind("dir", 1, 0);
    expect_kind("fifo", 1, 0);
    expect_kind("link_file", 1, 1);
    expect_kind("link_abs", 1, 0);
    expect_kind("link_rel/..", 1, 0);
    expect_kind("dangling", 0, 0);
    expect_kind("missing", 0, 0);
    expect_kind("file/x", 0, 0);
    expect_kind("sp ace", 1, 0);
    expect_kind("b\\s", 1, 1);
    expect_kind("new\nline", 1, 1);
    char* loop = path_alloc("loop");
    ASSERT(!path_exists(loop) && !path_is_file(loop), "a symbolic link loop exists");
    path_free(loop);
    ASSERT(!path_exists(NULL) && !path_is_file(NULL) && !path_is_root(NULL), "NULL path exists");
    ASSERT(path_name(NULL) == NULL && path_parent(NULL) == NULL, "NULL path has a name or parent");
    char* none = NULL;
    path_free(none);
    if(geteuid() != 0) {
        int rc = chmod("locked", 0);
        (void) rc;
        ASSERT(rc == 0, "chmod failed");
        expect_kind("locked/inner", 0, 0);
        rc = chmod("locked", 0755);
        ASSERT(rc == 0, "chmod failed");
    }
    expect_kind("locked/inner", 1, 1);
    char* root = path_alloc("/");
    ASSERT(path_is_root(root) && path_name(root) == NULL, "root helpers failed");
    ASSERT(path_exists(root) && !path_is_file(root), "root is not an existing directory");
    root = path_join(root, "a.b.c");
    ASSERT(!path_is_root(root) && strcmp(path_name(root), "a.b.c") == 0, "name with dots failed");
    root = path_parent(root);
    ASSERT(root != NULL && path_is_root(root) && strcmp(root, "/") == 0 && darrlen(root) == 2, "parent of a single component");
    root = path_parent(root);
    ASSERT(root == NULL, "parent of the root did not return NULL");
    char* deep = path_alloc(base);
    deep = path_join(deep, "a", "b", "c", "d");
    size_t steps = 0;
    while((deep = path_parent(deep)) != NULL) {
        ASSERT(strlen(deep) + 1 == darrlen(deep), "hh_path_parent broke parity: \"%s\"", deep);
        ++steps;
    }
    ASSERT(steps > 4, "walk to root failed after %zu steps", steps);
}
#else
static void
test_windows(void) {
    char* path = path_alloc("C:\\foo\\bar");
    expect_path(path, "C:/foo/bar", "drive path");
    path_free(path);
    path = path_alloc("c:/foo//./bar/");
    expect_path(path, "C:/foo/bar", "lowercase drive with redundant separators");
    path_free(path);
    path = path_alloc("C:\\a\\..\\b");
    expect_path(path, "C:/a/../b", "\"..\" kept verbatim");
    path = path_resolve(path);
    expect_path(path, "C:/b", "resolve collapsed \"..\"");
    path_free(path);
    const char* rejected[] = { "\\\\server\\share\\x", "//server/share", "\\\\?\\C:\\x", "\\\\.\\COM1", "" };
    for(size_t i = 0; i < ARR_LEN(rejected); ++i) {
        path = path_alloc(rejected[i]);
        expect_path(path, NULL, "UNC or device path accepted");
    }
    char* cwd = path_alloc(".");
    ASSERT(cwd != NULL && cwd[1] == ':' && cwd[2] == '/', "cwd is not a drive path: \"%s\"", cwd ? cwd : "(null)");
    char* rel = path_alloc("rel\\x");
    char* expected = path_alloc(cwd);
    expected = path_join(expected, "rel", "x");
    expect_path(rel, expected, "relative path");
    path_free(rel);
    path_free(expected);
    char rooted[] = { cwd[0], ':', '/', 'f', 'o', 'o', '\0' };
    path = path_alloc("\\foo");
    expect_path(path, rooted, "rooted path on the current drive");
    path_free(path);
    char drive_rel[] = { cwd[0], ':', 'x', '\0' };
    path = path_alloc(drive_rel);
    expected = path_alloc(cwd);
    expected = path_join(expected, "x");
    expect_path(path, expected, "drive relative path");
    path_free(path);
    path_free(expected);
    path_free(cwd);
    path = path_alloc("C:/");
    ASSERT(path_is_root(path) && path_name(path) == NULL, "drive root helpers");
    ASSERT(path_exists(path) && !path_is_file(path), "drive root is not an existing directory");
    path = path_join(path, "a");
    path = path_parent(path);
    ASSERT(path != NULL && strcmp(path, "C:/") == 0, "parent did not stop at the drive root");
    path = path_parent(path);
    ASSERT(path == NULL, "parent of a drive root did not return NULL");
    char tmp[MAX_PATH + 1];
    DWORD got = GetTempPathA(sizeof(tmp), tmp);
    (void) got;
    ASSERT(got > 0 && got < sizeof(tmp), "GetTempPathA failed");
    char* dir = path_alloc(tmp);
    dir = path_join(dir, "hh_path_test");
    (void) CreateDirectoryA(dir, NULL);
    char* file = path_alloc(dir);
    file = path_join(file, "file");
    FILE* handle = fopen(file, "w");
    if(handle != NULL) fclose(handle);
    ASSERT(path_exists(dir) && !path_is_file(dir), "temp directory helpers");
    ASSERT(path_exists(file) && path_is_file(file), "temp file helpers");
    char* resolved = path_alloc(dir);
    resolved = path_resolve(resolved);
    ASSERT(resolved != NULL && path_exists(resolved) && strcmp(path_name(resolved), "hh_path_test") == 0,
        "resolve of an existing directory: \"%s\"", resolved ? resolved : "(null)");
    resolved = path_join(resolved, "missing", "..", "tail");
    resolved = path_resolve(resolved);
    ASSERT(resolved != NULL && strcmp(path_name(resolved), "tail") == 0 && !path_exists(resolved), "resolve of a missing tail");
    path_free(resolved);
    char* link = path_alloc(dir);
    link = path_join(link, "link");
    if(CreateSymbolicLinkA(link, file, 0) && GetFileAttributesA(link) != INVALID_FILE_ATTRIBUTES) {
        char* target = path_alloc(link);
        target = path_resolve(target);
        char* expect_target = path_alloc(file);
        expect_target = path_resolve(expect_target);
        expect_path(target, expect_target, "resolve of a symbolic link");
        path_free(target);
        path_free(expect_target);
        DeleteFileA(link);
    } else {
        DBG("symbolic links unavailable (error %lu), skipping symbolic link checks", (unsigned long) GetLastError());
    }
    char* missing = path_alloc(dir);
    missing = path_join(missing, "missing");
    ASSERT(!path_exists(missing) && !path_is_file(missing), "missing path exists");
    path_free(missing);
    DeleteFileA(file);
    RemoveDirectoryA(dir);
    path_free(link);
    path_free(file);
    path_free(dir);
}
#endif // _WIN32

#ifndef _WIN32
static void
test_join(void) {
    char* path = path_alloc("/");
    ASSERT(path != NULL && path_is_root(path), "hh_path_alloc failed on root");
    path = path_join(path, "usr");
    ASSERT(strcmp(path, "/usr") == 0 && strlen(path) + 1 == darrlen(path),
        "hh_path_join onto root failed: path = \"%s\", len = %zu", path, darrlen(path));
    path = path_join(path, "/lib/", "x", "");
    ASSERT(strcmp(path, "/usr/lib/x") == 0 && strlen(path) + 1 == darrlen(path),
        "hh_path_join with slashes failed: path = \"%s\", len = %zu", path, darrlen(path));
    path = path_join(path, "y/");
    ASSERT(strcmp(path, "/usr/lib/x/y") == 0 && strlen(path) + 1 == darrlen(path),
        "hh_path_join with trailing slash failed: path = \"%s\", len = %zu", path, darrlen(path));
    ASSERT(strcmp(path_name(path), "y") == 0, "hh_path_name failed after join");
    path = path_parent(path);
    ASSERT(strcmp(path, "/usr/lib/x") == 0 && strlen(path) + 1 == darrlen(path),
        "hh_path_parent after join failed: path = \"%s\", len = %zu", path, darrlen(path));
    path_free(path);
    char* none = NULL;
    none = path_join(none, "a");
    ASSERT(none == NULL, "hh_path_join returned non-NULL for NULL path");
}

static void
test_aliasing(void) {
    char* path = path_alloc("/tmp/abcdefgh");
    ASSERT(path != NULL, "hh_path_alloc failed");
    char expected[256] = "/tmp/abcdefgh";
    for(int i = 0; i < 12; ++i) {
        strcat(expected, "/abcdefgh");
        path = path_join(path, path_name(path));
        ASSERT(strcmp(path, expected) == 0 && strlen(path) + 1 == darrlen(path),
            "hh_path_join with self-aliased element failed: path = \"%s\"", path);
    }
    span self = { .ptr = path + 1, .end = path + 4 };
    path = path_join_span(path, self);
    strcat(expected, "/tmp");
    ASSERT(strcmp(path, expected) == 0 && strlen(path) + 1 == darrlen(path),
        "hh_path_join_span with self-aliased span failed: path = \"%s\"", path);
    path_free(path);
    char* root = path_alloc("/");
    root = path_join(root, "a");
    root = path_parent(root);
    ASSERT(root != NULL && strcmp(root, "/") == 0 && darrlen(root) == 2, "hh_path_parent failed to reach root");
    root = path_parent(root);
    ASSERT(root == NULL, "hh_path_parent did not consume a root path");
}

static void
test_alloc_quoting(void) {
    char* path = path_alloc("/nonexistent dir/it's here/");
    ASSERT(path != NULL && strcmp(path, "/nonexistent dir/it's here") == 0 && strlen(path) + 1 == darrlen(path),
        "hh_path_alloc mishandled special characters: path = \"%s\"", path ? path : "(null)");
    path_free(path);
}
#endif // not _WIN32

int
main(void) {
#ifndef _WIN32
    test_join();
    test_alloc_quoting();
    test_aliasing();
    char cwd[4096];
    char* got_cwd = getcwd(cwd, sizeof(cwd));
    (void) got_cwd;
    ASSERT(got_cwd != NULL, "getcwd failed");
    char tmp[] = "/tmp/hh_path_XXXXXX";
    setup_tree(tmp);
    test_lexical();
    test_resolve();
    test_helpers();
    teardown_tree(cwd);
#else
    test_windows();
#endif // _WIN32
    // create a new path
    char* path_root = path_alloc(PROJECT_ROOT);
    DBG("Created path_root: "
        "path = \"%s\", len = %zu, cap = %zu", path_root, darrlen(path_root), darrcap(path_root));
    // check joining
    const char* name_header = "h.h";
    char* path_header = path_alloc(path_root);
    path_header = path_join(path_header, name_header);
    ASSERT(path_header != NULL, "hh_path_join returned NULL");
    ASSERT(strlen(path_header) + 1 == darrlen(path_header),
        "hh_path_join broke parity between hh_darrlen and strlen: "
        "path = %s, len = %zu", path_header, darrlen(path_header));
    ASSERT(strcmp(path_name(path_header), name_header) == 0, 
        "hh_path_name returned incorrect filename: "
        "path = %s, len = %zu, cap = %zu", path_header, darrlen(path_header), darrcap(path_header));
    DBG("Joined \"h.h\" to path_root: "
        "path = %s, len = %zu, cap = %zu", path_header, darrlen(path_header), darrcap(path_header));
    // take parent
    path_header = hh_path_parent(path_header);
    ASSERT(path_header != NULL, "hh_path_parent returned NULL before system root");
    DBG("Took parent of path_header: "
        "path = %s, len = %zu, cap = %zu", path_header, darrlen(path_header), darrcap(path_header));
    // assert that adding and removing path components returns identical strings
    ASSERT(strcmp(path_root, path_header) == 0, 
        "hh_path_parent returned unexpected result: "
        "path = %s, len = %zu, cap = %zu", path_header, darrlen(path_header), darrcap(path_header));
    // free path_header
    path_free(path_header);
    ASSERT(path_header == NULL, 
        "hh_path_free (hh_darrfree) did not set NULL after free: "
        "path = %s, len = %zu, cap = %zu",  path_header, darrlen(path_header), darrcap(path_header));
    // descend from project root to system root
    DBG("Traversing from path_root to system root: "
        "path = %s, len = %zu, cap = %zu", path_root, darrlen(path_root), darrcap(path_root));
    while(!path_is_root(path_root)) {
        path_root = path_parent(path_root);
        ASSERT(path_root != NULL && path_exists(path_root), 
            "hh_path_parent returned non-existent path while not at system root: "
            "path = %s, len = %zu, cap = %zu",  path_root, darrlen(path_root), darrcap(path_root));
        ASSERT(strlen(path_root) + 1 == darrlen(path_root), 
            "hh_path_parent broke parity between hh_darrlen and strlen: "
            "path = %s, len = %zu, cap = %zu",  path_root, darrlen(path_root), darrcap(path_root));
        DBG("Took parent of path_root: "
            "path = %s, len = %zu, cap = %zu", path_root, darrlen(path_root), darrcap(path_root));
    }
    // validate system root properties
    ASSERT(path_exists(path_root), 
        "hh_path_exists was false while hh_path_is_root was truthy: "
        "path = %s, len = %zu, cap = %zu",  path_root, darrlen(path_root), darrcap(path_root));
    ASSERT(!path_is_file(path_root), 
        "hh_path_is_file reported that system root is a file, not a directory: "
        "path = %s, len = %zu, cap = %zu",  path_root, darrlen(path_root), darrcap(path_root));
    // the parent of the system root consumes it
    path_root = path_parent(path_root);
    ASSERT(path_root == NULL, "hh_path_parent returned non-NULL for the system root");
    return 0;
}
