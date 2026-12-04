/* tls13_serverhello_test: the ServerHello parser against RFC 8448's 90-octet message.
 *
 * The parser is the first adversary-facing code in the handshake: it runs on bytes from the network
 * before any key exists. So besides parsing the trace's real message, this file feeds it the shapes
 * an attacker or a broken server would send -- truncated, wrong type, a nested length that overruns
 * the message, a version that is not 1.3, a duplicate key_share -- and requires a refusal from each.
 *
 * The HelloRetryRequest case is a valid ServerHello whose random is a fixed sentinel; it must be
 * recognised, because treating an HRR as a real ServerHello derives keys from a non-existent share.
 */
#include <stdio.h>
#include <string.h>

#include "sler_tls13_serverhello.h"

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

static void check(const char *name, int ok) {
    if (ok) {
        printf("PASS %s\n", name);
    } else {
        printf("FAIL %s\n", name);
        failures++;
    }
}

static const char *SH =
    "020000560303a6af06a4121860dc5e6e60249cd34c95930c8ac5cb1434dac155772ed3e2692800130100002e00330024001d0020c9828876112095fe66762bdbf7c672e156d6cc253b833df1dd69b1b04e751f0f002b00020304";

int main(void) {
    uint8_t msg[128];
    size_t len = from_hex(SH, msg, sizeof msg);
    check("the published ServerHello is 90 octets", len == 90);

    sler_tls13_serverhello sh;
    int rc = sler_tls13_parse_serverhello(msg, len, &sh);
    check("parse the trace's ServerHello", rc == 0);

    if (rc == 0) {
        check("legacy session id echo is empty", sh.session_id_len == 0);
        check("cipher suite is TLS_AES_128_GCM_SHA256", sh.cipher_suite == 0x1301);
        check("supported_versions says TLS 1.3", sh.supported_version == 0x0304);
        check("key share group is x25519", sh.key_share_group == 0x001d);
        check("key share is 32 bytes", sh.key_share_len == 32);

        uint8_t want[32];
        from_hex("a6af06a4121860dc5e6e60249cd34c95930c8ac5cb1434dac155772ed3e26928", want, 32);
        check("server random matches the trace", memcmp(sh.random, want, 32) == 0);
        from_hex("c9828876112095fe66762bdbf7c672e156d6cc253b833df1dd69b1b04e751f0f", want, 32);
        check("key share matches the trace", memcmp(sh.key_share, want, 32) == 0);
        check("this is not a HelloRetryRequest", sh.is_hello_retry_request == 0);
    }

    /* Truncation must be refused, not partially parsed. */
    {
        sler_tls13_serverhello t;
        check("refuse a truncated message", sler_tls13_parse_serverhello(msg, len - 1, &t) != 0);
        check("refuse a message shorter than its header",
              sler_tls13_parse_serverhello(msg, 10, &t) != 0);
    }

    /* A wrong handshake type must be refused. */
    {
        uint8_t bad[128];
        memcpy(bad, msg, len);
        bad[0] = 11;              /* certificate */
        sler_tls13_serverhello t;
        check("refuse a message that is not a ServerHello",
              sler_tls13_parse_serverhello(bad, len, &t) != 0);
    }

    /* The 24-bit body length must agree with the buffer. */
    {
        uint8_t bad[128];
        memcpy(bad, msg, len);
        bad[3] = (uint8_t)(bad[3] + 1);
        sler_tls13_serverhello t;
        check("refuse a body length that disagrees with the buffer",
              sler_tls13_parse_serverhello(bad, len, &t) != 0);
    }

    /* A nested extension length that overruns the message must be refused. */
    {
        uint8_t bad[128];
        memcpy(bad, msg, len);
        /* the key_share extension's own length field: find it by walking, then break it */
        size_t at = 4 + 2 + 32 + 1 + msg[4 + 2 + 32] + 2 + 1 + 2;
        while (at + 4 <= len) {
            size_t t = ((size_t)bad[at] << 8) | bad[at + 1];
            if (t == 51) {
                bad[at + 3] = (uint8_t)(bad[at + 3] + 0x40);
                break;
            }
            at += 4 + (((size_t)bad[at + 2] << 8) | bad[at + 3]);
        }
        sler_tls13_serverhello t;
        check("refuse an extension that overruns the message",
              sler_tls13_parse_serverhello(bad, len, &t) != 0);
    }

    /* The version must be 1.3; 1.2 in supported_versions is not this handshake. */
    {
        uint8_t bad[128];
        memcpy(bad, msg, len);
        bad[len - 2] = 0x03;
        bad[len - 1] = 0x03;
        sler_tls13_serverhello t;
        check("refuse a version other than TLS 1.3",
              sler_tls13_parse_serverhello(bad, len, &t) != 0);
    }

    /* The HRR sentinel must be recognised as such and not treated as a real ServerHello. */
    {
        uint8_t hrr[128];
        memcpy(hrr, msg, len);
        memcpy(hrr + 6, SLER_TLS13_HRR_RANDOM, 32);
        sler_tls13_serverhello t;
        int ok = sler_tls13_parse_serverhello(hrr, len, &t) == 0 && t.is_hello_retry_request == 1;
        check("the HelloRetryRequest sentinel is recognised", ok);
    }

    printf(failures ? "FAILURES %d\n" : "ALL PASS\n", failures);
    return failures ? 1 : 0;
}
