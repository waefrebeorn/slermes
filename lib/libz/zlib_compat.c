/* zlib-compatible DEFLATE decoding and gzip file access, in C11.
 *
 * What this replaces: zlib1.dll, imported for eight symbols. What it does not do yet: compress.
 * gzwrite buffers the payload and writes it as a gzip stream made of stored (uncompressed) DEFLATE
 * blocks, which every reader accepts -- the archive works, it is just bigger than zlib would make
 * it. That is a deliberate, stated trade: the read path (HTTP content-encoding, archive restore) is
 * the path that had to be exactly right, and a stored-block writer cannot corrupt anything.
 *
 * inflate() decodes the whole stream on the call that supplies it: every call site in this tree
 * hands over a complete body or a complete file, so resumable mid-stream decoding would be code
 * without a caller. If a future caller streams chunks, this returns Z_BUF_ERROR rather than quietly
 * producing a truncated result.
 */

#include "zlib.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define Z_WINDOW 32768

/* ---------------------------------------------------------------- checksums */

static uLong crc_table[256];
static int crc_ready;

static void crc_init(void) {
    if (crc_ready) return;
    for (uLong n = 0; n < 256; n++) {
        uLong c = n;
        for (int k = 0; k < 8; k++) c = (c & 1) ? (0xedb88320UL ^ (c >> 1)) : (c >> 1);
        crc_table[n] = c;
    }
    crc_ready = 1;
}

uLong crc32(uLong crc, const Bytef *buf, uInt len) {
    crc_init();
    uLong c = crc ^ 0xffffffffUL;
    for (uInt n = 0; n < len; n++) c = crc_table[(c ^ buf[n]) & 0xff] ^ (c >> 8);
    return c ^ 0xffffffffUL;
}

static uLong adler32_of(const unsigned char *p, size_t n) {
    uLong a = 1, b = 0;
    for (size_t i = 0; i < n; i++) {
        a = (a + p[i]) % 65521;
        b = (b + a) % 65521;
    }
    return (b << 16) | a;
}

/* ---------------------------------------------------------------- huffman */

struct huff {
    short count[16];
    short symbol[288];
};

static int huff_build(struct huff *h, const short *length, int n) {
    short offs[16];
    for (int len = 0; len < 16; len++) h->count[len] = 0;
    for (int i = 0; i < n; i++) h->count[length[i]]++;
    if (h->count[0] == n) return 0;             /* no symbols: complete but empty */
    int left = 1;
    for (int len = 1; len < 16; len++) {
        left <<= 1;
        left -= h->count[len];
        if (left < 0) return left;              /* over-subscribed */
    }
    offs[1] = 0;
    for (int len = 1; len < 15; len++) offs[len + 1] = offs[len] + h->count[len];
    for (int i = 0; i < n; i++) {
        if (length[i] != 0) h->symbol[offs[length[i]]++] = (short)i;
    }
    return left;                                /* 0 = complete */
}

/* ---------------------------------------------------------------- decode state */

struct internal_state {
    unsigned char *in;      /* compressed buffer (owned) */
    size_t inlen, incap;
    size_t inpos;
    unsigned bitbuf;
    int bitcnt;

    unsigned char *out;     /* decompressed result (owned) */
    size_t outlen, outcap;
    size_t outpos;          /* how much inflate() has handed to the caller */
    int decoded;
    int failed;
    int wrap;               /* 0 raw, 1 zlib, 2 gzip */
    uLong adler;
    uLong crc;
};

static void put_out(struct internal_state *s, unsigned char c) {
    if (s->outlen == s->outcap) {
        size_t cap = s->outcap ? s->outcap * 2 : 65536;
        unsigned char *p = realloc(s->out, cap);
        if (!p) { s->failed = Z_MEM_ERROR; return; }
        s->out = p;
        s->outcap = cap;
    }
    s->out[s->outlen++] = c;
}

/* ---------------------------------------------------------------- bit input */

struct bitin {
    const unsigned char *data;
    size_t len, pos;
    unsigned buf;
    int cnt;
    int eof;
};

static int need_bits(struct bitin *b, int n) {
    while (b->cnt < n) {
        if (b->pos >= b->len) { b->eof = 1; return 0; }
        b->buf |= (unsigned)b->data[b->pos++] << b->cnt;
        b->cnt += 8;
    }
    return 1;
}

static unsigned take_bits(struct bitin *b, int n) {
    if (!need_bits(b, n)) return 0;
    unsigned v = b->buf & ((1u << n) - 1u);
    b->buf >>= n;
    b->cnt -= n;
    return v;
}

