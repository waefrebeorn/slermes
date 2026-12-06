#!/usr/bin/env python3
"""Mention matching must use SEARCH semantics; regex_match is anchored at offset 0.

An unrelated audit changed the libregex wrapper from re.search to re.match semantics (correctly -- it is named
regex_match). That silently broke the one caller that needs search:
gateway/platforms/helpers.py:681 is

    any(text and any(p.search(text) for p in patterns) for text, _note in results.values())

and mentions are normally MID-SENTENCE ("hey @helper, transcribe this"). With match semantics only a leading
mention matches, so the voice-note gate stops firing for every real message -- a failure with no error and no
log line.

This test asserts the three facts that make the difference visible:
  1. regex_match does NOT match a mention at offset > 0   (the API really is anchored)
  2. regex_search DOES                                        (the API that fixes it)
  3. gateway_platforms_helpers_match_mentions returns 1 for a mid-sentence mention, 1 for a leading one and 0
     when the text carries no mention at all                 (the caller uses the right one)

Case 3 links the REAL object. If it fails to link, that is a bug report, not a skip: read the link error.

Usage: python tests/test_mention_search_semantics.py
"""
from __future__ import annotations

import os
import re
import shutil
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CC = os.environ.get("CC") or os.path.join(os.environ.get("WINLIBS", r"C:\winlibs\mingw64"), "bin", "gcc.exe")
_WINLIBS_ROOT = os.path.dirname(os.environ.get("WINLIBS", r"C:\winlibs\mingw64").rstrip("\\/"))
OBJCOPY = os.path.join(os.environ.get("WINLIBS", r"C:\winlibs\mingw64"), "bin", "objcopy.exe")
TRE_INC = ros.path.join(_WINLIBS_ROOT, "extra-inc")
TRE_LIB = ros.path.join(_WINLIBS_ROOT, "extra-libs")

DRIVER = r"""
#include <stdio.h>
#include <string.h>
#include <io.h>
#include <fcntl.h>
#include "hermes_regex.h"

/* The caller under test, plus the REAL constructor. The first version of this driver declared the pattern
 * struct itself as { size_t count; void **patterns; } -- but the real layout is
 * { void **patterns; size_t count; size_t cap; }, so `count` read the pointer, the loop ran wild and the
 * driver SEGFAULTED. Build the list with the real constructor instead of modelling its layout. */
void *gateway_platforms_helpers_compile_mention_patterns(const char *raw_json, const char *log_prefix,
                                                        const char *platform_label, const char *defaults_json);
void gateway_platforms_helpers_free_mention_patterns(void *mp);
int gateway_platforms_helpers_match_mentions(const void *mp, const char *text);

static int failures = 0;
static void check(const char *what, int got, int want) {
    if (got != want) { failures++; printf("FAIL %s: got %d want %d\n", what, got, want); }
    else printf("ok   %s (%d)\n", what, got);
}

int main(void) {
    _setmode(_fileno(stdout), _O_BINARY);
    hregex_t *re = regex_compile("@helper", 0);
    if (!re) { printf("FAIL could not compile @helper\n"); return 1; }

    regex_match_t *lead = regex_match(re, "@helper do this");
    check("regex_match at offset 0 matches", lead && lead->matched, 1);
    if (lead) regex_match_free(lead);

    regex_match_t *mid_m = regex_match(re, "hey @helper do this");
    check("regex_match at offset >0 does NOT match", mid_m && mid_m->matched, 0);
    if (mid_m) regex_match_free(mid_m);

    regex_match_t *mid_s = regex_search(re, "hey @helper do this");
    check("regex_search at offset >0 matches", mid_s && mid_s->matched, 1);
    if (mid_s) regex_match_free(mid_s);

    hregex_t *ic = regex_compile("@helper", 1);   /* the flag the constructor uses (IGNORECASE) */
    if (ic) {
        regex_match_t *im = regex_search(ic, "nothing here");
        check("regex_search IGNORECASE: no match on unrelated text", im && im->matched, 0);
        if (im) regex_match_free(im);
        regex_free(ic);
    }
    void *mp = gateway_platforms_helpers_compile_mention_patterns("[\"@helper\"]", "[test]", "telegram", NULL);
    if (!mp) { printf("FAIL could not build a mention pattern list\n"); return 1; }
    /* The real layout (see platforms_helpers.c): { void **patterns; size_t count; size_t cap; } */
    { struct { void **patterns; size_t count; size_t cap; } *m = mp;
      printf("info compiled patterns: %zu\n", m->count);
      if (m->count == 0) { printf("FAIL constructor produced NO patterns from [\"@helper\"]\n"); return 1; } }
    check("caller: leading mention", gateway_platforms_helpers_match_mentions(mp, "@helper do this"), 1);
    check("caller: mid-sentence mention", gateway_platforms_helpers_match_mentions(mp, "hey @helper do this"), 1);
    check("caller: no mention", gateway_platforms_helpers_match_mentions(mp, "nothing here"), 0);
    check("caller: NULL text", gateway_platforms_helpers_match_mentions(mp, NULL), 0);
    gateway_platforms_helpers_free_mention_patterns(mp);

    regex_free(re);
    printf(failures ? "MENTION SEMANTICS: %d FAILED\n" : "MENTION SEMANTICS: OK (7 checks)\n", failures);
    return failures ? 1 : 0;
}
"""


