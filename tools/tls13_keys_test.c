/* tls13_keys_test: RFC 8448 section 3, the 1-RTT handshake key schedule reproduced.
 *
 * The trace publishes every intermediate value; the constants below were extracted from it
 * mechanically (see the generator described in the commit) rather than typed, so they cannot carry a
 * transcription error. Each derivation is checked separately, which means a failure names the step
 * that is wrong instead of only the final secret.
 *
 * The transcript hash is recomputed here from the ClientHello and ServerHello bytes the trace
 * publishes, so a wrong SHA-256 fails before any key derivation is blamed.
 */
#include <stdio.h>
#include <string.h>

#include "sler_hash.h"
#include "sler_hkdf.h"
#include "sler_tls13_keys.h"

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

static void check(const char *name, const uint8_t *got, size_t len, const char *want) {
    char hex[256];
    size_t n = 0;
    for (size_t i = 0; i < len; i++) n += (size_t)snprintf(hex + n, 3, "%02x", got[i]);
    hex[n] = 0;
    if (strcmp(hex, want) != 0) {
        printf("FAIL %s\n  got  %s\n  want %s\n", name, hex, want);
        failures++;
    } else {
        printf("PASS %s\n", name);
    }
}

static const char *CLIENT_HELLO =
    "010000c00303cb34ecb1e78163ba1c38c6dacb196a6dffa21a8d9912ec18a2ef6283024dece7000006130113031302010000910000000b0009000006736572766572ff01000100000a00140012001d0017001800190100010101020103010400230000003300260024001d002099381de560e4bd43d23d8e435a7dbafeb3c06e51c13cae4d5413691e529aaf2c002b0003020304000d0020001e040305030603020308040805080604010501060102010402050206020202002d00020101001c00024001";

static const char *SERVER_HELLO =
    "020000560303a6af06a4121860dc5e6e60249cd34c95930c8ac5cb1434dac155772ed3e2692800130100002e00330024001d0020c9828876112095fe66762bdbf7c672e156d6cc253b833df1dd69b1b04e751f0f002b00020304";

static const char *SERVER_HS_PAYLOAD =
    "080000240022000a00140012001d00170018001901000101010201030104001c00024001000000000b0001b9000001b50001b0308201ac30820115a003020102020102300d06092a864886f70d01010b0500300e310c300a06035504031303727361301e170d3136303733303031323335395a170d3236303733303031323335395a300e310c300a0603550403130372736130819f300d06092a864886f70d010101050003818d0030818902818100b4bb498f8279303d980836399b36c6988c0c68de55e1bdb826d3901a2461eafd2de49a91d015abbc9a95137ace6c1af19eaa6af98c7ced43120998e187a80ee0ccb0524b1b018c3e0b63264d449a6d38e22a5fda430846748030530ef0461c8ca9d9efbfae8ea6d1d03e2bd193eff0ab9a8002c47428a6d35a8d88d79f7f1e3f0203010001a31a301830090603551d1304023000300b0603551d0f0404030205a0300d06092a864886f70d01010b05000381810085aad2a0e5b9276b908c65f73a7267170618a54c5f8a7b337d2df7a594365417f2eae8f8a58c8f8172f9319cf36b7fd6c55b80f21a03015156726096fd335e5e67f2dbf102702e608ccae6bec1fc63a42a99be5c3eb7107c3c54e9b9eb2bd5203b1c3b84e0a8b2f759409ba3eac9d91d402dcc0cc8f8961229ac9187b42b4de100000f000084080400805a747c5d88fa9bd2e55ab085a61015b7211f824cd484145ab3ff52f1fda8477b0b7abc90db78e2d33a5c141a078653fa6bef780c5ea248eeaaa785c4f394cab6d30bbe8d4859ee511f602957b15411ac027671459e46445c9ea58c181e818e95b8c3fb0bf3278409d3be152a3da5043e063dda65cdf5aea20d53dfacd42f74f3140000209b9b141d906337fbd2cbdce71df4deda4ab42c309572cb7fffee5454b78f0718";

