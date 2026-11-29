/* hrp_b64decode -- port of gateway/hosted_room_peer.py:_b64decode.
 *
 * Python:  base64.urlsafe_b64decode(value + "=" * (-len(value) % 4)), any failure -> HostedRoomGrantError.
 *
 * urlsafe: '-' maps to '+', '_' to '/'. Padding is added to a multiple of four. Python's decoder (binascii)
 * raises on characters outside the alphabet and on bad padding, so those must fail here too rather than silently
 * decoding a prefix -- a grant token that half-decodes is worse than one that is rejected.
 * Returns the number of bytes written, or -1 on invalid input. Output is capped by cap; -1 is also returned if
 * the decoded size would exceed it, which the caller must treat as invalid rather than truncate.
 */
#include <stddef.h>
#include <string.h>

static int b64val(char c) {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+' || c == '-') return 62;      /* urlsafe '-' accepted like '+' */
    if (c == '/' || c == '_') return 63;      /* urlsafe '_' accepted like '/' */
    return -1;
}

long hrp_b64decode(const char *value, unsigned char *out, size_t cap) {
    if (!value) return -1;
    /* Three behaviours measured against base64.urlsafe_b64decode, none of which are the textbook decoder:
     *  1. padding is appended using the RAW length BEFORE any cleaning, so "a b" (len 3) becomes "a b=" and then
     *     fails -- the space is harmless in a correctly-sized string and fatal in a padded one;
     *  2. characters outside the alphabet are DISCARDED, not rejected: "!!!!" decodes to b"";
     *  3. a remainder that is all '=' after the final complete group is ignored: "aGk===" -> b"hi".
     * Reproduced rather than tidied: a grant token that decodes differently from Python's is one that verifies on
     * one side and not the other.
     */
    size_t raw = strlen(value);
    size_t pad = (4 - (raw % 4)) % 4;
    char buf[4200];
    size_t n = 0;
    for (size_t i = 0; i < raw + pad; i++) {
        char c = (i < raw) ? value[i] : '=';
        int alphabet = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                       (c >= '0' && c <= '9') || c == '+' || c == '-' || c == '/' || c == '_';
        if (!alphabet && c != '=') continue;
        if (n + 1 >= sizeof buf) return -1;
        buf[n++] = c;
    }
    size_t full = n - (n % 4);
    size_t o = 0;
    for (size_t i = 0; i < full; i += 4) {
        int v[4];
        int pads = 0;
        for (int j = 0; j < 4; j++) {
            char c = buf[i + (size_t)j];
            if (c == '=') { v[j] = 0; pads++; }
            else {
                if (pads) return -1;                 /* data after padding within a group */
                v[j] = b64val(c);
                if (v[j] < 0) return -1;
            }
        }
        if (pads == 4) continue;                     /* a group of pure padding contributes nothing */
        if (pads == 3) return -1;
        if (o + 3 > cap) return -1;
        out[o++] = (unsigned char)((v[0] << 2) | (v[1] >> 4));
        if (pads < 2) out[o++] = (unsigned char)(((v[1] & 0x0F) << 4) | (v[2] >> 2));
        if (pads < 1) out[o++] = (unsigned char)(((v[2] & 0x03) << 6) | v[3]);
    }
    for (size_t i = full; i < n; i++) {              /* remainder must be pure padding */
        if (buf[i] != '=') return -1;
    }
    return (long)o;
}

/* hrp_is_digest -- port of gateway/hosted_room_peer.py:_digest's validation (_DIGEST_RE = ^[0-9a-f]{64}$).
 *
 * Lowercase hex only and exactly 64 characters: "ABCD..." and 63/65 characters are all rejected, and so is
 * anything with a trailing newline (Python uses fullmatch, so the whole string must be the digest -- a "$" that
 * also accepted a trailing newline would let a copied line slip through with its terminator).
 */
#include <string.h>

int hrp_is_digest(const char *value) {
    if (!value) return 0;
    size_t n = strlen(value);
    if (n != 64) return 0;
    for (size_t i = 0; i < n; i++) {
        char c = value[i];
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return 0;
    }
    return 1;
}
