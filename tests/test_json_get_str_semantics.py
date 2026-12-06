#!/usr/bin/env python3
"""json_get_str semantics: an EMPTY key on a STRING node returns that node's own value.

38 call sites in this tree read a string with `json_get_str(node, "", def)` -- the natural spelling when the
value is already in hand rather than nested -- and json_obj_get() only searches JSON_OBJECT members, so every
one of them silently got `def`. Two shipped consequences found by chasing one of them:

  * gateway_platforms_helpers_compile_mention_patterns collected ZERO patterns from a valid ["@helper"], so the
    mention/voice-note gate could never fire in a C build;
  * message text read this way (`text = strdup(json_get_str(content, "", ""))`) was always "".

The branch added to json_get_str is narrow on purpose: an OBJECT node ignores it (no object carries the key
""), so object lookups are unchanged. These cases pin both halves -- the new behaviour AND the old one that
must not move.

Usage: python tests/test_json_get_str_semantics.py
"""
from __future__ import annotations

import os
import re
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CC = os.environ.get("CC") or os.path.join(os.environ.get("WINLIBS", r"C:\winlibs\mingw64"), "bin", "gcc.exe")
DRIVER = r"""
#include <stdio.h>
#include <string.h>
#include <io.h>
#include <fcntl.h>
#include "hermes_json.h"

static int failures = 0;
static void check(const char *what, const char *got, const char *want) {
    if (!got) got = "<NULL>";
    if (!want) want = "<NULL>";
    if (strcmp(got, want) != 0) { failures++; printf("FAIL %s: got %s want %s\n", what, got, want); }
    else printf("ok   %s -> %s\n", what, got);
}

int main(void) {
    _setmode(_fileno(stdout), _O_BINARY);

    json_t *s = json_string("own-value");
    check("string + empty key", json_get_str(s, "", "DEF"), "own-value");
    check("string + non-empty key", json_get_str(s, "k", "DEF"), "DEF");
    json_free(s);

    json_t *o = json_parse("{\"k\":\"v\"}", NULL);
    check("object + present key", json_get_str(o, "k", "DEF"), "v");
    check("object + missing key", json_get_str(o, "nope", "DEF"), "DEF");
    check("object + empty key", json_get_str(o, "", "DEF"), "DEF");
    json_free(o);

    json_t *n = json_parse("42", NULL);
    check("number + empty key", json_get_str(n, "", "DEF"), "DEF");
    json_free(n);

    json_t *nul = json_parse("null", NULL);
    check("null node + empty key", json_get_str(nul, "", "DEF"), "DEF");
    json_free(nul);

    check("NULL node", json_get_str(NULL, "", "DEF"), "DEF");

    printf(failures ? "JSON_GET_STR: %d FAILED\n" : "JSON_GET_STR: OK (8 cases)\n", failures);
    return failures ? 1 : 0;
}
"""


def main() -> int:
    bindir = os.path.join(REPO, ".testbin")
    os.makedirs(bindir, exist_ok=True)
    src = os.path.join(bindir, "jgs_drv.c")
    exe = os.path.join(bindir, "jgs_drv.exe")
    with open(src, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(DRIVER)
    # Link the SOURCE, not a stale object: the point is to measure the code in the tree.
    cmd = [CC, src, os.path.join(REPO, "lib", "libjson", "json.c"),
           "-I", os.path.join(REPO, "include"), "-I", os.path.join(REPO, "lib"),
           "-I", os.path.join(REPO, "lib", "libjson"), "-D_GNU_SOURCE", "-o", exe]
    res = subprocess.run(cmd, capture_output=True, text=True)
    if res.returncode != 0:
        print("build failed:\n" + res.stderr[-1200:], file=sys.stderr)
        return 2
    if not os.path.isfile(exe):
        print("build reported success but produced no executable", file=sys.stderr)
        return 2
    out = subprocess.run([exe], capture_output=True)
    sys.stdout.write(out.stdout.decode("utf-8", "replace"))
    return out.returncode


if __name__ == "__main__":
    raise SystemExit(main())