static int decode_sym(struct bitin *b, const struct huff *h) {
    int code = 0, first = 0, index = 0;
    for (int len = 1; len < 16; len++) {
        if (!need_bits(b, 1)) return -1;
        code |= (int)take_bits(b, 1);
        int count = h->count[len];
        if (code - count < first) return h->symbol[index + (code - first)];
        index += count;
        first += count;
        first <<= 1;
        code <<= 1;
    }
    return -1;
}

/* ---------------------------------------------------------------- block decode */

static int decode_all(struct internal_state *s, int wrap) {
    struct bitin b = { s->in, s->inlen, s->inpos, 0, 0, 0 };

    if (wrap == 1) {                  /* zlib header: 2 bytes, deflate, adler at the end */
        if (s->inlen < 2) return Z_DATA_ERROR;
        unsigned cmf = s->in[0], flg = s->in[1];
        if ((cmf & 0x0f) != Z_DEFLATED) return Z_DATA_ERROR;
        if (((cmf << 8) | flg) % 31 != 0) return Z_DATA_ERROR;
        b.pos = 2;
    } else if (wrap == 2) {           /* gzip: magic, flags, optional fields, deflate, crc+isize */
        if (s->inlen < 18) return Z_DATA_ERROR;
        if (s->in[0] != 0x1f || s->in[1] != 0x8b) return Z_DATA_ERROR;
        if (s->in[2] != 8) return Z_DATA_ERROR;
        unsigned flg = s->in[3];
        size_t p = 10;
        if (flg & 4) { if (p + 2 > s->inlen) return Z_DATA_ERROR; unsigned xlen = s->in[p] | (s->in[p + 1] << 8); p += 2 + xlen; }
        if (flg & 8) { while (p < s->inlen && s->in[p]) p++; p++; }
        if (flg & 16) { while (p < s->inlen && s->in[p]) p++; p++; }
        if (flg & 2) p += 2;
        if (p >= s->inlen) return Z_DATA_ERROR;
        b.pos = p;
    }

    struct huff lit, dist;
    int fixed_built = 0;

    for (;;) {
        if (!need_bits(&b, 3)) return Z_DATA_ERROR;
        int last = (int)take_bits(&b, 1);
        int type = (int)take_bits(&b, 2);

        if (type == 0) {                       /* stored */
            b.buf = 0;
            b.cnt = 0;
            if (b.pos + 4 > b.len) return Z_DATA_ERROR;
            unsigned len = b.data[b.pos] | (b.data[b.pos + 1] << 8);
            unsigned nlen = b.data[b.pos + 2] | (b.data[b.pos + 3] << 8);
            b.pos += 4;
            if ((len ^ 0xffffu) != nlen) return Z_DATA_ERROR;
            if (b.pos + len > b.len) return Z_DATA_ERROR;
            for (unsigned i = 0; i < len; i++) put_out(s, b.data[b.pos + i]);
            b.pos += len;
            if (s->failed) return s->failed;
            if (last) break;
            continue;
        }

        if (type == 1) {                       /* fixed huffman */
            if (!fixed_built) {
                short lengths[288];
                for (int i = 0; i < 144; i++) lengths[i] = 8;
                for (int i = 144; i < 256; i++) lengths[i] = 9;
                for (int i = 256; i < 280; i++) lengths[i] = 7;
                for (int i = 280; i < 288; i++) lengths[i] = 8;
                huff_build(&lit, lengths, 288);
                short dl[30];
                for (int i = 0; i < 30; i++) dl[i] = 5;
                huff_build(&dist, dl, 30);
                fixed_built = 1;
            }
        } else if (type == 2) {                /* dynamic huffman */
            int hlit = (int)take_bits(&b, 5) + 257;
            int hdist = (int)take_bits(&b, 5) + 1;
            int hclen = (int)take_bits(&b, 4) + 4;
            if (hlit > 286 || hdist > 30) return Z_DATA_ERROR;
            static const short order[19] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };
            short clen[19];
            memset(clen, 0, sizeof clen);
            for (int i = 0; i < hclen; i++) clen[order[i]] = (short)take_bits(&b, 3);
            struct huff cl;
            if (huff_build(&cl, clen, 19) != 0) return Z_DATA_ERROR;

            short lengths[320];
            memset(lengths, 0, sizeof lengths);
            int n = 0;
            while (n < hlit + hdist) {
                int sym = decode_sym(&b, &cl);
                if (sym < 0) return Z_DATA_ERROR;
                if (sym < 16) {
                    lengths[n++] = (short)sym;
                } else if (sym == 16) {
                    if (n == 0) return Z_DATA_ERROR;
                    short prev = lengths[n - 1];
                    int rep = 3 + (int)take_bits(&b, 2);
                    while (rep-- > 0 && n < hlit + hdist) lengths[n++] = prev;
                } else if (sym == 17) {
                    int rep = 3 + (int)take_bits(&b, 3);
                    while (rep-- > 0 && n < hlit + hdist) lengths[n++] = 0;
                } else {
                    int rep = 11 + (int)take_bits(&b, 7);
                    while (rep-- > 0 && n < hlit + hdist) lengths[n++] = 0;
                }
            }
            if (huff_build(&lit, lengths, hlit) != 0) return Z_DATA_ERROR;
            if (huff_build(&dist, lengths + hlit, hdist) != 0) return Z_DATA_ERROR;
        } else {
            return Z_DATA_ERROR;
        }

        /* codes */
        static const short lbase[29] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31,
                                         35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 };
        static const short lext[29] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2,
                                        3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
        static const short dbase[30] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193,
                                         257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145,
                                         8193, 12289, 16385, 24577 };
        static const short dext[30] = { 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6,
                                        7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13 };
        for (;;) {
            int sym = decode_sym(&b, &lit);
            if (sym < 0) return Z_DATA_ERROR;
            if (sym < 256) {
                put_out(s, (unsigned char)sym);
                if (s->failed) return s->failed;
                continue;
            }
            if (sym == 256) break;
            sym -= 257;
            if (sym >= 29) return Z_DATA_ERROR;
            int length = lbase[sym] + (int)take_bits(&b, lext[sym]);
            int dsym = decode_sym(&b, &dist);
            if (dsym < 0 || dsym >= 30) return Z_DATA_ERROR;
            int d = dbase[dsym] + (int)take_bits(&b, dext[dsym]);
            if ((size_t)d > s->outlen) return Z_DATA_ERROR;
            size_t from = s->outlen - (size_t)d;
            for (int i = 0; i < length; i++) {
                put_out(s, s->out[from + (size_t)i]);
                if (s->failed) return s->failed;
            }
        }
        if (last) break;
    }

    if (wrap == 2) {
        if (b.pos + 8 > b.len) return Z_DATA_ERROR;
        uLong want_crc = (uLong)b.data[b.pos] | ((uLong)b.data[b.pos + 1] << 8) |
                         ((uLong)b.data[b.pos + 2] << 16) | ((uLong)b.data[b.pos + 3] << 24);
        uLong isize = (uLong)b.data[b.pos + 4] | ((uLong)b.data[b.pos + 5] << 8) |
                      ((uLong)b.data[b.pos + 6] << 16) | ((uLong)b.data[b.pos + 7] << 24);
        uLong got = crc32(0, s->out, (uInt)s->outlen);
        if (got != want_crc) return Z_DATA_ERROR;
        if ((isize & 0xffffffffUL) != (uLong)(s->outlen & 0xffffffffUL)) return Z_DATA_ERROR;
    } else if (wrap == 1) {
        if (b.pos + 4 > b.len) return Z_DATA_ERROR;
        uLong want = ((uLong)b.data[b.pos] << 24) | ((uLong)b.data[b.pos + 1] << 16) |
                     ((uLong)b.data[b.pos + 2] << 8) | (uLong)b.data[b.pos + 3];
        if (adler32_of(s->out, s->outlen) != want) return Z_DATA_ERROR;
    }
    return Z_OK;
}

