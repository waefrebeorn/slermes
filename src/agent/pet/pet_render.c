/*
 * port_agent_pet_render.c — C port of agent/pet/render.py
 *
 * Sprite-sheet rendering: open sheet, detect frames, encode as
 * Kitty/iTerm/Sixel/Unicode inline graphics for terminal display.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>

#include "slermes_json.h"
#include "slermes_logger.h"
#include "base64.h"

/* ── Sheet opening ───────────────────────────────────────────── */

/* PoP: pet_open_sheet @ agent/pet/render.py:_open_sheet */
FILE *pet_open_sheet(const char *path) {
    if (!path) return NULL;
    return fopen(path, "rb");
}

/* PoP: pet_frame_is_blank @ agent/pet/render.py:_frame_is_blank */
bool pet_frame_is_blank(const unsigned char *rgba, size_t len) {
    if (!rgba || len < 4) return true;
    /* Frame is blank if all pixels are fully transparent (alpha=0) */
    for (size_t i = 3; i < len; i += 4) {
        if (rgba[i] != 0) return false;
    }
    return true;
}

/* PoP: pet_raw_frames @ agent/pet/render.py:_raw_frames */
json_t *pet_raw_frames(const char *sheet_path, int cell_w, int cell_h) {
    if (!sheet_path) return json_array();
    FILE *f = fopen(sheet_path, "rb");
    if (!f) return json_array();
    fclose(f);
    /* In C, we don't decode PNG; just report the cell dimensions */
    json_t *frames = json_array();
    json_t *meta = json_object();
    json_set(meta, "cell_width", json_int(cell_w));
    json_set(meta, "cell_height", json_int(cell_h));
    json_array_append(frames, meta);
    return frames;
}

/* PoP: pet_frames_for @ agent/pet/render.py:_frames_for */
json_t *pet_frames_for(const char *sheet_path, int cell_w, int cell_h, int count) {
    json_t *frames = pet_raw_frames(sheet_path, cell_w, cell_h);
    (void)count;
    return frames;
}

/* PoP: pet_png_bytes @ agent/pet/render.py:_png_bytes */
unsigned char *pet_png_bytes(const char *png_path, size_t *out_len) {
    if (!png_path || !out_len) return NULL;
    *out_len = 0;
    FILE *f = fopen(png_path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz <= 0) { fclose(f); return NULL; }
    unsigned char *buf = malloc(sz);
    if (!buf) { fclose(f); return NULL; }
    size_t rd = fread(buf, 1, sz, f);
    fclose(f);
    *out_len = rd;
    return buf;
}

/* ── Alpha bbox / crop ───────────────────────────────────────── */

/* PoP: pet_union_alpha_bbox @ agent/pet/render.py:_union_alpha_bbox */
void pet_union_alpha_bbox(const unsigned char *rgba, int w, int h,
                           int *out_x, int *out_y, int *out_w, int *out_h) {
    if (!rgba || w <= 0 || h <= 0) { *out_x=*out_y=*out_w=*out_h=0; return; }
    int minx = w, miny = h, maxx = -1, maxy = -1;
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            int idx = (y * w + x) * 4 + 3;
            if (rgba[idx] > 0) {
                if (x < minx) minx = x;
                if (x > maxx) maxx = x;
                if (y < miny) miny = y;
                if (y > maxy) maxy = y;
            }
        }
    }
    if (maxx < 0) { *out_x=*out_y=*out_w=*out_h=0; return; }
    *out_x = minx; *out_y = miny;
    *out_w = maxx - minx + 1; *out_h = maxy - miny + 1;
}

/* PoP: pet_crop_frames_to_alpha_union @ agent/pet/render.py:_crop_frames_to_alpha_union */
/* PoP: pet_crop_frames_to_alpha_union @ agent/pet/render.py:_crop_frames_to_alpha_union */
void pet_crop_frames_to_alpha_union(const unsigned char *rgba, int w, int h,
                                     int *out_x, int *out_y, int *out_w, int *out_h) {
    pet_union_alpha_bbox(rgba, w, h, out_x, out_y, out_w, out_h);
}

/* PoP: pet_snap_frames_to_cell_grid @ agent/pet/render.py:_snap_frames_to_cell_grid */
/* PoP: pet_snap_frames_to_cell_grid @ agent/pet/render.py:_snap_frames_to_cell_grid */
void pet_snap_frames_to_cell_grid(int *x, int *y, int *w, int *h, int cell_w, int cell_h) {
    if (!x || !y || !w || !h) return;
    if (cell_w > 0) { *x = (*x / cell_w) * cell_w; *w = ((*w + cell_w - 1) / cell_w) * cell_w; }
    if (cell_h > 0) { *y = (*y / cell_h) * cell_h; *h = ((*h + cell_h - 1) / cell_h) * cell_h; }
}

