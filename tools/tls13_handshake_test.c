/* tls13_handshake_test: the whole 1-RTT handshake, replayed against RFC 8448.
 *
 * The driver is fed the server's recorded bytes -- its ServerHello record and then its encrypted
 * flight of EncryptedExtensions, Certificate, CertificateVerify and Finished -- and is asked to
 * produce the client's side. Because the trace publishes the client's private key and random, the
 * expected output is not "a plausible handshake": it is the trace's own ClientHello record and its
 * own Finished record, byte for byte.
 *
 * That single comparison covers almost everything at once. A ClientHello that differs by one byte
 * changes the transcript, which changes every derived secret, which changes the Finished -- so the
 * 58-octet match at the end proves the message construction, the transcript, HKDF-Extract-Label, the
 * X25519 shared secret, the key schedule, the record layer's nonce and AAD, and the Finished MAC.
 *
 * The intermediate properties are asserted too, so a failure points at a layer instead of only
 * saying the bytes differ.
 */
#include <stdio.h>
#include <string.h>

#include "sler_tls13_handshake.h"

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

static const char *CLIENT_CH_RECORD = "16030100c4010000c00303cb34ecb1e78163ba1c38c6dacb196a6dffa21a8d9912ec18a2ef6283024dece7000006130113031302010000910000000b0009000006736572766572ff01000100000a00140012001d0017001800190100010101020103010400230000003300260024001d002099381de560e4bd43d23d8e435a7dbafeb3c06e51c13cae4d5413691e529aaf2c002b0003020304000d0020001e040305030603020308040805080604010501060102010402050206020202002d00020101001c00024001";
static const char *CLIENT_FIN_RECORD = "170303003575ec4dc238cce60b298044a71e219c56cc77b0517fe9b93c7a4bfc44d87f38f80338ac98fc46deb384bd1caeacab6867d726c40546";
static const char *SERVER_SH_RECORD = "160303005a020000560303a6af06a4121860dc5e6e60249cd34c95930c8ac5cb1434dac155772ed3e2692800130100002e00330024001d0020c9828876112095fe66762bdbf7c672e156d6cc253b833df1dd69b1b04e751f0f002b00020304";
static const char *SERVER_FLIGHT_RECORD = "17030302a2d1ff334a56f5bff6594a07cc87b580233f500f45e489e7f33af35edf7869fcf40aa40aa2b8ea73f848a7ca07612ef9f945cb960b4068905123ea78b111b429ba9191cd05d2a389280f526134aadc7fc78c4b729df828b5ecf7b13bd9aefb0e57f271585b8ea9bb355c7c79020716cfb9b1183ef3ab20e37d57a6b9d7477609aee6e122a4cf51427325250c7d0e509289444c9b3a648f1d71035d2ed65b0e3cdd0cbae8bf2d0b227812cbb360987255cc744110c453baa4fcd610928d809810e4b7ed1a8fd991f06aa6248204797e36a6a73b70a2559c09ead686945ba246ab66e5edd8044b4c6de3fcf2a89441ac66272fd8fb330ef8190579b3684596c960bd596eea520a56a8d650f563aad27409960dca63d3e688611ea5e22f4415cf9538d51a200c27034272968a264ed6540c84838d89f72c24461aad6d26f59ecaba9acbbb317b66d902f4f292a36ac1b639c637ce343117b659622245317b49eeda0c6258f100d7d961ffb138647e92ea330faeea6dfa31c7a84dc3bd7e1b7a6c7178af36879018e3f252107f243d243dc7339d5684c8b0378bf30244da8c87c843f5e56eb4c5e8280a2b48052cf93b16499a66db7cca71e4599426f7d461e66f99882bd89fc50800becca62d6c74116dbd2972fda1fa80f85df881edbe5a37668936b335583b599186dc5c6918a396fa48a181d6b6fa4f9d62d513afbb992f2b992f67f8afe67f76913fa388cb5630c8ca01e0c65d11c66a1e2ac4c85977b7c7a6999bbf10dc35ae69f5515614636c0b9b68c19ed2e31c0b3b66763038ebba42f3b38edc0399f3a9f23faa63978c317fc9fa66a73f60f0504de93b5b845e275592c12335ee340bbc4fddd502784016e4b3be7ef04dda49f4b440a30cb5d2af939828fd4ae3794e44f94df5a631ede42c1719bfdabf0253fe5175be898e750edc53370d2b";

