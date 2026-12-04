/* vbe_selftest: the six WET backend calls, checked against the pixels they claim to produce.
 *
 * Runs with no window and no message loop -- the surface is a DIB, so every assertion reads back the
 * same bytes a present would BitBlt. That is the property the earlier SDL path did not have: testing
 * it needed a display.
 *
 * Usage: vbe_selftest  -> exit 0 when every check passes.
 */
#include <stdio.h>
#include <string.h>

#include "vbe_win32.h"

static int failures;

static void expect_pixel(const char *what, uint32_t got, uint32_t want) {
    if (got != want) {
        printf("FAIL %s: got 0x%06lx want 0x%06lx\n", what, (unsigned long)got, (unsigned long)want);
        failures++;
    } else {
        printf("PASS %s\n", what);
    }
}

static void expect(const char *what, int cond) {
    if (!cond) {
        printf("FAIL %s\n", what);
        failures++;
    } else {
        printf("PASS %s\n", what);
    }
}

static int changed_pixels(vbe_win32 *v, int x, int y, int w, int h, uint32_t against) {
    int n = 0;
    for (int yy = y; yy < y + h; yy++)
        for (int xx = x; xx < x + w; xx++)
            if (vbe_win32_pixel(v, xx, yy) != against) n++;
    return n;
}

int main(void) {
    vbe_win32 v;
    if (vbe_win32_init(&v, 64, 40) != 0) {
        printf("FAIL vbe_win32_init\n");
        return 1;
    }
    vbe_win32_bind(&v);

    vbe_clear(0x102030);
    expect_pixel("clear writes the corner", vbe_win32_pixel(&v, 0, 0), 0x102030);
    expect_pixel("clear writes the far corner", vbe_win32_pixel(&v, 63, 39), 0x102030);
    expect_pixel("no channel swap", vbe_win32_pixel(&v, 5, 5), 0x102030);

    vbe_fill_rect(10, 10, 20, 4, 0xff0000);
    expect_pixel("fill_rect inside", vbe_win32_pixel(&v, 10, 10), 0xff0000);
    expect_pixel("fill_rect last row", vbe_win32_pixel(&v, 29, 13), 0xff0000);
    expect_pixel("fill_rect stops one past the width", vbe_win32_pixel(&v, 30, 10), 0x102030);
    expect_pixel("fill_rect stops one past the height", vbe_win32_pixel(&v, 10, 14), 0x102030);

    /* a zero-size or negative rect must be a no-op, not a wrap into other rows */
    vbe_fill_rect(0, 0, 0, 5, 0x00ff00);
    vbe_fill_rect(0, 0, -5, -5, 0x00ff00);
    expect_pixel("empty rect draws nothing", vbe_win32_pixel(&v, 0, 0), 0x102030);

    vbe_clear(0x000000);
    vbe_rect(2, 2, 10, 6, 0x00ff00);
    expect_pixel("rect top-left corner", vbe_win32_pixel(&v, 2, 2), 0x00ff00);
    expect_pixel("rect bottom-right corner", vbe_win32_pixel(&v, 11, 7), 0x00ff00);
    expect_pixel("rect top edge", vbe_win32_pixel(&v, 7, 2), 0x00ff00);
    expect_pixel("rect bottom edge", vbe_win32_pixel(&v, 7, 7), 0x00ff00);
    expect_pixel("rect left edge", vbe_win32_pixel(&v, 2, 5), 0x00ff00);
    expect_pixel("rect right edge", vbe_win32_pixel(&v, 11, 5), 0x00ff00);
    expect_pixel("rect interior is empty", vbe_win32_pixel(&v, 7, 5), 0x000000);

    vbe_clear(0x000000);
    vbe_hline(5, 9, 20, 0xffffff);
    expect_pixel("hline first pixel", vbe_win32_pixel(&v, 5, 20), 0xffffff);
    expect_pixel("hline last pixel", vbe_win32_pixel(&v, 9, 20), 0xffffff);
    expect_pixel("hline stops at the end", vbe_win32_pixel(&v, 10, 20), 0x000000);
    vbe_hline(9, 5, 21, 0xffffff);      /* reversed arguments are the same line */
    expect_pixel("hline accepts a reversed range", vbe_win32_pixel(&v, 5, 21), 0xffffff);

    /* clipping: nothing may be written outside the surface */
    vbe_clear(0x000000);
    vbe_fill_rect(-4, -4, 8, 8, 0xff00ff);
    expect_pixel("fill_rect clips at the origin", vbe_win32_pixel(&v, 0, 0), 0xff00ff);
    expect_pixel("fill_rect clips past the edge", vbe_win32_pixel(&v, 3, 3), 0xff00ff);
    vbe_fill_rect(60, 36, 20, 20, 0xff00ff);
    expect_pixel("fill_rect clips at the far edge", vbe_win32_pixel(&v, 63, 39), 0xff00ff);

    /* text: real glyphs, so the pixels change and the width is a real measurement */
    vbe_clear(0x000000);
    int w8 = vbe_text_width("Hello", 1);
    int w16 = vbe_text_width("Hello", 2);
    expect("text_width is positive", w8 > 0);
    expect("a bigger scale is wider", w16 > w8);
    expect("an empty string is zero wide", vbe_text_width("", 1) == 0);

    vbe_draw_text(2, 2, "Hello", 0xffffff, 1);
    int lit = changed_pixels(&v, 0, 0, 64, 40, 0x000000);
    expect("draw_text lights pixels", lit > 10);

    vbe_clear(0x000000);
    vbe_draw_text(0, 0, "", 0xffffff, 1);
    expect("empty draw_text is a no-op", changed_pixels(&v, 0, 0, 64, 40, 0x000000) == 0);

    vbe_clear(0x000000);
    vbe_draw_text(0, 0, "h\xc3\xa9llo", 0xffffff, 1);        /* UTF-8 é */
    expect("UTF-8 text draws", changed_pixels(&v, 0, 0, 64, 40, 0x000000) > 10);

    /* resize keeps the binding usable and the content addressable */
    expect("resize succeeds", vbe_win32_resize(&v, 80, 50) == 0);
    vbe_win32_bind(&v);
    vbe_clear(0x123456);
    expect_pixel("resize keeps the surface addressable", vbe_win32_pixel(&v, 79, 49), 0x123456);

    printf(failures ? "FAILURES %d\n" : "ALL PASS\n", failures);
    vbe_win32_shutdown(&v);
    return failures ? 1 : 0;
}