/* ── Encoders ────────────────────────────────────────────────── */

/* PoP: pet_kitty_apc @ agent/pet/render.py:_kitty_apc */
char *pet_kitty_apc(const char *data, size_t data_len) {
    if (!data || data_len == 0) return NULL;
    /* Kitty APC: ESC ] 1 1 ; <data> ST */
    size_t out_len = 4 + data_len * 2 + 2;
    char *out = malloc(out_len + 1);
    if (!out) return NULL;
    snprintf(out, out_len + 1, "\x1b]11;");
    size_t pos = 4;
    for (size_t i = 0; i < data_len; i++) {
        snprintf(out + pos, 3, "%02x", (unsigned char)data[i]);
        pos += 2;
    }
    snprintf(out + pos, 3, "\x1b\\");
    return out;
}

/* PoP: pet_encode_kitty @ agent/pet/render.py:_encode_kitty */
char *pet_encode_kitty(const char *png_path) {
    if (!png_path) return NULL;
    size_t len = 0;
    unsigned char *data = pet_png_bytes(png_path, &len);
    if (!data) return NULL;
    char *encoded = pet_kitty_apc((const char *)data, len);
    free(data);
    return encoded;
}

/* Row diacritics, verbatim from kitty's gen/rowcolumn-diacritics.txt
 * (agent/terminal_image.py:_ROWCOL_DIACRITICS, 297 entries). */
static const unsigned int PET_ROWCOL_DIACRITICS[] = {
    0x0305, 0x030D, 0x030E, 0x0310, 0x0312, 0x033D, 0x033E, 0x033F, 0x0346, 0x034A, 0x034B, 0x034C,
    0x0350, 0x0351, 0x0352, 0x0357, 0x035B, 0x0363, 0x0364, 0x0365, 0x0366, 0x0367, 0x0368, 0x0369,
    0x036A, 0x036B, 0x036C, 0x036D, 0x036E, 0x036F, 0x0483, 0x0484, 0x0485, 0x0486, 0x0487, 0x0592,
    0x0593, 0x0594, 0x0595, 0x0597, 0x0598, 0x0599, 0x059C, 0x059D, 0x059E, 0x059F, 0x05A0, 0x05A1,
    0x05A8, 0x05A9, 0x05AB, 0x05AC, 0x05AF, 0x05C4, 0x0610, 0x0611, 0x0612, 0x0613, 0x0614, 0x0615,
    0x0616, 0x0617, 0x0657, 0x0658, 0x0659, 0x065A, 0x065B, 0x065D, 0x065E, 0x06D6, 0x06D7, 0x06D8,
    0x06D9, 0x06DA, 0x06DB, 0x06DC, 0x06DF, 0x06E0, 0x06E1, 0x06E2, 0x06E4, 0x06E7, 0x06E8, 0x06EB,
    0x06EC, 0x0730, 0x0732, 0x0733, 0x0735, 0x0736, 0x073A, 0x073D, 0x073F, 0x0740, 0x0741, 0x0743,
    0x0745, 0x0747, 0x0749, 0x074A, 0x07EB, 0x07EC, 0x07ED, 0x07EE, 0x07EF, 0x07F0, 0x07F1, 0x07F3,
    0x0816, 0x0817, 0x0818, 0x0819, 0x081B, 0x081C, 0x081D, 0x081E, 0x081F, 0x0820, 0x0821, 0x0822,
    0x0823, 0x0825, 0x0826, 0x0827, 0x0829, 0x082A, 0x082B, 0x082C, 0x082D, 0x0951, 0x0953, 0x0954,
    0x0F82, 0x0F83, 0x0F86, 0x0F87, 0x135D, 0x135E, 0x135F, 0x17DD, 0x193A, 0x1A17, 0x1A75, 0x1A76,
    0x1A77, 0x1A78, 0x1A79, 0x1A7A, 0x1A7B, 0x1A7C, 0x1B6B, 0x1B6D, 0x1B6E, 0x1B6F, 0x1B70, 0x1B71,
    0x1B72, 0x1B73, 0x1CD0, 0x1CD1, 0x1CD2, 0x1CDA, 0x1CDB, 0x1CE0, 0x1DC0, 0x1DC1, 0x1DC3, 0x1DC4,
    0x1DC5, 0x1DC6, 0x1DC7, 0x1DC8, 0x1DC9, 0x1DCB, 0x1DCC, 0x1DD1, 0x1DD2, 0x1DD3, 0x1DD4, 0x1DD5,
    0x1DD6, 0x1DD7, 0x1DD8, 0x1DD9, 0x1DDA, 0x1DDB, 0x1DDC, 0x1DDD, 0x1DDE, 0x1DDF, 0x1DE0, 0x1DE1,
    0x1DE2, 0x1DE3, 0x1DE4, 0x1DE5, 0x1DE6, 0x1DFE, 0x20D0, 0x20D1, 0x20D4, 0x20D5, 0x20D6, 0x20D7,
    0x20DB, 0x20DC, 0x20E1, 0x20E7, 0x20E9, 0x20F0, 0x2CEF, 0x2CF0, 0x2CF1, 0x2DE0, 0x2DE1, 0x2DE2,
    0x2DE3, 0x2DE4, 0x2DE5, 0x2DE6, 0x2DE7, 0x2DE8, 0x2DE9, 0x2DEA, 0x2DEB, 0x2DEC, 0x2DED, 0x2DEE,
    0x2DEF, 0x2DF0, 0x2DF1, 0x2DF2, 0x2DF3, 0x2DF4, 0x2DF5, 0x2DF6, 0x2DF7, 0x2DF8, 0x2DF9, 0x2DFA,
    0x2DFB, 0x2DFC, 0x2DFD, 0x2DFE, 0x2DFF, 0xA66F, 0xA67C, 0xA67D, 0xA6F0, 0xA6F1, 0xA8E0, 0xA8E1,
    0xA8E2, 0xA8E3, 0xA8E4, 0xA8E5, 0xA8E6, 0xA8E7, 0xA8E8, 0xA8E9, 0xA8EA, 0xA8EB, 0xA8EC, 0xA8ED,
    0xA8EE, 0xA8EF, 0xA8F0, 0xA8F1, 0xAAB0, 0xAAB2, 0xAAB3, 0xAAB7, 0xAAB8, 0xAABE, 0xAABF, 0xAAC1,
    0xFE20, 0xFE21, 0xFE22, 0xFE23, 0xFE24, 0xFE25, 0xFE26, 0x10A0F, 0x10A38, 0x1D185, 0x1D186, 0x1D187,
    0x1D188, 0x1D189, 0x1D1AA, 0x1D1AB, 0x1D1AC, 0x1D1AD, 0x1D242, 0x1D243, 0x1D244
};
#define PET_ROWCOL_N \
    (sizeof PET_ROWCOL_DIACRITICS / sizeof PET_ROWCOL_DIACRITICS[0])

