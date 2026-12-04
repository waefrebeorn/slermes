#ifndef VBE_WIN32_H
#define VBE_WIN32_H

/* A Win32 implementation of the .WET backend contract (vbe_interface.h): six functions, a DIB
 * section, and GDI for glyphs.
 *
 * This is the piece that stands where SDL2's software renderer and SDL2_ttf stand today: the same
 * six calls WET's backend makes, drawing into a 32-bit top-down DIB whose pixels this code owns,
 * with real text through GDI instead of a hand-rolled rasteriser. Presenting is a BitBlt to the
 * window's DC.
 *
 * Colours are 0xRRGGBB words, as WetColor is. Nothing here allocates per call.
 */

#include <stdint.h>
#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    HWND hwnd;
    HDC memdc;
    HBITMAP dib;
    HBITMAP old_bitmap;
    uint32_t *px;          /* BGRA, top-down: px[y*w + x] */
    int w, h;
    HFONT font;
    int font_scale;
    int ready;
} vbe_win32;

int vbe_win32_init(vbe_win32 *v, int w, int h);
void vbe_win32_shutdown(vbe_win32 *v);
int vbe_win32_resize(vbe_win32 *v, int w, int h);
int vbe_win32_present(vbe_win32 *v);                 /* BitBlt to v->hwnd */
uint32_t vbe_win32_pixel(const vbe_win32 *v, int x, int y);

/* The WET backend contract. */
void vbe_clear(uint32_t color);
void vbe_fill_rect(int x, int y, int w, int h, uint32_t color);
void vbe_rect(int x, int y, int w, int h, uint32_t color);
void vbe_hline(int x1, int x2, int y, uint32_t color);
void vbe_draw_text(int x, int y, const char *s, uint32_t color, int scale);
int vbe_text_width(const char *s, int scale);

/* Font-explicit forms. WET's contract passes a scale and lets the backend pick the face; slermes'
 * own chrome carries four fonts (regular, mono, small, bold) and needs to name them. Both paths draw
 * into the same surface with the same colour contract. */
void vbe_win32_text(vbe_win32 *v, int x, int y, const char *s, uint32_t color, HFONT font);
void vbe_win32_text_clipped(vbe_win32 *v, int x, int y, const char *s, uint32_t color, HFONT font, int clip_w);
int  vbe_win32_text_width_font(vbe_win32 *v, const char *s, HFONT font);
int  vbe_win32_font_height(vbe_win32 *v, HFONT font);

/* Binds the six calls to a surface. The contract is global because vbe_interface.h is, and a
 * process hosts one window. */
void vbe_win32_bind(vbe_win32 *v);

#ifdef __cplusplus
}
#endif

#endif
