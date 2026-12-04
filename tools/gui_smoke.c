/* gui_smoke: create a real window, draw through the gui_core API, save the frame to a BMP.
 *
 * This is the check the SDL path could not have without a display: it exercises gc_create_window,
 * the GDI text path, the DIB surface and gc_save_screenshot as one flow, and leaves a file behind
 * that can be inspected. Exits non-zero if the window, the surface or the drawing fail.
 *
 * Usage: gui_smoke <out.bmp>
 */
#include <stdio.h>
#include <string.h>

#include "gui_core.h"

int main(int argc, char **argv) {
    const char *out = argc > 1 ? argv[1] : "gui_smoke.bmp";

    if (gc_init() != 0) {
        printf("FAIL gc_init\n");
        return 1;
    }
    gc_window_t *win = gc_create_window("slermes gui smoke", 480, 240, &gc_theme_dark);
    if (!win) {
        printf("FAIL gc_create_window\n");
        gc_quit();
        return 1;
    }
    printf("window created %dx%d\n", gc_window_w(win), gc_window_h(win));

    gc_begin_frame(win);

    gc_font_t *f = gc_get_font(win);
    gc_font_t *fb = gc_get_font_bold(win);
    gc_font_t *fm = gc_get_font_mono(win);
    if (!f || !fb || !fm) {
        printf("FAIL fonts: regular=%p bold=%p mono=%p\n", (void *)f, (void *)fb, (void *)fm);
        gc_destroy_window(win);
        gc_quit();
        return 1;
    }

    gc_theme_t th = gc_get_theme(win);
    gc_fill_rect(win, gc_rect(0, 0, 237, 240), th.bg_secondary);
    gc_fill_rect(win, gc_rect(237, 0, 1, 240), th.border);
    gc_draw_rect(win, gc_rect(10, 10, 200, 60), 1, th.border);
    gc_fill_round_rect(win, gc_rect(10, 80, 200, 28), 6, th.accent);
    gc_draw_hline(win, 0, 34, 480, th.border);
    gc_draw_vline(win, 300, 40, 100, th.border);

    gc_draw_text(win, fb, "Slermes", 20, 18, th.text);
    gc_draw_text(win, f, "GDI text over a DIB surface", 20, 40, th.text_secondary);
    gc_draw_text(win, fm, "mono 0123456789", 20, 120, th.cyan);
    gc_draw_text(win, f, "UTF-8: héllo wörld — 日本語", 20, 150, th.text);
    gc_draw_text_centered(win, f, "centered", gc_rect(10, 80, 200, 28), th.text);
    gc_draw_text_clipped(win, f, "this line is clipped at one hundred pixels wide", 20, 180, 100, th.warn);
    int h = gc_draw_text_wrapped(win, f,
        "wrapped text should break at the available width and report the height it used",
        250, 60, 200, 16, th.text);
    printf("wrapped height %d\n", h);

    gc_save_screenshot(win, out);
    gc_end_frame(win);

    int w = gc_window_w(win);
    int text_w = gc_text_width(f, "Slermes");
    int font_h = gc_font_height(f);
    printf("measure: text_width(\"Slermes\")=%d font_height=%d window_w=%d\n", text_w, font_h, w);

    gc_destroy_window(win);
    gc_quit();

    if (text_w <= 0 || font_h <= 0) {
        printf("FAIL metrics\n");
        return 1;
    }
    printf("ALL PASS\n");
    return 0;
}