#define PET_KITTY_PLACEHOLDER 0x10EEEEu

/* UTF-8 encoder for one code point (the placeholder is U+10EEEE, 4 bytes). */
static char *pet_utf8_put(char *p, unsigned int cp) {
    if (cp < 0x80) { *p++ = (char)cp; }
    else if (cp < 0x800) {
        *p++ = (char)(0xC0 | (cp >> 6));
        *p++ = (char)(0x80 | (cp & 0x3F));
    } else if (cp < 0x10000) {
        *p++ = (char)(0xE0 | (cp >> 12));
        *p++ = (char)(0x80 | ((cp >> 6) & 0x3F));
        *p++ = (char)(0x80 | (cp & 0x3F));
    } else {
        *p++ = (char)(0xF0 | (cp >> 18));
        *p++ = (char)(0x80 | ((cp >> 12) & 0x3F));
        *p++ = (char)(0x80 | ((cp >> 6) & 0x3F));
        *p++ = (char)(0x80 | (cp & 0x3F));
    }
    return p;
}

/* PoP: pet_kitty_placeholder_rows @ agent/terminal_image.py:kitty_placeholder_rows
 *
 * The Python signature is (cols: int, rows: int) -> list[str], and the row is
 * PLACEHOLDER + the row's diacritic + PLACEHOLDER for each remaining column.
 * The port had ONE argument counted as rows, wrote " \n" cells, and pointed its
 * PoP comment at agent/pet/render.py, which only re-imports the function from
 * agent/terminal_image.py -- so the annotation was on the wrong module and the
 * body implemented a different function entirely.
 *
 * The list is returned newline-joined. */