int main(void) {
    uint8_t want_ch[256], want_fin[128], sh[128], flight[768];
    size_t want_ch_len = from_hex(CLIENT_CH_RECORD, want_ch, sizeof want_ch);
    size_t want_fin_len = from_hex(CLIENT_FIN_RECORD, want_fin, sizeof want_fin);
    size_t sh_len = from_hex(SERVER_SH_RECORD, sh, sizeof sh);
    size_t flight_len = from_hex(SERVER_FLIGHT_RECORD, flight, sizeof flight);

    check("the trace's ClientHello record is 201 octets", want_ch_len == 201);
    check("the trace's Finished record is 58 octets", want_fin_len == 58);
    check("the trace's ServerHello record is 95 octets", sh_len == 95);
    check("the trace's server flight is 679 octets", flight_len == 679);

    /* The server's bytes, concatenated in the order a client receives them. */
    uint8_t input[1024];
    memcpy(input, sh, sh_len);
    memcpy(input + sh_len, flight, flight_len);
    size_t input_len = sh_len + flight_len;

    uint8_t random[32], priv[32];
    from_hex("cb34ecb1e78163ba1c38c6dacb196a6dffa21a8d9912ec18a2ef6283024dece7", random, 32);
    from_hex("49af42ba7f7994852d713ef2784bcbcaa7911de26adc5642cb634540e7ea5005", priv, 32);

    uint8_t out[1024];
    sler_tls13_mem_io mem = {out, sizeof out, 0, input, input_len, 0};
    sler_tls13_io io;
    sler_tls13_mem_io_init(&io, &mem);

    sler_tls13_session sess;
    int rc = sler_tls13_client_handshake(&io, "server", random, priv, &sess);
    size_t out_len = mem.out_len;
    check("the handshake completes", rc == 0);
    if (rc != 0) {
        printf("  result code %d\n", rc);
        printf(failures ? "FAILURES %d\n" : "ALL PASS\n", failures);
        return 1;
    }

    check("negotiated TLS_AES_128_GCM_SHA256", sess.cipher_suite == 0x1301);
    check("the server's certificate was parsed", sess.cert_der && sess.cert_der_len > 0);

    /* The client's byte stream must be exactly the trace's two records. */
    check("the client wrote 201 + 58 octets", out_len == want_ch_len + want_fin_len);
    if (out_len == want_ch_len + want_fin_len) {
        check("the ClientHello record matches the trace byte for byte",
              memcmp(out, want_ch, want_ch_len) == 0);
        check("the Finished record matches the trace byte for byte",
              memcmp(out + want_ch_len, want_fin, want_fin_len) == 0);
    }

    /* The application secrets must be the trace's, which checks the derivation past the handshake. */
    {
        uint8_t want[32];
        from_hex("9e40646ce79a7f9dc05af8889bce6552875afa0b06df0087f792ebb7c17504a5", want, 32);
        check("client application traffic secret matches",
              memcmp(sess.client_app_secret, want, 32) == 0);
        from_hex("a11af9f05531f856ad47116b45a950328204b4f44bfb6b3a4b4f1f3fcb631643", want, 32);
        check("server application traffic secret matches",
              memcmp(sess.server_app_secret, want, 32) == 0);
    }

    /* A corrupted server flight must not complete. */
    {
        uint8_t broken[1024];
        memcpy(broken, input, input_len);
        broken[sh_len + 200] ^= 0x01;          /* inside the encrypted flight */
        uint8_t out2[1024];
        sler_tls13_mem_io mem2 = {out2, sizeof out2, 0, broken, input_len, 0};
        sler_tls13_io io2;
        sler_tls13_mem_io_init(&io2, &mem2);
        sler_tls13_session s2;
        check("a corrupted server flight is rejected",
              sler_tls13_client_handshake(&io2, "server", random, priv, &s2) != 0);
    }

    /* A different server name changes the ClientHello, and therefore the transcript: the Finished
     * can no longer match, so the handshake must fail rather than continue with stale keys. */
    {
        uint8_t out3[1024];
        sler_tls13_mem_io mem3 = {out3, sizeof out3, 0, input, input_len, 0};
        sler_tls13_io io3;
        sler_tls13_mem_io_init(&io3, &mem3);
        sler_tls13_session s3;
        check("a different SNI cannot complete the same handshake",
              sler_tls13_client_handshake(&io3, "example.com", random, priv, &s3) != 0);
    }

    printf(failures ? "FAILURES %d\n" : "ALL PASS\n", failures);
    return failures ? 1 : 0;
}
