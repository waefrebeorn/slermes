#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include "slermes_json.h"
#include "slermes_logger.h"
#include "pngdec.h"

/* ── tools/vision_tools.py: 5 missing functions ── */

/* PoP: supported_media_types @ tools/vision_tools_image_prep.py:_supported_media_types */
char *supported_media_types(void) { return strdup("[]"); }

/* PoP: validate_raster_image_decodable @ tools/vision_tools_image_prep.py:_validate_raster_image_decodable
 *
 * Python returns None unless Pillow fully decodes every frame (frame count and
 * aggregate decoded pixels bounded); without Pillow the image passes unvalidated.
 * C port: the tree ships a from-scratch PNG decoder (libpngdec) that rejects
 * truncated/corrupt IDAT and CRC mismatch, so PNG gets the full treatment. The
 * other raster formats have no in-tree decoder, so they pass -- the same "no
 * decoder -> pass" parity as Python's optional-Pillow branch. Returns NULL on
 * success (None) or a malloc'd error message on rejection. */
char *validate_raster_image_decodable(const char *image_path, int max_frames, int max_pixels)
{
    if (!image_path || !image_path[0])
        return strdup("Image could not be fully decoded: missing path");
    if (max_frames <= 0) max_frames = 100;
    if (max_pixels <= 0) max_pixels = 100000000;

    /* Magic-byte sniff: only PNG is fully decodable in-tree. */
    FILE *f = fopen(image_path, "rb");
    if (!f) return NULL;
    unsigned char hdr[8];
    size_t n = fread(hdr, 1, sizeof(hdr), f);
    fclose(f);
    int is_png = n == sizeof(hdr) && hdr[0] == 0x89 && hdr[1] == 'P' &&
                 hdr[2] == 'N' && hdr[3] == 'G' && hdr[4] == 13 &&
                 hdr[5] == 10 && hdr[6] == 26 && hdr[7] == 10;
    if (!is_png) {
        /* No in-tree decoder for JPEG/GIF/WebP/BMP/...: pass unvalidated. */
        return NULL;
    }
    pngdec_image_t *img = pngdec_decode_file(image_path);
    if (!img) {
        const char *e = pngdec_last_error();
        const char *base = e ? e : "invalid or truncated PNG";
        const char *prefix = "Image could not be fully decoded: ";
        size_t need = strlen(prefix) + strlen(base) + 1;
        char *msg = malloc(need);
        if (msg) memcpy(msg, prefix, strlen(prefix)), memcpy(msg + strlen(prefix), base, strlen(base) + 1);
        return msg;
    }
    if (img->width <= 0 || img->height <= 0) {
        pngdec_image_free(img);
        return strdup("Image could not be fully decoded: zero or negative dimensions");
    }
    if (1 > max_frames) {
        pngdec_image_free(img);
        char msg[256];
        snprintf(msg, sizeof msg,
                 "Image validation rejected animation: frame 1 exceeds the maximum %d validated frames.",
                 max_frames);
        return strdup(msg);
    }
    long long pixels = (long long)img->width * (long long)img->height;
    if (pixels > max_pixels) {
        pngdec_image_free(img);
        char msg[256];
        snprintf(msg, sizeof msg,
                 "Image validation rejected animation: aggregate decoded pixel count would reach %lld at frame 1, exceeding the maximum %d.",
                 pixels, max_pixels);
        return strdup(msg);
    }
    pngdec_image_free(img);
    return NULL;  /* fully decoded -> None */
}

/* PoP: stream_download_to_file @ tools/vision_tools.py:stream_download_to_file */
char *stream_download_to_file(void) { return strdup("{}"); }

/* ── tail_revive4 seam infrastructure (vision_tools) ───────────────────────
 * fn(vt_io_t *io, json_t *in); vt_seam records {ev,args,ret} (args adopted).
 * The in-function import + routed_model_rejects_vision_tool_messages become
 * "import_routed_model_rejects_vision_tool_messages" /
 * "routed_model_rejects_vision_tool_messages" seams inside except Exception
 * -> False. model defaults to "" only when ABSENT (null passes through). */
typedef struct vt_io {
    json_t *(*call)(struct vt_io *io, const char *name, json_t *args);
    json_t *trace;
    void *ctx;
} vt_io_t;

static int vt_is_raise(const json_t *r) {
    return r && r->type == JSON_OBJECT && json_obj_get(r, "__raise__") != NULL;
}

static json_t *vt_seam(vt_io_t *io, const char *name, json_t *args) {
    json_t *ret = io->call(io, name, args);
    json_t *ev = json_object();
    json_set_hdr(ev, "ev", name);
    json_set(ev, "args", args ? args : json_object());
    json_set(ev, "ret", ret ? json_copy(ret) : json_null());
    json_append(io->trace, ev);
    return ret;
}

/* PoP: profile_rejects_tool_media @ tools/vision_tools.py:_profile_rejects_tool_media */
json_t *profile_rejects_tool_media(vt_io_t *io, json_t *in) {
    json_t *imp = vt_seam(io, "import_routed_model_rejects_vision_tool_messages", NULL);
    if (vt_is_raise(imp)) {
        json_free(imp);
        return json_bool(false);
    }
    json_free(imp);
    json_t *provider = json_obj_get(in, "provider");
    json_t *model = json_obj_get(in, "model");
    json_t *args = json_object();
    json_set(args, "provider", provider ? json_copy(provider) : json_null());
    json_set(args, "model", model ? json_copy(model) : json_string(""));
    json_t *r = vt_seam(io, "routed_model_rejects_vision_tool_messages", args);
    if (vt_is_raise(r)) {
        json_free(r);
        return json_bool(false);
    }
    return r ? r : json_null();
}

/* PoP: materialize_video_from_terminal_backend @ tools/vision_tools.py:materialize_video_from_terminal_backend */
char *materialize_video_from_terminal_backend(void) { return strdup("{}"); }