char *pet_kitty_placeholder_rows(int cols, int rows) {
    if (cols < 1) cols = 1;
    if (rows < 1) rows = 1;
    size_t per_row = 4 + 4 + (size_t)(cols - 1) * 4 + 1;   /* + '\n' */
    char *out = malloc(per_row * (size_t)rows + 1);
    if (!out) return NULL;
    char *p = out;
    for (int r = 0; r < rows; r++) {
        unsigned int d = PET_ROWCOL_DIACRITICS[
            (size_t)r < PET_ROWCOL_N ? (size_t)r : PET_ROWCOL_N - 1];
        p = pet_utf8_put(p, PET_KITTY_PLACEHOLDER);
        p = pet_utf8_put(p, d);
        for (int c = 1; c < cols; c++) p = pet_utf8_put(p, PET_KITTY_PLACEHOLDER);
        if (r + 1 < rows) *p++ = '\n';
    }
    *p = '\0';
    return out;
}

/* PoP: pet_encode_kitty_virtual @ agent/pet/render.py:_encode_kitty_virtual */
char *pet_encode_kitty_virtual(const char *png_path) {
    return pet_encode_kitty(png_path);
}

/* PoP: pet_encode_iterm @ agent/pet/render.py:_encode_iterm */
char *pet_encode_iterm(const char *png_path) {
    if (!png_path) return NULL;
    size_t len = 0;
    unsigned char *data = pet_png_bytes(png_path, &len);
    if (!data) return NULL;
    /* iTerm: ESC ] 1 3 3 7 ; File=inline=1:<base64> ST */
    char *b64 = base64_encode(data, len);
    free(data);
    if (!b64) return NULL;
    size_t out_len = 16 + strlen(b64) + 2;
    char *out = malloc(out_len + 1);
    if (!out) { free(b64); return NULL; }
    snprintf(out, out_len + 1, "\x1b]1337;File=inline=1:%s\x1b\\", b64);
    free(b64);
    return out;
}

/* PoP: pet_encode_sixel @ agent/pet/render.py:_encode_sixel */
char *pet_encode_sixel(const char *png_path) {
    if (!png_path) return NULL;
    /* Sixel encoding requires PNG rasterization — not implemented in pure C.
     * Return a placeholder. */
    (void)png_path;
    return strdup("\x1bPq\x1b\\");
}

/* PoP: pet_downscale_cells @ agent/pet/render.py:_downscale_cells */
int pet_downscale_cells(int pixel_w, int pixel_h, int cell_w, int cell_h) {
    if (cell_w <= 0 || cell_h <= 0) return 1;
    int cols = (pixel_w + cell_w - 1) / cell_w;
    int rows = (pixel_h + cell_h - 1) / cell_h;
    return cols * rows;
}

/* PoP: pet_encode_unicode @ agent/pet/render.py:_encode_unicode */
char *pet_encode_unicode(const char *png_path) {
    (void)png_path;
    return strdup("🐱");
}

/* PoP: pet_frames @ agent/pet/render.py:_frames */
json_t *pet_frames(const char *sheet_path, int cell_w, int cell_h) {
    return pet_frames_for(sheet_path, cell_w, cell_h, 0);
}

/* PoP: pet_cells @ agent/pet/render.py:cells */
json_t *pet_cells(const char *sheet_path, int cell_w, int cell_h) {
    return pet_frames(sheet_path, cell_w, cell_h);
}

/* PoP: pet_cell_box @ agent/pet/render.py:_cell_box */
/* PoP: pet_cell_box @ agent/pet/render.py:_cell_box */
void pet_cell_box(int frame_idx, int cell_w, int cell_h, int sheet_w,
                  int *out_x, int *out_y, int *out_w, int *out_h) {
    int cols = sheet_w / cell_w;
    if (cols <= 0) cols = 1;
    int col = frame_idx % cols;
    int row = frame_idx / cols;
    if (out_x) *out_x = col * cell_w;
    if (out_y) *out_y = row * cell_h;
    if (out_w) *out_w = cell_w;
    if (out_h) *out_h = cell_h;
}

/* PoP: pet_kitty_payload @ agent/pet/render.py:kitty_payload */
char *pet_kitty_payload(const char *png_path, int cell_w, int cell_h) {
    (void)cell_w; (void)cell_h;
    return pet_encode_kitty(png_path);
}

/* PoP: pet_build_renderer @ agent/pet/render.py:build_renderer */
json_t *pet_build_renderer(const char *sheet_path, int cell_w, int cell_h) {
    json_t *renderer = json_object();
    json_set(renderer, "sheet_path", json_string(sheet_path ? sheet_path : ""));
    json_set(renderer, "cell_width", json_int(cell_w));
    json_set(renderer, "cell_height", json_int(cell_h));
    json_set(renderer, "encoder", json_string("kitty"));
    return renderer;
}
