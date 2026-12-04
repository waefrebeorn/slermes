#!/usr/bin/env bash
# TLS oracles: build and run the C11 tools that prove the crypto layer, in one command.
#
# Offline oracles run always; the live ones only when SLER_LIVE=1, so this is usable as a gate.
# Every oracle prints PASS/FAIL per case and exits non-zero on any failure.
#
#   bash tests/run_tls_oracles.sh [bundle]           # offline only
#   SLER_LIVE=1 bash tests/run_tls_oracles.sh  # plus real servers (needs network)
#
set -u

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT="${TMPDIR:-/tmp}/sler-tls-oracles"
mkdir -p "$OUT"
CC="${CC:-gcc}"
CRYPTO="-I$ROOT/lib/libcrypto"
LIBS="-lws2_32 -lbcrypt -lcrypt32"
FAILED=0
RAN=0

build() {  # build <name> <sources...>
    local name="$1"; shift
    if ! $CC -std=c11 -O2 $CRYPTO -o "$OUT/$name" "$@" $LIBS 2> "$OUT/$name.build"; then
        echo "FAIL build $name"
        sed -n '1,6p' "$OUT/$name.build"
        FAILED=$((FAILED + 1))
        return 1
    fi
    return 0
}

run() {  # run <name>
    local name="$1"
    RAN=$((RAN + 1))
    if "$OUT/$name" > "$OUT/$name.log" 2>&1; then
        echo "PASS $name  ($(grep -c PASS "$OUT/$name.log") cases)"
    else
        echo "FAIL $name"
        sed -n '1,12p' "$OUT/$name.log"
        FAILED=$((FAILED + 1))
    fi
}

echo "== offline oracles"
build dirname_test  "$ROOT/tools/dirname_test.c" -I"$ROOT/include" -I"$ROOT/include/compat" \
    2>/dev/null || build dirname_test "$ROOT/tools/dirname_test.c" -I"$ROOT/include" && run dirname_test

build hmac384_test "$ROOT/tools/hmac384_test.c" \
    "$ROOT/lib/libcrypto/sler_hkdf384.c" "$ROOT/lib/libcrypto/sler_hash.c" \
    "$ROOT/lib/libcrypto/sler_sha512.c" && run hmac384_test

build tls12_prf_test "$ROOT/tools/tls12_prf_test.c" \
    "$ROOT/lib/libcrypto/sler_tls12_prf.c" "$ROOT/lib/libcrypto/sler_hkdf384.c" \
    "$ROOT/lib/libcrypto/sler_hash.c" "$ROOT/lib/libcrypto/sler_sha512.c" && run tls12_prf_test

# The bundle travels as an argument as well as an environment variable: this shell strips a bare
# VAR=value prefix, so an argument is the form that always arrives.
BUNDLE="${1:-${SLER_BUNDLE:-}}"
if [ -z "$BUNDLE" ]; then
    for c in "$ROOT/certifi/cacert.pem" "$ROOT/tests/certifi/cacert.pem"; do
        [ -f "$c" ] && BUNDLE="$c" && break
    done
fi
if [ -n "$BUNDLE" ] && [ -f "$BUNDLE" ]; then
    build ssl_bundle_test "$ROOT/tools/ssl_bundle_test.c" \
        "$ROOT/lib/libcrypto/sler_ssl.c" "$ROOT/lib/libcrypto/sler_tls12_handshake.c" \
        "$ROOT/lib/libcrypto/sler_tls12_prf.c" "$ROOT/lib/libcrypto/sler_tls12_memio.c" \
        "$ROOT/lib/libcrypto/sler_tls13_clienthello.c" "$ROOT/lib/libcrypto/sler_tls13_serverhello.c" \
        "$ROOT/lib/libcrypto/sler_tls13_keys.c" "$ROOT/lib/libcrypto/sler_tls13_suite.c" \
        "$ROOT/lib/libcrypto/sler_tls13_record.c" "$ROOT/lib/libcrypto/sler_hkdf.c" \
        "$ROOT/lib/libcrypto/sler_hkdf384.c" "$ROOT/lib/libcrypto/sler_hash.c" \
        "$ROOT/lib/libcrypto/sler_sha512.c" "$ROOT/lib/libcrypto/sler_aes.c" \
        "$ROOT/lib/libcrypto/sler_chacha.c" "$ROOT/lib/libcrypto/sler_x25519.c" \
        "$ROOT/lib/libcrypto/sler_rsa.c" "$ROOT/lib/libcrypto/sler_der.c" \
        "$ROOT/lib/libcrypto/sler_b64.c" "$ROOT/lib/libcrypto/sler_x509.c" \
        "$ROOT/lib/libcrypto/sler_ecc.c" "$ROOT/lib/libcrypto/sler_rand.c" \
        "$ROOT/lib/libcrypto/sler_chain.c" "$ROOT/lib/libcrypto/sler_names.c" \
        && "$OUT/ssl_bundle_test" "$BUNDLE" "$OUT/not-a-bundle.pem" > "$OUT/bundle.log" 2>&1 \
        && echo "PASS ssl_bundle_test  ($(grep -c PASS "$OUT/bundle.log") cases)" \
        || { echo "FAIL ssl_bundle_test"; sed -n '1,12p' "$OUT/bundle.log" 2>/dev/null; FAILED=$((FAILED + 1)); }
    RAN=$((RAN + 1))
else
    echo "SKIP ssl_bundle_test  (no trust bundle found; set SLER_BUNDLE)"
fi

if [ "${SLER_LIVE:-0}" = "1" ]; then
    echo "== live oracles"
    build tls12_probe "$ROOT/tools/tls12_probe.c" \
        "$ROOT/lib/libcrypto/sler_tls12_handshake.c" "$ROOT/lib/libcrypto/sler_tls12_prf.c" \
        "$ROOT/lib/libcrypto/sler_hkdf384.c" "$ROOT/lib/libcrypto/sler_hash.c" \
        "$ROOT/lib/libcrypto/sler_sha512.c" "$ROOT/lib/libcrypto/sler_aes.c" \
        "$ROOT/lib/libcrypto/sler_chacha.c" "$ROOT/lib/libcrypto/sler_x25519.c" \
        "$ROOT/lib/libcrypto/sler_ecc.c" "$ROOT/lib/libcrypto/sler_rsa.c" \
        "$ROOT/lib/libcrypto/sler_x509.c" "$ROOT/lib/libcrypto/sler_der.c" \
        "$ROOT/lib/libcrypto/sler_b64.c" "$ROOT/lib/libcrypto/sler_rand.c" \
        && "$OUT/tls12_probe" registry.npmjs.org /left-pad > "$OUT/live12.log" 2>&1 \
        && echo "PASS tls12_probe (npm, TLS 1.2)" \
        || { echo "FAIL tls12_probe (npm)"; sed -n '1,8p' "$OUT/live12.log" 2>/dev/null; FAILED=$((FAILED + 1)); }
    RAN=$((RAN + 1))
fi

echo
if [ "$FAILED" -eq 0 ]; then
    echo "TLS oracles: $RAN run, all PASS"
    exit 0
fi
echo "TLS oracles: $RAN run, $FAILED FAILED"
exit 1