def main() -> int:
    bindir = os.path.join(REPO, ".testbin")
    os.makedirs(bindir, exist_ok=True)
    obj = os.path.join(REPO, "src", "gateway", "platforms", "platforms_helpers.o")
    regex = os.path.join(REPO, "lib", "libregex", "hermes_regex.o")
    for f in (obj, regex):
        if not os.path.isfile(f):
            print(f"missing {f}; compile it first", file=sys.stderr)
            return 2
    glob = os.path.join(bindir, "mg_glob.o")
    shutil.copyfile(obj, glob)
    r = subprocess.run([OBJCOPY,
                        "--globalize-symbol=gateway_platforms_helpers_match_mentions",
                        "--globalize-symbol=gateway_platforms_helpers_compile_mention_patterns",
                        "--globalize-symbol=gateway_platforms_helpers_free_mention_patterns", glob],
                       capture_output=True, text=True)
    if r.returncode != 0:
        print("objcopy failed:\n" + r.stderr[-600:], file=sys.stderr)
        return 2
    src = os.path.join(bindir, "mg_drv.c")
    exe = os.path.join(bindir, "mg_drv.exe")
    stub = os.path.join(bindir, "mg_stubs.c")
    with open(src, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(DRIVER)
    inc = ["-I", os.path.join(REPO, "include"), "-I", os.path.join(REPO, "lib"),
           "-I", os.path.join(REPO, "lib", "libjson"), "-I", os.path.join(REPO, "lib", "libregex"),
           "-I", TRE_INC]
    stubs: list[str] = []
    while True:
        extra = [stub] if stubs else []
        cmd = [CC, src, glob, regex, os.path.join(REPO, "lib", "libjson", "json.c")] + extra + ["-L", TRE_LIB, "-ltre"] + inc + ["-D_GNU_SOURCE", "-o", exe]
        res = subprocess.run(cmd, capture_output=True, text=True)
        if res.returncode == 0:
            break
        missing = sorted(set(re.findall(r"undefined reference to [`']([A-Za-z_][A-Za-z0-9_]*)'", res.stderr)))
        # NEVER stub a regex symbol: a stubbed engine is exactly how an earlier suite reported phantom
        # "anchored" behaviour. The real hermes_regex.o + libtre are linked above.
        missing = [m for m in missing if m not in stubs and not m.startswith("regex_")]
        if not missing:
            print("cannot link:\n" + res.stderr[-1200:], file=sys.stderr)
            return 2
        stubs += missing
        with open(stub, "w", encoding="utf-8", newline="\n") as fh:
            fh.write("\n".join(f"void *{m}(void) {{ return 0; }}" for m in stubs))
    res = subprocess.run([exe], capture_output=True)
    sys.stdout.write(res.stdout.decode("utf-8", "replace"))
    return res.returncode


if __name__ == "__main__":
    raise SystemExit(main())
