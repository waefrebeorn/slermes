/* Exercise the C11 zlib replacement: read a .gz the way the tarball and HTTP paths do, write one
 * the way the profile archiver does, and drive the raw inflate stream API directly.
 *
 *   zlib_cli cat <in.gz>             decompress to stdout
 *   zlib_cli write <out.gz> <src>    compress src into out.gz
 *   zlib_cli inflate <in.gz>         through inflateInit2_/inflate/inflateEnd only
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#define SET_BINARY(f) _setmode(_fileno(f), _O_BINARY)
#else
#define SET_BINARY(f) ((void)0)
#endif

#include "zlib.h"

static unsigned char *slurp(const char *path, size_t *len) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    rewind(f);
    unsigned char *buf = malloc((size_t)sz + 1);
    if (!buf) { fclose(f); return NULL; }
    size_t got = fread(buf, 1, (size_t)sz, f);
    fclose(f);
    *len = got;
    return buf;
}

int main(int argc, char **argv) {
    SET_BINARY(stdout);   /* otherwise CRLF translation corrupts the bytes being compared */
    if (argc < 3) {
        fprintf(stderr, "usage: zlib_cli cat|inflate <file.gz> | write <out.gz> <src>\n");
        return 2;
    }

    if (strcmp(argv[1], "cat") == 0) {
        gzFile gz = gzopen(argv[2], "rb");
        if (!gz) { fprintf(stderr, "gzopen failed\n"); return 1; }
        unsigned char buf[8192];
        int n;
        size_t total = 0;
        while ((n = gzread(gz, buf, sizeof buf)) > 0) {
            fwrite(buf, 1, (size_t)n, stdout);
            total += (size_t)n;
        }
        gzclose(gz);
        fprintf(stderr, "cat bytes=%zu\n", total);
        return 0;
    }

    if (strcmp(argv[1], "write") == 0) {
        if (argc < 4) return 2;
        size_t len = 0;
        unsigned char *src = slurp(argv[3], &len);
        if (!src) { fprintf(stderr, "slurp failed\n"); return 1; }
        gzFile gz = gzopen(argv[2], "wb6");
        if (!gz) { fprintf(stderr, "gzopen w failed\n"); return 1; }
        int wrote = gzwrite(gz, src, (unsigned)len);
        int rc = gzclose(gz);
        fprintf(stderr, "write wrote=%d rc=%d\n", wrote, rc);
        free(src);
        return (wrote == (int)len && rc == Z_OK) ? 0 : 1;
    }

    if (strcmp(argv[1], "inflate") == 0) {
        size_t len = 0;
        unsigned char *src = slurp(argv[2], &len);
        if (!src) { fprintf(stderr, "slurp failed\n"); return 1; }
        z_stream zs;
        memset(&zs, 0, sizeof zs);
        if (inflateInit2(&zs, MAX_WBITS + 32) != Z_OK) { fprintf(stderr, "init failed\n"); return 1; }
        zs.next_in = src;
        zs.avail_in = (uInt)len;
        size_t cap = 1 << 16, used = 0;
        unsigned char *out = malloc(cap);
        int rc = Z_OK;
        while (rc != Z_STREAM_END) {
            if (used == cap) { cap *= 2; out = realloc(out, cap); }
            zs.next_out = out + used;
            zs.avail_out = (uInt)(cap - used);
            uInt before = zs.avail_out;
            rc = inflate(&zs, Z_FINISH);
            used += (size_t)(before - zs.avail_out);
            if (rc != Z_OK && rc != Z_STREAM_END) { fprintf(stderr, "inflate rc=%d\n", rc); break; }
        }
        inflateEnd(&zs);
        if (rc == Z_STREAM_END) fwrite(out, 1, used, stdout);
        fprintf(stderr, "inflate bytes=%zu rc=%d\n", used, rc);
        free(out);
        free(src);
        return rc == Z_STREAM_END ? 0 : 1;
    }

    fprintf(stderr, "unknown mode\n");
    return 2;
}
