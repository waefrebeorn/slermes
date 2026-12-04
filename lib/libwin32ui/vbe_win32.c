/* Win32 VBE: a DIB surface plus GDI text, implementing WET's six-call backend contract.
 *
 * Why a DIB and not a window: WET's contract is pure pixels with no notion of a window, so the
 * surface has to be independent of presentation. The window only enters at present time, which keeps
 * every drawing call testable without a message loop (and without a display).
 *
 * Text is GDI's. SDL_ttf was providing real glyphs with scaling; TextOutW on a scaled font does the
 * same job with no third-party library, and takes UTF-8 straight from the caller by converting to
 * UTF-16 first.
 */

#include "vbe_win32.h"

#include <stdlib.h>
#include <string.h>

static vbe_win32 *g_surface;

int vbe_win32_init(vbe_win32 *v, int w, int h) {
    if (!v || w <= 0 || h <= 0) return -1;
    memset(v, 0, sizeof *v);

    v->memdc = CreateCompatibleDC(NULL);
    if (!v->memdc) return -1;

    BITMAPINFO bi;
    memset(&bi, 0, sizeof bi);
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;          /* top-down: row 0 is the top */
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;

    void *bits = NULL;
    v->dib = CreateDIBSection(v->memdc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (!v->dib || !bits) {
        DeleteDC(v->memdc);
        memset(v, 0, sizeof *v);
        return -1;
    }
    v->old_bitmap = (HBITMAP)SelectObject(v->memdc, v->dib);
    v->px = bits;
    v->w = w;
    v->h = h;
    v->ready = 1;
    return 0;
}

void vbe_win32_shutdown(vbe_win32 *v) {
    if (!v) return;
    if (v->font) DeleteObject(v->font);
    if (v->memdc && v->old_bitmap) SelectObject(v->memdc, v->old_bitmap);
    if (v->dib) DeleteObject(v->dib);
    if (v->memdc) DeleteDC(v->memdc);
    if (g_surface == v) g_surface = NULL;
    memset(v, 0, sizeof *v);
}

int vbe_win32_resize(vbe_win32 *v, int w, int h) {
    if (!v || w <= 0 || h <= 0) return -1;
    HWND hwnd = v->hwnd;
    HFONT font = v->font;
    int scale = v->font_scale;
    vbe_win32_shutdown(v);
    if (vbe_win32_init(v, w, h) != 0) return -1;
    v->hwnd = hwnd;
    v->font = font;
    v->font_scale = scale;
    return 0;
}

int vbe_win32_present(vbe_win32 *v) {
    if (!v || !v->ready || !v->hwnd) return -1;
    GdiFlush();
    HDC dc = GetDC(v->hwnd);
    if (!dc) return -1;
    BitBlt(dc, 0, 0, v->w, v->h, v->memdc, 0, 0, SRCCOPY);
    ReleaseDC(v->hwnd, dc);
    return 0;
}

uint32_t vbe_win32_pixel(const vbe_win32 *v, int x, int y) {
    if (!v || !v->ready || x < 0 || y < 0 || x >= v->w || y >= v->h) return 0;
    /* A 32-bit BI_RGB DIB is laid out B,G,R,X in memory, so a little-endian word is 0x00RRGGBB --
     * the same order as the WetColor contract, with no swapping to do. The first version of this
     * function swapped the channels and the self-test caught every colour read back wrong. */
    return v->px[(size_t)y * v->w + x] & 0xffffffu;
}

void vbe_win32_bind(vbe_win32 *v) { g_surface = v; }

/* ---------------------------------------------------------------- drawing */

static inline uint32_t to_bgra(uint32_t rgb) {
    return rgb & 0xffffffu;      /* see vbe_win32_pixel: the DIB word already is 0x00RRGGBB */
}

static void put(vbe_win32 *v, int x, int y, uint32_t rgb) {
    if (x < 0 || y < 0 || x >= v->w || y >= v->h) return;
    v->px[(size_t)y * v->w + x] = to_bgra(rgb);
}

void vbe_clear(uint32_t color) {
    if (!g_surface || !g_surface->ready) return;
    uint32_t bgra = to_bgra(color);
    size_t n = (size_t)g_surface->w * g_surface->h;
    for (size_t i = 0; i < n; i++) g_surface->px[i] = bgra;
}

void vbe_fill_rect(int x, int y, int w, int h, uint32_t color) {
    if (!g_surface || !g_surface->ready) return;
    if (w <= 0 || h <= 0) return;
    uint32_t bgra = to_bgra(color);
    for (int yy = y; yy < y + h; yy++) {
        if (yy < 0 || yy >= g_surface->h) continue;
        uint32_t *row = g_surface->px + (size_t)yy * g_surface->w;
        int x0 = x < 0 ? 0 : x;
        int x1 = x + w > g_surface->w ? g_surface->w : x + w;
        for (int xx = x0; xx < x1; xx++) row[xx] = bgra;
    }
}

void vbe_rect(int x, int y, int w, int h, uint32_t color) {
    if (w <= 0 || h <= 0) return;
    vbe_hline(x, x + w - 1, y, color);
    vbe_hline(x, x + w - 1, y + h - 1, color);
    for (int yy = y; yy < y + h; yy++) {
        put(g_surface, x, yy, color);
        put(g_surface, x + w - 1, yy, color);
    }
}

void vbe_hline(int x1, int x2, int y, uint32_t color) {
    if (!g_surface || !g_surface->ready) return;
    if (x2 < x1) {
        int t = x1;
        x1 = x2;
        x2 = t;
    }
    for (int x = x1; x <= x2; x++) put(g_surface, x, y, color);
}

/* GDI text. The font is rebuilt only when the scale changes, because WET passes the scale on every
 * call and font creation is the expensive part of drawing a label. */
static HFONT font_for(vbe_win32 *v, int scale) {
    if (scale < 1) scale = 1;
    if (v->font && v->font_scale == scale) return v->font;
    if (v->font) {
        DeleteObject(v->font);
        v->font = NULL;
    }
    int height = -12 * scale;                 /* negative: character height, not cell height */
    v->font = CreateFontA(height, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                          OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                          FIXED_PITCH | FF_MODERN, "Consolas");
    if (!v->font) {
        v->font = (HFONT)GetStockObject(SYSTEM_FIXED_FONT);
        v->font_scale = 0;
        return v->font;
    }
    v->font_scale = scale;
    return v->font;
}

static int utf8_to_utf16(const char *s, wchar_t *out, int cap) {
    if (!s) return 0;
    int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, out, cap);
    if (n <= 0) {
        /* not valid UTF-8: fall back to the bytes as Latin-1 so text still appears */
        int len = (int)strlen(s);
        if (len >= cap) len = cap - 1;
        for (int i = 0; i < len; i++) out[i] = (wchar_t)(unsigned char)s[i];
        out[len] = 0;
        return len;
    }
    return n - 1;
}