int main(void) {
    uint8_t ch[256], sh[256], transcript[512];
    size_t ch_len = from_hex(CLIENT_HELLO, ch, sizeof ch);
    size_t sh_len = from_hex(SERVER_HELLO, sh, sizeof sh);
    memcpy(transcript, ch, ch_len);
    memcpy(transcript + ch_len, sh, sh_len);

    uint8_t th[32];
    sler_sha256(transcript, ch_len + sh_len, th);
    check("transcript hash of CH||SH", th, 32, "860c06edc07858ee8e78f0e7428c58edd6b43f2ca3e6e95f02ed063cf0e1cad8");

    uint8_t zeros[32] = {0};
    uint8_t empty_hash[32];
    sler_sha256("", 0, empty_hash);

    uint8_t early[32];
    sler_hkdf_extract(early, zeros, 32, zeros, 32);
    check("early secret", early, 32, "33ad0a1c607ec03b09e6cd9893680ce210adf300aa1f2660e1b22e10f170f92a");

    uint8_t derived[32];
    sler_tls13_derive_secret(early, "derived", empty_hash, derived);
    check("derived secret", derived, 32, "6f2615a108c702c5678f54fc9dbab69716c076189c48250cebeac3576c3611ba");

    uint8_t ecdhe[32];
    from_hex("8bd4054fb55b9d63fdfbacf9f04b9f0d35e6d63f537563efd46272900f89492d", ecdhe, 32);
    uint8_t hs[32];
    sler_hkdf_extract(hs, derived, 32, ecdhe, 32);
    check("handshake secret", hs, 32, "1dc826e93606aa6fdc0aadc12f741b01046aa6b99f691ed221a9f0ca043fbeac");

    uint8_t c_hs[32], s_hs[32];
    sler_tls13_derive_secret(hs, "c hs traffic", th, c_hs);
    check("client handshake traffic secret", c_hs, 32, "b3eddb126e067f35a780b3abf45e2d8f3b1a950738f52e9600746a0e27a55a21");
    sler_tls13_derive_secret(hs, "s hs traffic", th, s_hs);
    check("server handshake traffic secret", s_hs, 32, "b67b7d690cc16c4e75e54213cb2d37b4e9c912bcded9105d42befd59d391ad38");

    uint8_t key[16], iv[12];
    sler_tls13_traffic_keys(s_hs, 16, 12, key, iv);
    check("server handshake key", key, 16, "3fce516009c21727d0f2e4e86ee403bc");
    check("server handshake iv", iv, 12, "5d313eb2671276ee13000b30");

    uint8_t hs_derived[32];
    sler_tls13_derive_secret(hs, "derived", empty_hash, hs_derived);
    check("derived for master", hs_derived, 32, "43de77e0c77713859a944db9db2590b53190a65b3ee2e4f12dd7a0bb7ce254b4");

    uint8_t master[32];
    sler_hkdf_extract(master, hs_derived, 32, zeros, 32);
    check("master secret", master, 32, "18df06843d13a08bf2a449844c5f8a478001bc4d4c627984d5a41da8d0402919");

    uint8_t ap_th[32];
    from_hex("9608102a0f1ccc6db6250b7b7e417b1a000eaada3daae4777a7686c9ff83df13", ap_th, 32);

    uint8_t c_ap[32], s_ap[32], ex_ap[32];
    sler_tls13_derive_secret(master, "c ap traffic", ap_th, c_ap);
    check("client app traffic secret", c_ap, 32, "9e40646ce79a7f9dc05af8889bce6552875afa0b06df0087f792ebb7c17504a5");
    sler_tls13_derive_secret(master, "s ap traffic", ap_th, s_ap);
    check("server app traffic secret", s_ap, 32, "a11af9f05531f856ad47116b45a950328204b4f44bfb6b3a4b4f1f3fcb631643");
    sler_tls13_derive_secret(master, "exp master", ap_th, ex_ap);
    check("exporter master secret", ex_ap, 32, "fe22f881176eda18eb8f44529e6792c50c9a3f89452f68d8ae311b4309d3cf50");

    /* Finished: key = HKDF-Expand-Label(secret, "finished", "", 32); verify_data = HMAC(key, hash).
     * The hash covers ClientHello..CertificateVerify -- the Finished does not authenticate itself,
     * so the last 36 octets of the server's 657-octet record are excluded. */
    uint8_t fk_info[32], finished_key[32], verify[32];
    sler_tls13_expand_label(s_hs, "finished", NULL, 0, fk_info, 32);
    check("finished key (expand label)", fk_info, 32, "008d3b66f816ea559f96b537e885c31fc068bf492c652f01f288a1d8cdc19fc8");
    sler_tls13_finished_key(s_hs, finished_key);

    uint8_t hs_payload[768], through_cv[1024], th_cv[32];
    size_t hs_len = from_hex(SERVER_HS_PAYLOAD, hs_payload, sizeof hs_payload);
    if (hs_len != 657) {
        printf("FAIL server handshake payload length: %zu\n", hs_len);
        failures++;
    }
    memcpy(through_cv, transcript, ch_len + sh_len);
    memcpy(through_cv + ch_len + sh_len, hs_payload, 621);
    sler_sha256(through_cv, ch_len + sh_len + 621, th_cv);
    sler_hmac_sha256(finished_key, 32, th_cv, 32, verify);
    check("server Finished verify_data", verify, 32, "9b9b141d906337fbd2cbdce71df4deda4ab42c309572cb7fffee5454b78f0718");

    uint8_t res_th[32], res_master[32];
    from_hex("209145a96ee8e2a122ff810047cc952684658d6049e86429426db87c54ad143d", res_th, 32);
    sler_tls13_derive_secret(master, "res master", res_th, res_master);
    check("resumption master secret", res_master, 32, "7df235f2031d2a051287d02b0241b0bfdaf86cc856231f2d5aba46c434ec196c");

    printf(failures ? "FAILURES %d\n" : "ALL PASS\n", failures);
    return failures ? 1 : 0;
}
