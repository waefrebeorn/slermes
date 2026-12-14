/* gate: cache_image_from_bytes_async */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_cache_image_core(int too_large, long long size, long long limit, const char *media_type, int magic_ok, const char *ext, const char *uuid12, const char *dir_token, const char *snippet, char *out, size_t out_size);

/* Magic-byte sniffing, mirroring gateway/platforms/base_image_sniff.py::_looks_like_image for the
 * signatures that matter here (PNG, JPEG, GIF87a/89a, BMP, RIFF/WEBP). The harness used to hardcode
 * magic_ok=1, so the whole "Refusing to cache non-image data" path was untestable. */
static int sniff_ok(const unsigned char *d, size_t n) {
    if (n >= 8 && memcmp(d, "\x89PNG\r\n\x1a\n", 8) == 0) return 1;
    if (n >= 3 && d[0] == 0xFF && d[1] == 0xD8 && d[2] == 0xFF) return 1;
    if (n >= 6 && (memcmp(d, "GIF87a", 6) == 0 || memcmp(d, "GIF89a", 6) == 0)) return 1;
    if (n >= 2 && d[0] == 'B' && d[1] == 'M') return 1;
    if (n >= 12 && memcmp(d, "RIFF", 4) == 0 && memcmp(d + 8, "WEBP", 4) == 0) return 1;
    return 0;
}

static size_t hex_decode(const char *hex, unsigned char *out, size_t cap) {
    size_t n = 0;
    if (!hex) return 0;
    for (const char *p = hex; p[0] && p[1] && n < cap; p += 2) {
        int hi = (p[0] >= '0' && p[0] <= '9') ? p[0] - '0' : (p[0] | 32) - 'a' + 10;
        int lo = (p[1] >= '0' && p[1] <= '9') ? p[1] - '0' : (p[1] | 32) - 'a' + 10;
        if (hi < 0 || hi > 15 || lo < 0 || lo > 15) break;
        out[n++] = (unsigned char)((hi << 4) | lo);
    }
    return n;
}

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("cache_image_from_bytes_async");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char ci[1024];
        unsigned char bytes[4096];
        size_t nbytes = hex_decode((json_obj_get(fx, "data_hex") && json_obj_get(fx, "data_hex")->type == JSON_STRING ? json_obj_get(fx, "data_hex")->str_val : NULL), bytes, sizeof bytes);
        char snippet[96];
        size_t sn = nbytes < 80 ? nbytes : 80;
        memcpy(snippet, bytes, sn); snippet[sn] = '\0';
        gw_cache_image_core(0, (long long)nbytes, 1000000000, "image", sniff_ok(bytes, nbytes), (json_obj_get(fx, "ext") && json_obj_get(fx, "ext")->type == JSON_STRING ? json_obj_get(fx, "ext")->str_val : ".jpg"), "0123456789ab", "ROOT/images", snippet, ci, sizeof(ci));   /* the reference writes INTO get_image_cache_dir(), which the twin patches to <root>/images and normalises to ROOT/images */
        char pack[1024];
        snprintf(pack, sizeof(pack), "%s", ci);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("cache_image_from_bytes_async");
    }
    return 0;
}
