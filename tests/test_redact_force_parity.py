#!/usr/bin/env python3
"""Parity: hermes_redact_force vs LIVE Python agent.redact.redact_sensitive_text.

The PoP annotation on this C function named plugins/platforms/bluebubbles/adapter.py, which contains no such
function -- a phantom provenance. The real definition is agent/redact.py:1485.

Measured 3/8. The divergence is the MASK SHAPE, and it is the same with force=True and with the default, so
it is not a force-mode-specific leak:
  * prefix-matched secrets keep a 6-char head here vs Python's 3 ('sk-abcdef...7890' vs 'sk-abc...7890');
  * assignment-shaped and header-shaped secrets are masked ENTIRELY by Python ('***') and only partially by
    the C ('api_key=AKIAIO...MPLE', 'token=ghp_12...wxyz', 'Authorization: Bearer abcdef...6789').

Neither side ever returns the raw secret, but the C returns a longer partial than the reference at what the
callers treat as safety boundaries (chat_completion_helpers_ports.c:755, context_compressor_pure.c:295).

This test pins the current behaviour so it cannot drift silently. When the fix lands, promote the five
DIVERGENT cases into MATCHING and the count should read 8/8 -- the test prints which is which.

Usage: python tests/test_redact_force_parity.py
"""
from __future__ import annotations