void vbe_draw_text(int x, int y, const char *s, uint32_t color, int scale) {
    if (!g_surface || !g_surface->ready || !s || !*s) return;

    wchar_t wide[1024];
    utf8_to_utf16(s, wide, (int)(sizeof wide / sizeof wide[0]));

    HFONT font = font_for(g_surface, scale);
    HGDIOBJ old_font = SelectObject(g_surface->memdc, font);
    /* GDI colours are COLORREF: 0x00BBGGRR, i.e. the reverse of the 0xRRGGBB contract */
    COLORREF old_color = SetTextColor(g_surface->memdc, RGB((color >> 16) & 0xff, (color >> 8) & 0xff, color & 0xff));
    int old_mode = SetBkMode(g_surface->memdc, TRANSPARENT);

    TextOutW(g_surface->memdc, x, y, wide, (int)wcslen(wide));
    GdiFlush();

    SetBkMode(g_surface->memdc, old_mode);
    SetTextColor(g_surface->memdc, old_color);
    SelectObject(g_surface->memdc, old_font);
}

int vbe_text_width(const char *s, int scale) {
    if (!g_surface || !g_surface->ready || !s || !*s) return 0;

    HFONT font = font_for(g_surface, scale);
    return vbe_win32_text_width_font(g_surface, s, font);
}

/* ---------------------------------------------------------------- font-explicit text */

void vbe_win32_text(vbe_win32 *v, int x, int y, const char *s, uint32_t color, HFONT font) {
    vbe_win32_text_clipped(v, x, y, s, color, font, 0);
}

void vbe_win32_text_clipped(vbe_win32 *v, int x, int y, const char *s, uint32_t color, HFONT font,
                            int clip_w) {
    if (!v || !v->ready || !s || !*s) return;

    wchar_t wide[1024];
    int n = utf8_to_utf16(s, wide, (int)(sizeof wide / sizeof wide[0]));
    if (n <= 0) return;

    HGDIOBJ old_font = SelectObject(v->memdc, font ? font : (HFONT)GetStockObject(SYSTEM_FIXED_FONT));
    COLORREF old_color = SetTextColor(v->memdc,
        RGB((color >> 16) & 0xff, (color >> 8) & 0xff, color & 0xff));
    int old_mode = SetBkMode(v->memdc, TRANSPARENT);

    if (clip_w > 0) {
        /* ETO_CLIPPED is how GDI states the same intent as SDL's dst.w truncation: draw, but never
         * past the rectangle. Unlike truncating the string, this keeps partial glyphs intact. */
        RECT clip = { x, y, x + clip_w, y + 4096 };
        ExtTextOutW(v->memdc, x, y, ETO_CLIPPED, &clip, wide, (UINT)n, NULL);
    } else {
        TextOutW(v->memdc, x, y, wide, n);
    }
    GdiFlush();

    SetBkMode(v->memdc, old_mode);
    SetTextColor(v->memdc, old_color);
    SelectObject(v->memdc, old_font);
}

int vbe_win32_text_width_font(vbe_win32 *v, const char *s, HFONT font) {
    if (!v || !v->ready || !s || !*s) return 0;

    wchar_t wide[1024];
    int n = utf8_to_utf16(s, wide, (int)(sizeof wide / sizeof wide[0]));
    if (n <= 0) return 0;

    HGDIOBJ old_font = SelectObject(v->memdc, font ? font : (HFONT)GetStockObject(SYSTEM_FIXED_FONT));
    SIZE size;
    BOOL ok = GetTextExtentPoint32W(v->memdc, wide, n, &size);
    SelectObject(v->memdc, old_font);
    return ok ? (int)size.cx : 0;
}

int vbe_win32_font_height(vbe_win32 *v, HFONT font) {
    if (!v || !v->ready) return 0;
    HGDIOBJ old_font = SelectObject(v->memdc, font ? font : (HFONT)GetStockObject(SYSTEM_FIXED_FONT));
    TEXTMETRICW tm;
    BOOL ok = GetTextMetricsW(v->memdc, &tm);
    SelectObject(v->memdc, old_font);
    if (!ok) return 0;
    return (int)(tm.tmHeight + tm.tmExternalLeading);
}