/* ---------------------------------------------------------------- inflate API */

int inflateInit2_(z_stream *strm, int windowBits, const char *version, int stream_size) {
    (void)version;
    (void)stream_size;
    if (!strm) return Z_STREAM_ERROR;
    struct internal_state *s = calloc(1, sizeof *s);
    if (!s) return Z_MEM_ERROR;
    /* windowBits > 15 means a wrapper was requested on top: +32 (47) is gzip-or-zlib, +16 (31) is
     * gzip. The magnitude is what has to land in 8..15 -- validating the raw value rejected every
     * wrapped stream, which is every stream the tree actually passes. */
    int mag;
    if (windowBits < 0) { s->wrap = 0; mag = -windowBits; }
    else if (windowBits >= 40) { s->wrap = 2; mag = windowBits - 32; }   /* 47: gzip or zlib */
    else if (windowBits >= 24) { s->wrap = 2; mag = windowBits - 16; }   /* 31: gzip only */
    else { s->wrap = 1; mag = windowBits; }
    if (mag < 8 || mag > 15) { free(s); return Z_STREAM_ERROR; }
    strm->state = s;
    strm->msg = NULL;
    strm->total_in = 0;
    strm->total_out = 0;
    return Z_OK;
}

int inflate(z_stream *strm, int flush) {
    (void)flush;
    if (!strm || !strm->state) return Z_STREAM_ERROR;
    struct internal_state *s = strm->state;

    if (!s->decoded) {
        if (!s->in && strm->next_in && strm->avail_in) {
            s->in = malloc(strm->avail_in);
            if (!s->in) return Z_MEM_ERROR;
            s->incap = strm->avail_in;
            memcpy(s->in, strm->next_in, strm->avail_in);
            s->inlen = strm->avail_in;
            s->inpos = 0;
            strm->total_in = strm->avail_in;
            strm->next_in += strm->avail_in;
            strm->avail_in = 0;
        }
        if (!s->in) return Z_BUF_ERROR;

        int wrap = s->wrap;
        if (wrap == 2 && s->inlen >= 2 && !(s->in[0] == 0x1f && s->in[1] == 0x8b)) wrap = 1;
        int rc = decode_all(s, wrap);
        if (rc != Z_OK) { s->failed = rc; return rc; }
        s->decoded = 1;
    }

    size_t remaining = s->outlen - s->outpos;
    size_t take = remaining < strm->avail_out ? remaining : strm->avail_out;
    if (take) {
        memcpy(strm->next_out, s->out + s->outpos, take);
        strm->next_out += take;
        strm->avail_out -= (uInt)take;
        strm->total_out += take;
        s->outpos += take;
    }
    if (s->outpos >= s->outlen) return Z_STREAM_END;
    return Z_OK;
}

