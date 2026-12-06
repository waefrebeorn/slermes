#!/usr/bin/env python3
"""Parity: lib/libhash primitives vs Python hashlib/hmac.

These four were on the stub-blind list -- drivers had been stubbing them, so nothing had ever compared an
actual digest. They are used for signature verification (webhook HMAC), cache keys and credential
fingerprints, where a wrong value is silent: it just never matches.

Compiles lib/libhash/hash.c FRESH every run. The checked-in hash.o predates the fix, and a test that links a
stale object proves nothing about the source it claims to test.

Covers: sha256, sha1, md5, hmac-sha256 over empty input, short ASCII, a 43-char sentence, all 256 byte values
repeated 4x (binary safety), 1000 bytes, and the empty-key / empty-message HMAC cases that previously
returned NULL.
"""
from __future__ import annotations

import hashlib
import hmac
import os
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CC = os.environ.get("CC") or os.path.join(os.environ.get("WINLIBS", r"C:\winlibs\mingw64"), "bin", "gcc.exe")
_WINLIBS_ROOT = os.path.dirname(os.environ.get("WINLIBS", r"C:\winlibs\mingw64").rstrip("\\/"))
CASES = [
    (b"", b"key"),
    (b"abc", b"key"),
    (b"The quick brown fox jumps over the lazy dog", b"secret"),
    (bytes(range(256)) * 4, b"k" * 32),
    (b"a" * 1000, b""),      # empty key: legal HMAC, previously NULL
    (b"", b""),              # both empty: legal HMAC, previously NULL
]

DRIVER = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <io.h>
#include <fcntl.h>
#include "hash.h"
static unsigned char *slurp(const char *p, size_t *len) {
    FILE *f = fopen(p, "rb"); if (!f) return NULL;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    unsigned char *b = (unsigned char *)malloc((size_t)n + 1);
    size_t q = fread(b, 1, (size_t)n, f); b[q] = 0; fclose(f); *len = q; return b;
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    _setmode(_fileno(stdout), _O_BINARY);
    size_t dl = 0, kl = 0;
    unsigned char *d = slurp(argv[1], &dl), *k = slurp(argv[2], &kl);
    if (!d || !k) return 4;
    char *s256 = hash_sha256_hex(d, dl), *s1 = hash_sha1_hex(d, dl), *m5 = hash_md5_hex(d, dl);
    char *h = hash_hmac_sha256_hex(k, kl, d, dl);
    printf("%s %s %s %s", s256 ? s256 : "NULL", s1 ? s1 : "NULL", m5 ? m5 : "NULL", h ? h : "NULL");
    return 0;
}
"""


def main() -> int:
    bindir = os.path.join(REPO, ".testbin")
    os.makedirs(bindir, exist_ok=True)
    obj = os.path.join(bindir, "hash_parity.o")
    src = os.path.join(bindir, "hash_parity_drv.c")
    exe = os.path.join(bindir, "hash_parity.exe")
    with open(src, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(DRIVER)
    inc = ["-I", os.path.join(REPO, "lib", "libhash"), "-I", os.path.join(REPO, "include"),
           "-I", os.path.join(_WINLIBS_ROOT, "extra-inc")]
    r = subprocess.run([CC] + inc + ["-D_GNU_SOURCE", "-c", os.path.join(REPO, "lib", "libhash", "hash.c"),
                                     "-o", obj], capture_output=True, text=True)
    if r.returncode != 0:
        print("compile failed:\n" + r.stderr[-1200:], file=sys.stderr)
        return 2
    r = subprocess.run([CC, src, obj, "-I", os.path.join(REPO, "lib", "libhash"), "-D_GNU_SOURCE",
                        "-L", os.path.join(_WINLIBS_ROOT, "extra-libs"), "-lcrypto", "-o", exe], capture_output=True, text=True)
    if r.returncode != 0:
        print("link failed:\n" + r.stderr[-1200:], file=sys.stderr)
        return 2

    df = os.path.join(bindir, "hash_parity_data.bin")
    kf = os.path.join(bindir, "hash_parity_key.bin")
    bad = 0
    for data, key in CASES:
        with open(df, "wb") as fh:
            fh.write(data)
        with open(kf, "wb") as fh:
            fh.write(key)
        out = subprocess.run([exe, df, kf], capture_output=True).stdout.decode().split()
        want = [hashlib.sha256(data).hexdigest(), hashlib.sha1(data).hexdigest(),
                hashlib.md5(data).hexdigest(), hmac.new(key, data, hashlib.sha256).hexdigest()]
        if len(out) != 4:
            bad += 4
            print(f"driver returned {len(out)} fields for data len {len(data)}")
            continue
        for name, got, exp in zip(("sha256", "sha1", "md5", "hmac"), out, want):
            if got != exp:
                bad += 1
                print(f"MISMATCH {name} data_len={len(data)} key_len={len(key)}: "
                      f"C={got[:20]}.. PY={exp[:20]}..")
    total = len(CASES) * 4
    print(f"hash primitives parity: {total - bad}/{total}")
    return 1 if bad else 0


if __name__ == "__main__":
    raise SystemExit(main())
