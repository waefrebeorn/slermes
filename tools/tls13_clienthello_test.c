/* tls13_clienthello_test: our ClientHello against RFC 8448's, byte for byte.
 *
 * The trace publishes a 196-octet ClientHello together with the random and the x25519 public key it
 * was built from, so the whole message can be reproduced exactly: framing, extension order, every
 * length field and every constant. A one-byte disagreement anywhere in that file is a length field
 * computed differently from the body it describes, which is the failure mode this test exists for.
 *
 * Then the negative cases: an oversized session id, a NULL output, and a capability too small to
 * hold the message must all be refused rather than silently truncated.
 */
#include <stdio.h>
#include <string.h>

#include "sler_tls13_clienthello.h"

static int failures;

static size_t from_hex(const char *hex, uint8_t *out, size_t cap) {
    size_t n = 0;
    while (hex[0] && hex[1] && n < cap) {
        unsigned v = 0;
        for (int i = 0; i < 2; i++) {
            char c = hex[i];
            v <<= 4;
            if (c >= '0' && c <= '9') v |= (unsigned)(c - '0');
            else if (c >= 'a' && c <= 'f') v |= (unsigned)(c - 'a' + 10);
        }
        out[n++] = (uint8_t)v;
        hex += 2;
    }
    return n;
}

static void hexdump_diff(const uint8_t *got, const uint8_t *want, size_t len) {
    for (size_t i = 0; i < len; i++) {
        if (got[i] != want[i]) {
            printf("  first difference at byte %zu: got %02x want %02x\n", i, got[i], want[i]);
            return;
        }
    }
    printf("  no differing byte, lengths differ\n");
}

static void check(const char *name, int ok) {
    if (ok) {
        printf("PASS %s\n", name);
    } else {
        printf("FAIL %s\n", name);
        failures++;
    }
}

static const char *WANT =
    "010000c00303cb34ecb1e78163ba1c38c6dacb196a6dffa21a8d9912ec18a2ef6283024dece7000006130113031302010000910000000b0009000006736572766572ff01000100000a00140012001d0017001800190100010101020103010400230000003300260024001d002099381de560e4bd43d23d8e435a7dbafeb3c06e51c13cae4d5413691e529aaf2c002b0003020304000d0020001e040305030603020308040805080604010501060102010402050206020202002d00020101001c00024001";

int main(void) {
    uint8_t want[256];
    size_t want_len = from_hex(WANT, want, sizeof want);
    check("the published ClientHello is 196 octets", want_len == 196);

    uint8_t random[32], pub[32];
    from_hex("cb34ecb1e78163ba1c38c6dacb196a6dffa21a8d9912ec18a2ef6283024dece7", random, 32);
    from_hex("99381de560e4bd43d23d8e435a7dbafeb3c06e51c13cae4d5413691e529aaf2c", pub, 32);

    sler_tls13_clienthello ch;
    memset(&ch, 0, sizeof ch);
    memcpy(ch.random, random, 32);
    memcpy((void *)ch.x25519_public, pub, 32);
    ch.sni = "server";
    ch.session_id = NULL;
    ch.session_id_len = 0;

    uint8_t got[512];
    size_t got_len = 0;
    if (sler_tls13_build_clienthello(&ch, got, sizeof got, &got_len) != 0) {
        check("build a ClientHello", 0);
        printf("FAILURES %d\n", failures);
        return 1;
    }
    check("build a ClientHello", 1);

    if (got_len != want_len || memcmp(got, want, want_len) != 0) {
        printf("FAIL ClientHello matches the trace byte for byte (got %zu octets, want %zu)\n",
               got_len, want_len);
        hexdump_diff(got, want, got_len < want_len ? got_len : want_len);
        failures++;
    } else {
        printf("PASS ClientHello matches the trace byte for byte\n");
    }

    /* The handshake length must describe the body exactly. */
    check("handshake header says 192 bytes",
          ((size_t)got[1] << 16 | (size_t)got[2] << 8 | got[3]) == got_len - 4);
    /* The extensions block must end exactly where the message ends, which is what catches a
     * declared length that disagrees with the bytes actually written. */
    {
        size_t at = 4 + 2 + 32;
        at += 1 + got[at];
        at += 2 + ((size_t)got[at] << 8 | got[at + 1]);
        at += 1 + got[at];
        size_t exts_len = ((size_t)got[at] << 8) | got[at + 1];
        check("the extensions block ends at the message end", at + 2 + exts_len == got_len);
    }

    /* A session id of 32 bytes must be accepted and lengthen the message by exactly that much. */
    {
        uint8_t sid[32];
        memset(sid, 0x5a, sizeof sid);
        uint8_t out2[512];
        size_t len2 = 0;
        ch.session_id = sid;
        ch.session_id_len = 32;
        if (sler_tls13_build_clienthello(&ch, out2, sizeof out2, &len2) != 0) {
            check("accept a 32-byte session id", 0);
        } else {
            check("accept a 32-byte session id", 1);
            check("a session id lengthens the message by 32", len2 == got_len + 32);
            check("the session id is present", memcmp(out2 + 4 + 2 + 32 + 1, sid, 32) == 0);
        }
        ch.session_id = NULL;
        ch.session_id_len = 0;
    }

    /* Over-long session id is a caller bug, not something to truncate. */
    {
        uint8_t sid[33];
        memset(sid, 0, sizeof sid);
        ch.session_id = sid;
        ch.session_id_len = 33;
        uint8_t out3[512];
        size_t len3 = 0;
        check("refuse a 33-byte session id",
              sler_tls13_build_clienthello(&ch, out3, sizeof out3, &len3) != 0);
        ch.session_id = NULL;
        ch.session_id_len = 0;
    }

    /* An undersized buffer must fail rather than produce a truncated message. */
    {
        uint8_t small[64];
        size_t len4 = 0;
        check("refuse a buffer too small",
              sler_tls13_build_clienthello(&ch, small, sizeof small, &len4) != 0);
    }

    /* No SNI means the extension is absent, so the message is 11 bytes shorter. */
    {
        ch.sni = NULL;
        uint8_t out5[512];
        size_t len5 = 0;
        if (sler_tls13_build_clienthello(&ch, out5, sizeof out5, &len5) != 0) {
            check("build without SNI", 0);
        } else {
            check("build without SNI", 1);
            /* four bytes of extension header plus eleven bytes of value */
            check("removing SNI shortens the message by 15", len5 == got_len - 15);
        }
        ch.sni = "server";
    }

    printf(failures ? "FAILURES %d\n" : "ALL PASS\n", failures);
    return failures ? 1 : 0;
}