int inflateEnd(z_stream *strm) {
    if (!strm || !strm->state) return Z_STREAM_ERROR;
    struct internal_state *s = strm->state;
    free(s->in);
    free(s->out);
    free(s);
    strm->state = NULL;
    return Z_OK;
}

int uncompress(Bytef *dest, uLong *destLen, const Bytef *source, uLong sourceLen) {
    z_stream zs;
    memset(&zs, 0, sizeof zs);
    if (inflateInit2_(&zs, MAX_WBITS + 32, ZLIB_VERSION, (int)sizeof zs) != Z_OK) return Z_MEM_ERROR;
    zs.next_in = source;
    zs.avail_in = (uInt)sourceLen;
    zs.next_out = dest;
    zs.avail_out = (uInt)*destLen;
    int rc = inflate(&zs, Z_FINISH);
    *destLen = zs.total_out;
    inflateEnd(&zs);
    return rc == Z_STREAM_END ? Z_OK : rc;
}

/* ---------------------------------------------------------------- gz file API */

struct gzstate {
    FILE *f;
    int writing;
    int eof;
    unsigned char *data;      /* read: decompressed; write: buffered payload */
    size_t len, cap, pos;
};

static int gz_push(struct gzstate *g, const void *buf, size_t n) {
    if (g->len + n > g->cap) {
        size_t cap = g->cap ? g->cap : 65536;
        while (cap < g->len + n) cap *= 2;
        unsigned char *p = realloc(g->data, cap);
        if (!p) return -1;
        g->data = p;
        g->cap = cap;
    }
    memcpy(g->data + g->len, buf, n);
    g->len += n;
    return 0;
}

static void put_le32(unsigned char *p, unsigned long v) {
    p[0] = (unsigned char)(v & 0xff);
    p[1] = (unsigned char)((v >> 8) & 0xff);
    p[2] = (unsigned char)((v >> 16) & 0xff);
    p[3] = (unsigned char)((v >> 24) & 0xff);
}

/* Stored-block gzip: header, blocks of at most 65535 literal bytes, CRC and length trailer. */
static int gz_write_stream(FILE *f, const unsigned char *data, size_t n) {
    static const unsigned char hdr[10] = { 0x1f, 0x8b, 8, 0, 0, 0, 0, 0, 0, 0xff };
    if (fwrite(hdr, 1, sizeof hdr, f) != sizeof hdr) return -1;
    size_t at = 0;
    do {
        size_t chunk = n - at;
        if (chunk > 65535) chunk = 65535;
        int last = (at + chunk >= n) ? 1 : 0;
        unsigned char bh[5];
        bh[0] = (unsigned char)(last ? 1 : 0);   /* BFINAL, BTYPE=00 */
        unsigned len = (unsigned)chunk;
        unsigned nlen = (~len) & 0xffffu;
        bh[1] = (unsigned char)(len & 0xff);
        bh[2] = (unsigned char)((len >> 8) & 0xff);
        bh[3] = (unsigned char)(nlen & 0xff);
        bh[4] = (unsigned char)((nlen >> 8) & 0xff);
        if (fwrite(bh, 1, sizeof bh, f) != sizeof bh) return -1;
        if (chunk && fwrite(data + at, 1, chunk, f) != chunk) return -1;
        at += chunk;
    } while (at < n);
    unsigned char tr[8];
    put_le32(tr, crc32(0, data, (uInt)n));
    put_le32(tr + 4, (unsigned long)(n & 0xffffffffu));
    if (fwrite(tr, 1, sizeof tr, f) != sizeof tr) return -1;
    return 0;
}

