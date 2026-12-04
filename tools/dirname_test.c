/* dirname_test: hermes_dirname against the cases the tree actually produces.
 *
 * The CRT dirname() faulted on "C:\Users\eman5\slermes-repo" -- a corrupted return address inside the
 * C runtime, so the caller had no way to survive it. This is the replacement, and these are the shapes
 * it must get right on Windows.
 */
#include <stdio.h>
#include <string.h>

#include "path_compat.h"

static int failures;

static void check(const char *in, const char *want) {
    char buf[512];
    snprintf(buf, sizeof buf, "%s", in);
    char *got = hermes_dirname(buf);
    int ok = strcmp(got, want) == 0;
    printf("%s dirname(%s) = %s (want %s)\n", ok ? "PASS" : "FAIL", in, got, want);
    if (!ok) failures++;
}

int main(void) {
    check("a/b", "a");
    check("a/b/c", "a/b");
    check("/a/b", "/a");
    check("/a", "/");
    check("/", "/");
    check("C:/x/y", "C:/x");
    check("C:/x", "C:/");
    check("C:\\Users\\eman5", "C:\\Users");
    check("C:\\Users\\eman5\\slermes-repo", "C:\\Users\\eman5");
    check("name", ".");
    check("a//b", "a");
    check("C:/Users/eman5/slermes-repo/", "C:/Users/eman5");
    printf(failures ? "FAILURES %d\n" : "ALL PASS\n", failures);
    return failures ? 1 : 0;
}
