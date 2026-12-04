#ifndef SLERMES_ZLIB_COMPAT_H
#define SLERMES_ZLIB_COMPAT_H

/* A zlib-compatible surface implemented in C11.
 *
 * The binary imported zlib1.dll for exactly eight symbols: inflateInit2_, inflate, inflateEnd,
 * gzopen, gzread, gzwrite, gzseek, gzclose. That is small enough to own, and owning it removes a
 * DLL from the shipping set and gives us a DEFLATE decoder we can debug.
 *
 * Both wrappers are supported: zlib (RFC 1950) and gzip (RFC 1952), plus raw DEFLATE, selected the
 * same way zlib selects them through windowBits.
 */

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned char Bytef;
typedef unsigned int uInt;
typedef unsigned long uLong;
typedef void *voidpf;
typedef void *(*alloc_func)(voidpf opaque, uInt items, uInt size);
typedef void (*free_func)(voidpf opaque, voidpf address);

struct internal_state;

typedef struct z_stream_s {
    const Bytef *next_in;
    uInt avail_in;
    uLong total_in;

    Bytef *next_out;
    uInt avail_out;
    uLong total_out;

    const char *msg;
    struct internal_state *state;

    alloc_func zalloc;
    free_func zfree;
    voidpf opaque;

    int data_type;
    uLong adler;
    uLong reserved;
} z_stream;

typedef z_stream *z_streamp;

#define Z_NO_FLUSH      0
#define Z_PARTIAL_FLUSH 1
#define Z_SYNC_FLUSH    2
#define Z_FULL_FLUSH    3
#define Z_FINISH        4
#define Z_BLOCK         5

#define Z_OK            0
#define Z_STREAM_END    1
#define Z_NEED_DICT     2
#define Z_ERRNO        (-1)
#define Z_STREAM_ERROR (-2)
#define Z_DATA_ERROR   (-3)
#define Z_MEM_ERROR    (-4)
#define Z_BUF_ERROR    (-5)
#define Z_VERSION_ERROR (-6)

#define Z_DEFLATED   8
#define MAX_WBITS   15
#define DEF_WBITS   MAX_WBITS
#define Z_DEFAULT_COMPRESSION (-1)

#define Z_NULL 0
#define ZLIB_VERSION "1.3.1-slermes"
#define ZLIB_VERNUM 0x1310

typedef void *gzFile;

int inflateInit2_(z_stream *strm, int windowBits, const char *version, int stream_size);
int inflate(z_stream *strm, int flush);
int inflateEnd(z_stream *strm);

#define inflateInit(strm) inflateInit2_((strm), MAX_WBITS, ZLIB_VERSION, (int)sizeof(z_stream))
#define inflateInit2(strm, wb) inflateInit2_((strm), (wb), ZLIB_VERSION, (int)sizeof(z_stream))

uLong crc32(uLong crc, const Bytef *buf, uInt len);
int uncompress(Bytef *dest, uLong *destLen, const Bytef *source, uLong sourceLen);

gzFile gzopen(const char *path, const char *mode);
int gzread(gzFile file, void *buf, unsigned len);
int gzwrite(gzFile file, const void *buf, unsigned len);
int gzclose(gzFile file);
long gzseek(gzFile file, long offset, int whence);
long gztell(gzFile file);
int gzeof(gzFile file);

#ifdef __cplusplus
}
#endif

#endif