gzFile gzopen(const char *path, const char *mode) {
    if (!path || !mode) return NULL;
    int writing = (mode[0] == 'w' || mode[0] == 'a');
    struct gzstate *g = calloc(1, sizeof *g);
    if (!g) return NULL;
    g->f = fopen(path, writing ? "wb" : "rb");
    if (!g->f) { free(g); return NULL; }
    g->writing = writing;
    if (!writing) {
        if (fseek(g->f, 0, SEEK_END) != 0) { fclose(g->f); free(g); return NULL; }
        long sz = ftell(g->f);
        if (sz < 0) { fclose(g->f); free(g); return NULL; }
        rewind(g->f);
        unsigned char *raw = malloc((size_t)sz ? (size_t)sz : 1);
        if (!raw) { fclose(g->f); free(g); return NULL; }
        size_t got = fread(raw, 1, (size_t)sz, g->f);
        fclose(g->f);
        g->f = NULL;

        z_stream zs;
        memset(&zs, 0, sizeof zs);
        inflateInit2_(&zs, MAX_WBITS + 32, ZLIB_VERSION, (int)sizeof zs);
        zs.next_in = raw;
        zs.avail_in = (uInt)got;
        size_t cap = 1 << 16;
        unsigned char *out = malloc(cap);
        int rc = Z_OK;
        size_t used = 0;
        while (out && rc != Z_STREAM_END) {
            if (used == cap) {
                cap *= 2;
                unsigned char *p = realloc(out, cap);
                if (!p) { free(out); out = NULL; break; }
                out = p;
            }
            zs.next_out = out + used;
            zs.avail_out = (uInt)(cap - used);
            uInt before = zs.avail_out;
            rc = inflate(&zs, Z_FINISH);
            used += (size_t)(before - zs.avail_out);
            if (rc != Z_OK && rc != Z_STREAM_END) break;
        }
        inflateEnd(&zs);
        free(raw);
        if (!out) { free(g); return NULL; }
        if (rc != Z_STREAM_END) { free(out); free(g); return NULL; }
        g->data = out;
        g->len = used;
        g->cap = used;
    }
    return (gzFile)g;
}

int gzread(gzFile file, void *buf, unsigned len) {
    struct gzstate *g = file;
    if (!g || g->writing || !buf) return -1;
    size_t remaining = g->len - g->pos;
    size_t take = remaining < len ? remaining : len;
    if (take) memcpy(buf, g->data + g->pos, take);
    g->pos += take;
    if (g->pos >= g->len) g->eof = 1;
    return (int)take;
}

int gzwrite(gzFile file, const void *buf, unsigned len) {
    struct gzstate *g = file;
    if (!g || !g->writing || (!buf && len)) return -1;
    if (gz_push(g, buf, len) != 0) return -1;
    return (int)len;
}

long gzseek(gzFile file, long offset, int whence) {
    struct gzstate *g = file;
    if (!g || g->writing) return -1;
    long base;
    if (whence == SEEK_SET) base = 0;
    else if (whence == SEEK_CUR) base = (long)g->pos;
    else if (whence == SEEK_END) base = (long)g->len;
    else return -1;
    long target = base + offset;
    if (target < 0) return -1;
    if ((size_t)target > g->len) target = (long)g->len;
    g->pos = (size_t)target;
    g->eof = 0;
    return target;
}

long gztell(gzFile file) {
    struct gzstate *g = file;
    return g ? (long)g->pos : -1;
}

int gzeof(gzFile file) {
    struct gzstate *g = file;
    return g ? g->eof : 1;
}

int gzclose(gzFile file) {
    struct gzstate *g = file;
    if (!g) return Z_STREAM_ERROR;
    int rc = Z_OK;
    if (g->writing) {
        if (!g->f) { rc = Z_ERRNO; }
        else if (gz_write_stream(g->f, g->data ? g->data : (const unsigned char *)"", g->len) != 0) rc = Z_ERRNO;
        if (g->f) fclose(g->f);
    } else if (g->f) {
        fclose(g->f);
    }
    free(g->data);
    free(g);
    return rc;
}