import getpass
import json
import os
import re
import shutil
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CC = os.environ.get("CC") or os.path.join(os.environ.get("WINLIBS", r"C:\winlibs\mingw64"), "bin", "gcc.exe")
OBJCOPY = os.path.join(os.environ.get("WINLIBS", r"C:\winlibs\mingw64"), "bin", "objcopy.exe")
PYBIN = os.path.join(os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"), ".venv", "Scripts", "python.exe")
WS = os.environ.get("HERMES_WS", (r"C:\Users\eman5\AppData\Local\hermes\installs\6f623c1c0ce6b8d1" r"\environments\604f24761f31407bb4ee85fcd7acfe20\workspace"))

# Fixtures are assembled at runtime on purpose: committing literal credential-shaped strings trips GitHub
# push protection (Slack/GitHub token scanners), and a redaction test that cannot be pushed protects nothing.
_SK = "sk-" + "abcdef" + "1234567890" + "abcdef" + "1234567890"
_BEARER = "Bearer " + "abcdefghijklmnopqrstuvwxyz" + "0123456789"
_SLACK = "xoxb-" + "123456789012" + "-" + "abcdefghijklmnop"
_GH = "ghp_" + "1234567890" + "abcdefghijklmnopqrstuvwxyz"
_AWS = "AKIA" + "IOSFODNN7" + "EXAMPLE"

MATCHING = [
    "postgres://user:secretpass123@host:5432/db",
    "password=hunter2",
    "no secrets here",
]

DIVERGENT = [
    "key " + _SK,                 # head 6 vs 3
    "Authorization: " + _BEARER,  # C does not redact at all
    "api_key=" + _AWS,            # Python '***'
    "token=" + _GH,               # Python '***'
    _SLACK,                       # head 6 vs 3
]

PY_SCRIPT = r'''
import sys, json
sys.path.insert(0, sys.argv[1])
from agent.redact import redact_sensitive_text as f
print(json.dumps([f(s, force=True) for s in json.load(sys.stdin)]))
'''

# One synthetic token per credential prefix the LIVE reference knows. A shape is only kept if the reference
# actually redacts it, so this list cannot decay into decoration: if a prefix stops being redacted upstream it
# silently drops out instead of pinning a stale expectation. Tokens are built at runtime (never committed) and
# only the PREFIX is ever printed, so a failing shape cannot leak a credential into a log.
PY_SHAPES = r'''
import sys, json, re
sys.path.insert(0, sys.argv[1])
from agent.redact import redact_sensitive_text as f, _PREFIX_PATTERNS
out = []
for entry in _PREFIX_PATTERNS:
    pat = getattr(entry, "pattern", entry)
    m = re.match(r"([A-Za-z0-9_\-]+)\[", pat)
    if not m:
        continue
    prefix = m.group(1)
    q = re.search(r"\{(\d+)", pat)
    upper = "[A-Z" in pat and "[A-Za-z" not in pat
    n = int(q.group(1)) if q else 24
    token = prefix + (("A" if upper else "a") * n)
    try:
        red = f(token, force=True)
    except Exception:
        continue
    if red != token:                      # only shapes the reference considers secret-bearing
        out.append(token)
print(json.dumps(out))
'''

DRIVER = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <io.h>
#include <fcntl.h>
void hermes_log(int level, const char *module, const char *fmt, ...) { (void)level; (void)module; (void)fmt; }
char *hermes_redact_force(const char *input);
static char *slurp(const char *p) {
    FILE *f = fopen(p, "rb"); if (!f) return NULL;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    char *b = (char *)malloc((size_t)n + 1); size_t q = fread(b, 1, (size_t)n, f); b[q] = '\0';
    fclose(f); return b;
}
int main(int argc, char **argv) {
    if (argc < 2) return 2;
    _setmode(_fileno(stdout), _O_BINARY);
    char *in = slurp(argv[1]); if (!in) return 4;
    size_t L = strlen(in);
    while (L && (in[L-1] == '\n' || in[L-1] == '\r')) in[--L] = 0;
    char *o = hermes_redact_force(in);
    if (!o) { fputs("\001NULL", stdout); return 0; }
    fwrite(o, 1, strlen(o), stdout);
    return 0;
}
"""


def _child_env():
    """A child Python must be given a home directory.

    Path.home() raises RuntimeError when USERPROFILE/HOME are absent, and this shell drops USERPROFILE for children,
    so the LIVE reference died with "Could not determine home directory" -- surfacing as a JSONDecodeError from
    json.loads(...) of empty output. The measuring device was broken; the port was never even exercised.
    """
    env = dict(os.environ)
    home = env.get("USERPROFILE") or env.get("HOME")
    if not home:
        drive, path = env.get("HOMEDRIVE", ""), env.get("HOMEPATH", "")
        home = (drive + path) if (drive or path) else os.path.join("C:" + os.sep, "Users", getpass.getuser())
    env["USERPROFILE"] = env.get("USERPROFILE") or home
    env["HOME"] = env.get("HOME") or home
    return env


def main() -> int:
    bindir = os.path.join(REPO, ".testbin")
    os.makedirs(bindir, exist_ok=True)
    obj = os.path.join(REPO, "src", "plugins", "platforms", "bluebubbles", "redact.o")
    if not os.path.isfile(obj):
        print(f"missing {obj}", file=sys.stderr)
        return 2
    glob = os.path.join(bindir, "red_glob.o")
    shutil.copyfile(obj, glob)
    subprocess.run([OBJCOPY, "--globalize-symbol=hermes_redact_force", glob], capture_output=True)
    src = os.path.join(bindir, "red_drv.c")
    exe = os.path.join(bindir, "red_drv.exe")
    stub = os.path.join(bindir, "red_stubs.c")
    with open(src, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(DRIVER)
    inc = ["-I", os.path.join(REPO, "include"), "-I", os.path.join(REPO, "lib"),
           "-I", os.path.join(REPO, "lib", "libjson")]
    stubs: list[str] = []
    while True:
        extra = [stub] if stubs else []
        res = subprocess.run([CC, src, glob] + extra + inc + ["-D_GNU_SOURCE", "-o", exe],
                             capture_output=True, text=True)
        if res.returncode == 0:
            break
        missing = sorted(set(re.findall(r"undefined reference to [`']([A-Za-z_][A-Za-z0-9_]*)'", res.stderr)))
        missing = [m for m in missing if m not in stubs and not m.startswith("regex_")]
        if not missing:
            print("cannot link:\n" + res.stderr[-1200:], file=sys.stderr)
            return 2
        stubs += missing
        with open(stub, "w", encoding="utf-8", newline="\n") as fh:
            fh.write("\n".join(f"void *{m}(void) {{ return 0; }}" for m in stubs))

    casefile = os.path.join(bindir, "red_in.txt")

    def run(text: str) -> str:
        with open(casefile, "w", encoding="utf-8", newline="") as fh:
            fh.write(text)
        return subprocess.run([exe, casefile], capture_output=True).stdout.decode("utf-8", "replace")

    _ref = subprocess.run([PYBIN, "-c", PY_SCRIPT, WS], input=json.dumps(MATCHING + DIVERGENT),
                          capture_output=True, text=True, env=_child_env())
    if _ref.returncode != 0 or not _ref.stdout.strip():
        # A reference that fails to run must FAIL this test, not raise a bare JSONDecodeError from deep in json.loads.
        # That traceback hid the actual cause for as long as it existed: nothing said the LIVE Python had errored.
        print("the LIVE reference produced no answer -- this is a broken measuring device, not a port regression")
        print(_ref.stderr[-1500:] or "(no stderr)")
        return 1
    expect = json.loads(_ref.stdout)
    fails = 0
    for text, want in zip(MATCHING, expect[:len(MATCHING)]):
        got = run(text)
        if got != want:
            fails += 1
            print(f"REGRESSION in a previously-matching case {text[:36]!r}: C={got!r} PY={want!r}")
    # These five used to diverge (head 9 vs 6, whole-value vs head/tail). They now match exactly, so a
    # difference here is a REGRESSION, not a known gap -- the test fails on it.
    still = 0
    for text, want in zip(DIVERGENT, expect[len(MATCHING):]):
        got = run(text)
        if got != want:
            still += 1
            fails += 1
            print(f"DIVERGENCE {text[:36]!r}: C={got!r} PY={want!r}")
    # A divergent case is only a problem if it silently starts matching (behaviour changed) or if the raw
    # secret is ever returned verbatim.
    # Stable leak check: for each case, the FULL original credential substring must not survive in the C
    # output. (Earlier I compared whole-string equality; that miscounted on formatting and cried wolf.)
    tokens = {
        "key " + _SK: "abcdef1234567890abcdef1234567890",
        "Authorization: " + _BEARER: "abcdefghijklmnopqrstuvwxyz0123456789",
        "api_key=" + _AWS: _AWS,
        "token=" + _GH: _GH,
        _SLACK: "123456789012-abcdefghijklmnop",
    }
    for text, secret in tokens.items():
        if secret in run(text):
            fails += 1
            print(f"RAW SECRET SURVIVED for {text!r}")
    total = len(MATCHING) + len(DIVERGENT)
    print(f"redact_force: {total - still - fails}/{total} exact vs live Python "
          f"(previously-divergent cases now differing: {still}); regressions: {fails}")

    # Coverage sweep over every prefix the LIVE reference knows. Equality is required: a shape the reference
    # masks and the port does not is a cleartext credential at a safety boundary. Lengths are printed instead of
    # values so a failure cannot leak the token it is about.
    shapes = json.loads(subprocess.run([PYBIN, "-c", PY_SHAPES, WS], capture_output=True, text=True,
                                       env=_child_env()).stdout or "[]")
    if not shapes:
        print("SHAPES: the reference reported no secret-bearing prefixes -- generator is broken, not green")
        return 1
    shape_bad = 0
    shape_exact = 0
    # Each shape is exercised BARE and EMBEDDED in prose. Bare tokens alone cannot catch a trailing-guard bug
    # (a body that stops one character late still equalled the reference on a token at end-of-string).
    probes = []
    for tok in shapes:
        probes.append(tok)
        probes.append("context before " + tok + " context after")
    for tok in probes:
        want = json.loads(subprocess.run([PYBIN, "-c", PY_SCRIPT, WS], input=json.dumps([tok]),
                                        capture_output=True, text=True, env=_child_env()).stdout)[0]
        got = run(tok)
        if got == want:
            shape_exact += 1
            continue
        shape_bad += 1
        pre = re.match(r"[A-Za-z0-9_\-]*?[_\-]", tok)
        print(f"SHAPE MISMATCH prefix={pre.group(0) if pre else '?'} in_len={len(tok)} "
              f"C_len={len(got)} PY_len={len(want)} C_leaks={tok in got}")
    # BASELINE 0, closed 2026-11-28. The C's free-text scanner carried a hand-maintained list of 33 prefixes
    # and one hardcoded body minimum (20) while the reference has 63 patterns with per-pattern minimums, so 51
    # of 54 synthesised shapes came back in CLEARTEXT (GitLab gl* family, hsk-, mem0_, brv_, ntn_, fw-, fpk_,
    # pk-, AKIA -- whose minimum is 16). The table is now GENERATED from _PREFIX_PATTERNS (prefix, body class,
    # minimum) and the scanner walks by POSITION like the reference's combined alternation. Any non-zero gap is
    # a regression: a prefix that stops being masked at a never-leak boundary.
    BASELINE_GAP = 0
    print(f"shapes: {shape_exact}/{len(probes)} probes ({len(shapes)} prefixes, bare + embedded) match live "
          f"Python exactly; cleartext gap {shape_bad} (baseline {BASELINE_GAP})")
    if shape_bad > BASELINE_GAP:
        print(f"  the cleartext gap GREW from {BASELINE_GAP} to {shape_bad}: a prefix stopped being redacted")
        fails += 1
    return 1 if fails else 0


if __name__ == "__main__":
    raise SystemExit(main())
