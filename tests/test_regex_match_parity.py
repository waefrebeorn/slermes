#!/usr/bin/env python3
"""Parity: libregex regex_match / regex_findall vs Python re.match / re.findall.

FINDING: regex_match() never implemented re.match. It called fill_match() -- SEARCH semantics -- and
regex_search() was a plain alias of regex_match(), so the library only ever had one behaviour. Measured:
  pattern 'abc'   against 'xabc'  -> C matched 'abc', Python re.match -> None
  pattern '[0-9]+' against 'a12'  -> C matched '12',  Python re.match -> None
Any port using regex_match as a validation gate ("must start with ./", prefix or hostname checks) therefore
accepted input the Python original rejects.

Fixed by rejecting a non-zero match start and clearing the groups. That is the entire difference; rewriting
the pattern as "^..." cannot do it (alternation binds looser than concatenation, so 'a|b' -> '^a|b' is wrong)
and wrapping it in a group would shift every group index callers depend on.

CALLER IMPACT, checked rather than assumed: 18 call sites mention regex_match, but most are same-named LOCAL
wrappers in other files. The direct callers into this library use ^...$-anchored patterns
(hermes_cli/heartbeat.c interval parser, gateway/port_gateway_status.c profile label, and a hosted-rooms site
whose comment asks for fullmatch), so anchoring changes nothing for them -- an anchored pattern can only match
at 0 anyway.

STILL OPEN: fullmatch itself is not implemented. A caller wanting re.fullmatch gets anchor-at-0 but not
end-of-string unless its pattern also ends with '$'. That is a separate gap, not fixed here.

Usage: python tests/test_regex_match_parity.py
"""
from __future__ import annotations

import os
import re
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CC = os.environ.get("CC") or os.path.join(os.environ.get("WINLIBS", r"C:\winlibs\mingw64"), "bin", "gcc.exe")
_WINLIBS_ROOT = os.path.dirname(os.environ.get("WINLIBS", r"C:\winlibs\mingw64").rstrip("\\/"))
CASES = [
    ("m", "abc", "xabc", 0),          # the bug this test exists for
    ("m", "abc", "abcdef", 0),
    ("m", "abc", "ab", 0),
    ("m", "[0-9]+", "a12", 0),        # second instance of the same bug
    ("m", "a.c", "axc", 0),
    ("m", "^abc", "xabc", 0),
    ("m", "(foo|bar)", "barx", 0),
    ("m", "x*", "yz", 0),
    ("m", "abc", "ABC", 1),           # IGNORECASE
    ("f", "[0-9]+", "a1b22c333", 0),
    ("f", "[a-z]+", "abc DEF ghi", 0),
    ("f", "abc", "abcabcXabc", 0),
    ("f", "[0-9]+", "none", 0),
    ("f", "(foo|bar)", "foo bar baz", 0),
]

DRIVER = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <io.h>
#include <fcntl.h>
#include "hermes_regex.h"
void hermes_log(int level, const char *module, const char *fmt, ...) { (void)level; (void)module; (void)fmt; }
#ifndef _O_BINARY
#define _O_BINARY O_BINARY
#endif
int main(int argc, char **argv) {
    if (argc < 5) return 2;
    _setmode(_fileno(stdout), _O_BINARY);
    hregex_t *re = regex_compile(argv[2], atoi(argv[4]) ? REGEX_FLAG_ICASE : 0);
    if (!re) { printf("COMPILE_FAIL"); return 0; }
    if (strcmp(argv[1], "m") == 0) {
        regex_match_t *m = regex_match(re, argv[3]);
        if (!m || !m->matched) printf("NONE");
        else printf("%s", m->groups[0] ? m->groups[0] : "");
        if (m) regex_match_free(m);
    } else {
        char *out[64];
        int n = regex_findall(re, argv[3], out, 64);
        for (int i = 0; i < n; i++) { if (i) putchar('|'); fputs(out[i] ? out[i] : "", stdout); }
        if (n == 0) printf("EMPTY");
    }
    regex_free(re);
    return 0;
}
"""


def main() -> int:
    bindir = os.path.join(REPO, ".testbin")
    os.makedirs(bindir, exist_ok=True)
    src = os.path.join(bindir, "rx_drv.c")
    exe = os.path.join(bindir, "rx_drv.exe")
    with open(src, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(DRIVER)
    # Compile the library source, not a stale object: that is the whole point of the check.
    r = subprocess.run([CC, src, os.path.join(REPO, "lib", "libregex", "hermes_regex.c"),
                        "-I", os.path.join(REPO, "lib", "libregex"),
                        "-I", os.path.join(_WINLIBS_ROOT, "extra-inc"), "-I", os.path.join(_WINLIBS_ROOT, "extra-inc", "tre"), "-D_GNU_SOURCE",
                        "-L", os.path.join(_WINLIBS_ROOT, "extra-libs"), "-ltre", "-o", exe], capture_output=True, text=True)
    if r.returncode != 0:
        print("build failed:\n" + r.stderr[-1200:], file=sys.stderr)
        return 2

    bad = 0
    for mode, pat, text, flags in CASES:
        got = subprocess.run([exe, mode, pat, text, str(flags)],
                             capture_output=True).stdout.decode("utf-8", "replace")
        if mode == "m":
            m = re.match(pat, text, re.I if flags else 0)
            want = "NONE" if m is None else m.group(0)
        else:
            res = re.findall(pat, text, re.I if flags else 0)
            want = "|".join(res) if res else "EMPTY"
        if got != want:
            bad += 1
            print(f"MISMATCH {mode} {pat!r} on {text!r}: C={got!r} PY={want!r}")
    print(f"regex parity: {len(CASES) - bad}/{len(CASES)}")
    return 1 if bad else 0


if __name__ == "__main__":
    raise SystemExit(main())
