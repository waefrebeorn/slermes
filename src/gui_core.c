/*
 * gui_core.c — Slermes Custom GUI Framework Implementation
 *
 * The window, the pixels and the glyphs are Win32's: a DIB surface from lib/libwin32ui/vbe_win32.c
 * (the same six-call contract .WET's backend uses) blitted to an HWND, and GDI for text. What
 * changed is the platform layer only — every widget, layout, theme and drawing decision is still
 * ours, and the API in gui_core.h is unchanged apart from the font handle becoming opaque.
 *
 * Why this replaces the SDL2 path: SDL2 and SDL2_ttf were imported for a window, a blit and a glyph
 * cache. Those three are exactly what this file now takes from the OS, so two DLLs leave the import
 * table and rendering stops being "ask a library to draw for us".
 *
 * Slermes Electron Desktop exact dark theme palette:
 *   Chrome/chat bg:  #0d0d0e
 *   Sidebar bg:      #0a0a0b
 *   Card bg:         #161618
 *   Text primary:    #e8e8ea  (94% of #17171a)
 *   Text secondary:  #b8b8bb  (74% of #17171a)
 *   Text tertiary:   #88888c  (54% of #17171a)
 *   Accent/blue:     #0053fd
 *   Red:             #e75e78
 *   Green:           #55a583
 *   Cyan:            #6f9ba6
 *   Border:          mix(accent 10%, text 5%) ≈ #222228
 *
 * MIT License — Slermes Fork
 */
#define _GNU_SOURCE
#include "gui_core.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#include "vbe_win32.h"

/* ══════════════════════════════════════════════════════════════════════
 *  Themes — Slermes Electron Desktop Exact Palette
 * ══════════════════════════════════════════════════════════════════════ */
gc_theme_t gc_theme_dark = {
    .bg             = GC_RGB(0x0d, 0x0d, 0x0e),  /* chrome/chat bg — Neutral #0d0d0e */
    .bg_secondary   = GC_RGB(0x0a, 0x0a, 0x0b),  /* sidebar bg — Neutral #0a0a0b */
    .bg_card        = GC_RGB(0x16, 0x16, 0x18),  /* card/editor bg — Neutral #161618 */
    .accent         = GC_RGB(0x00, 0x53, 0xfd),  /* blue accent #0053fd */
    .accent2        = GC_RGB(0x0f, 0x2a, 0x5a),  /* selection highlight */
    .text           = GC_RGB(0xdd, 0xdd, 0xdd),  /* primary text — 94% of #eaeaea on #0d0d0e */
    .text_secondary = GC_RGB(0xb1, 0xb1, 0xb1),  /* secondary text — 74% of #eaeaea on #0d0d0e */
    .text_dim       = GC_RGB(0x85, 0x85, 0x85),  /* tertiary text — 54% of #eaeaea on #0d0d0e */
    .border         = GC_RGB(0x22, 0x22, 0x28),  /* subtle stroke #222228 */
    .border_subtle  = GC_RGB(0x16, 0x16, 0x1a),  /* very subtle #16161a */
    .error          = GC_RGB(0xe7, 0x5e, 0x78),  /* red #e75e78 */
    .warn           = GC_RGB(0xff, 0xbd, 0x38),  /* yellow/warning #ffbd38 */
    .success        = GC_RGB(0x55, 0xa5, 0x83),  /* green #55a583 */
    .cyan           = GC_RGB(0x6f, 0x9b, 0xa6),  /* cyan #6f9ba6 */
    .font_size      = 10,        /* 10pt ≈ 13px at 96dpi — matches Electron body text */
    .sidebar_w      = 237,       /* 14.8125rem */
    .header_h       = 34,        /* TITLEBAR_HEIGHT */
    .statusbar_h    = 20,        /* h-5 */
    .padding        = 16,        /* sidebar-content-inline-padding */
};

gc_theme_t gc_theme_light = {
    .bg             = GC_RGB(0xf8, 0xfa, 0xff),
    .bg_secondary   = GC_RGB(0xf3, 0xf7, 0xff),
    .bg_card        = GC_RGB(0xff, 0xff, 0xff),
    .accent         = GC_RGB(0x00, 0x53, 0xfd),
    .accent2        = GC_RGB(0x0f, 0x2a, 0x5a),
    .text           = GC_RGB(0x17, 0x17, 0x1a),
    .text_secondary = GC_RGB(0x44, 0x44, 0x48),
    .text_dim       = GC_RGB(0x77, 0x77, 0x7a),
    .border         = GC_RGB(0xd0, 0xd0, 0xd4),
    .border_subtle  = GC_RGB(0xe0, 0xe0, 0xe4),
    .error          = GC_RGB(0xcf, 0x2d, 0x56),
    .warn           = GC_RGB(0xc0, 0x85, 0x32),
    .success        = GC_RGB(0x1f, 0x8a, 0x65),
    .cyan           = GC_RGB(0x4c, 0x7f, 0x8c),
    .font_size      = 10,
    .sidebar_w      = 237,
    .header_h       = 34,
    .statusbar_h    = 20,
    .padding        = 16,
};

/* ── Solarized Dark ──────────────────────────────────────────────── */
gc_theme_t gc_theme_solarized = {
    .bg             = GC_RGB(0x00, 0x2b, 0x36),  /* base03 */
    .bg_secondary   = GC_RGB(0x07, 0x36, 0x42),  /* base02 */
    .bg_card        = GC_RGB(0x00, 0x44, 0x58),  /* base01-ish */
    .accent         = GC_RGB(0x26, 0x8b, 0xd2),  /* blue */
    .accent2        = GC_RGB(0x00, 0x65, 0x80),  /* darker blue */
    .text           = GC_RGB(0x93, 0xa1, 0xa1),  /* base1 */
    .text_secondary = GC_RGB(0x83, 0x94, 0x96),  /* base0 */
    .text_dim       = GC_RGB(0x58, 0x6e, 0x75),  /* base00 */
    .border         = GC_RGB(0x00, 0x44, 0x58),
    .border_subtle  = GC_RGB(0x07, 0x36, 0x42),
    .error          = GC_RGB(0xdc, 0x32, 0x2f),  /* red */
    .warn           = GC_RGB(0xb5, 0x89, 0x00),  /* yellow */
    .success        = GC_RGB(0x85, 0x99, 0x00),  /* green */
    .cyan           = GC_RGB(0x2a, 0xa1, 0x98),  /* cyan */
    .font_size      = 10,
    .sidebar_w      = 237,
    .header_h       = 34,
    .statusbar_h    = 20,
    .padding        = 16,
};

/* ── Nord ────────────────────────────────────────────────────────── */
gc_theme_t gc_theme_nord = {
    .bg             = GC_RGB(0x2e, 0x34, 0x40),  /* nord0 */
    .bg_secondary   = GC_RGB(0x3b, 0x42, 0x52),  /* nord1 */
    .bg_card        = GC_RGB(0x43, 0x4c, 0x5e),  /* nord2 */
    .accent         = GC_RGB(0x88, 0xc0, 0xd0),  /* nord8 */
    .accent2        = GC_RGB(0x5e, 0x81, 0xac),  /* nord9 */
    .text           = GC_RGB(0xec, 0xef, 0xf4),  /* nord6 */
    .text_secondary = GC_RGB(0xd8, 0xde, 0xe9),  /* nord4 */
    .text_dim       = GC_RGB(0x61, 0x6e, 0x88),  /* nord3-ish */
    .border         = GC_RGB(0x4c, 0x56, 0x6a),  /* nord3 */
    .border_subtle  = GC_RGB(0x3b, 0x42, 0x52),
    .error          = GC_RGB(0xbf, 0x61, 0x6a),  /* nord11 */
    .warn           = GC_RGB(0xeb, 0xcb, 0x8b),  /* nord13 */
    .success        = GC_RGB(0xa3, 0xbe, 0x8c),  /* nord14 */
    .cyan           = GC_RGB(0x8f, 0xbc, 0xbb),  /* nord7 */
    .font_size      = 10,
    .sidebar_w      = 237,
    .header_h       = 34,
    .statusbar_h    = 20,
    .padding        = 16,
};

/* ══════════════════════════════════════════════════════════════════════
 *  Window state
 * ══════════════════════════════════════════════════════════════════════ */
struct gc_font {
    HFONT h;
    int   height;
};

#define GC_EVENT_QUEUE 256

struct gc_window {
    HWND              hwnd;
    vbe_win32         surface;
    int               w, h;
    gc_theme_t        theme;
    gc_font_t        *font;
    gc_font_t        *font_mono;
    gc_font_t        *font_small;
    gc_font_t        *font_bold;
    uint64_t          frame_start;
    uint32_t          frame_delay_ms;
    bool              running;
    char              title[256];
    gc_event_t        queue[GC_EVENT_QUEUE];
    int               qhead, qtail;
};

static const char *GC_CLASS_NAME = "SlermesGuiCore";
static int gc_class_registered;

/* Metrics need a DC; a surface provides one. The most recently used window is the one that is
 * drawing, and gc_text_width has no window parameter (the original API did not need one either,
 * because TTF_Font carried its own metrics). */
static gc_window_t *g_last_window;

/* ══════════════════════════════════════════════════════════════════════
 *  Event queue, fed by the window procedure
 * ══════════════════════════════════════════════════════════════════════ */
static void push_event(gc_window_t *win, const gc_event_t *ev) {
    int next = (win->qtail + 1) % GC_EVENT_QUEUE;
    if (next == win->qhead) return;      /* full: the oldest event is the one to lose */
    win->queue[win->qtail] = *ev;
    win->qtail = next;
}

static bool pop_event(gc_window_t *win, gc_event_t *ev) {
    if (win->qhead == win->qtail) return false;
    *ev = win->queue[win->qhead];
    win->qhead = (win->qhead + 1) % GC_EVENT_QUEUE;
    return true;
}

/* VK_* to the key code the rest of the tree switches on. Printable keys are their ASCII value, which
 * is what SDLK_'s constants are; the arrow and function blocks get SDL's 0x40000000 scancode bit, so
 * event_handling.c's switch on SDLK_ESCAPE / SDLK_UP / SDLK_t is unchanged. */
static int map_vk(WPARAM vk) {
    if (vk >= 'A' && vk <= 'Z') return (int)(vk - 'A' + 'a');
    if (vk >= '0' && vk <= '9') return (int)vk;
    switch (vk) {
    case VK_BACK:    return SDLK_BACKSPACE;
    case VK_TAB:     return SDLK_TAB;
    case VK_RETURN:  return SDLK_RETURN;
    case VK_ESCAPE:  return SDLK_ESCAPE;
    case VK_UP:      return SDLK_UP;
    case VK_DOWN:    return SDLK_DOWN;
    case VK_LEFT:    return SDLK_LEFT;
    case VK_RIGHT:   return SDLK_RIGHT;
    case VK_HOME:    return SDLK_HOME;
    case VK_END:     return SDLK_END;
    case VK_PRIOR:   return SDLK_PAGEUP;
    case VK_NEXT:    return SDLK_PAGEDOWN;
    case VK_INSERT:  return SDLK_INSERT;
    case VK_DELETE:  return SDLK_DELETE;
    case VK_F1:      return SDLK_F1;
    case VK_F2:      return SDLK_F2;
    case VK_F3:      return SDLK_F3;
    case VK_F4:      return SDLK_F4;
    case VK_F5:      return SDLK_F5;
    case VK_F6:      return SDLK_F6;
    case VK_F7:      return SDLK_F7;
    case VK_F8:      return SDLK_F8;
    case VK_F9:      return SDLK_F9;
    case VK_F10:     return SDLK_F10;
    case VK_F11:     return SDLK_F11;
    case VK_F12:     return SDLK_F12;
    default:         return (int)vk;
    }
}

static int current_mods(void) {
    int mod = 0;
    if (GetKeyState(VK_SHIFT) & 0x8000) mod |= KMOD_SHIFT;
    if (GetKeyState(VK_CONTROL) & 0x8000) mod |= KMOD_CTRL;
    if (GetKeyState(VK_MENU) & 0x8000) mod |= KMOD_ALT;
    return mod;
}

static void utf8_encode(unsigned int cp, char out[8]) {
    if (cp < 0x80) {
        out[0] = (char)cp;
        out[1] = 0;
    } else if (cp < 0x800) {
        out[0] = (char)(0xC0 | (cp >> 6));
        out[1] = (char)(0x80 | (cp & 0x3F));
        out[2] = 0;
    } else if (cp < 0x10000) {
        out[0] = (char)(0xE0 | (cp >> 12));
        out[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
        out[2] = (char)(0x80 | (cp & 0x3F));
        out[3] = 0;
    } else {
        out[0] = (char)(0xF0 | (cp >> 18));
        out[1] = (char)(0x80 | ((cp >> 12) & 0x3F));
        out[2] = (char)(0x80 | ((cp >> 6) & 0x3F));
        out[3] = (char)(0x80 | (cp & 0x3F));
        out[4] = 0;
    }
}

static LRESULT CALLBACK gc_wnd_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
    gc_window_t *win = (gc_window_t *)GetWindowLongPtrA(hwnd, GWLP_USERDATA);

    switch (msg) {
    case WM_CREATE: {
        CREATESTRUCTA *cs = (CREATESTRUCTA *)lparam;
        SetWindowLongPtrA(hwnd, GWLP_USERDATA, (LONG_PTR)cs->lpCreateParams);
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;                       /* the frame is painted in WM_PAINT; no background flash */
    case WM_PAINT: {
        PAINTSTRUCT ps;
        BeginPaint(hwnd, &ps);
        if (win) vbe_win32_present(&win->surface);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_SIZE:
        if (win) {
            int nw = LOWORD(lparam), nh = HIWORD(lparam);
            if (nw > 0 && nh > 0 && (nw != win->w || nh != win->h)) {
                win->w = nw;
                win->h = nh;
                if (vbe_win32_resize(&win->surface, nw, nh) == 0) {
                    win->surface.hwnd = hwnd;
                    vbe_win32_bind(&win->surface);
                }
                gc_event_t ev = {0};
                ev.type = GC_EV_RESIZE;
                ev.resize_w = nw;
                ev.resize_h = nh;
                push_event(win, &ev);
            }
        }
        return 0;
    case WM_CLOSE:
        if (win) {
            gc_event_t ev = {0};
            ev.type = GC_EV_QUIT;
            push_event(win, &ev);
            win->running = false;
        }
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        if (win) win->hwnd = NULL;
        return 0;
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN: {
        if (!win) break;
        gc_event_t ev = {0};
        ev.type = GC_EV_KEY_DOWN;
        ev.key = map_vk(wparam);
        ev.mod = current_mods();
        push_event(win, &ev);
        return 0;
    }
    case WM_KEYUP:
    case WM_SYSKEYUP: {
        if (!win) break;
        gc_event_t ev = {0};
        ev.type = GC_EV_KEY_UP;
        ev.key = map_vk(wparam);
        ev.mod = current_mods();
        push_event(win, &ev);
        return 0;
    }
    case WM_CHAR: {
        if (!win) break;
        unsigned int cp = (unsigned int)wparam;
        /* Control characters arrive here as well; they were key events in the SDL path, and the
         * callers treat them that way. */
        if (cp < 32 || cp == 127) return 0;
        char buf[8];
        utf8_encode(cp, buf);
        gc_event_t ev = {0};
        ev.type = GC_EV_TEXT_INPUT;
        strncpy(ev.text, buf, GC_MAX_TEXT - 1);
        push_event(win, &ev);
        return 0;
    }
    case WM_MOUSEMOVE: {
        if (!win) break;
        gc_event_t ev = {0};
        ev.type = GC_EV_MOUSE_MOVE;
        ev.x = (short)LOWORD(lparam);
        ev.y = (short)HIWORD(lparam);
        push_event(win, &ev);
        return 0;
    }
    case WM_LBUTTONDOWN:
    case WM_RBUTTONDOWN:
    case WM_MBUTTONDOWN:
    case WM_LBUTTONUP:
    case WM_RBUTTONUP:
    case WM_MBUTTONUP: {
        if (!win) break;
        gc_event_t ev = {0};
        bool down = (msg == WM_LBUTTONDOWN || msg == WM_RBUTTONDOWN || msg == WM_MBUTTONDOWN);
        ev.type = down ? GC_EV_MOUSE_DOWN : GC_EV_MOUSE_UP;
        ev.x = (short)LOWORD(lparam);
        ev.y = (short)HIWORD(lparam);
        ev.button = (msg == WM_LBUTTONDOWN || msg == WM_LBUTTONUP) ? 1
                  : (msg == WM_RBUTTONDOWN || msg == WM_RBUTTONUP) ? 3 : 2;
        ev.mod = current_mods();
        push_event(win, &ev);
        return 0;
    }
    case WM_MOUSEWHEEL: {
        if (!win) break;
        POINT pt = { (short)LOWORD(lparam), (short)HIWORD(lparam) };
        ScreenToClient(hwnd, &pt);
        gc_event_t ev = {0};
        ev.type = GC_EV_MOUSE_WHEEL;
        ev.x = pt.x;
        ev.y = pt.y;
        ev.wheel_delta = GET_WHEEL_DELTA_WPARAM(wparam) / WHEEL_DELTA;
        push_event(win, &ev);
        return 0;
    }
    }
    return DefWindowProcA(hwnd, msg, wparam, lparam);
}

/* ══════════════════════════════════════════════════════════════════════
 *  Initialization / Quit
 * ══════════════════════════════════════════════════════════════════════ */
static int gc_refcount = 0;

int gc_init(void) {
    if (gc_refcount > 0) {
        gc_refcount++;
        return 0;
    }
    if (!gc_class_registered) {
        WNDCLASSEXA wc;
        memset(&wc, 0, sizeof wc);
        wc.cbSize = sizeof wc;
        wc.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
        wc.lpfnWndProc = gc_wnd_proc;
        wc.hInstance = GetModuleHandleA(NULL);
        wc.hCursor = LoadCursorA(NULL, (LPCSTR)IDC_ARROW);
        wc.hbrBackground = NULL;
        wc.lpszClassName = GC_CLASS_NAME;
        if (!RegisterClassExA(&wc)) {
            fprintf(stderr, "gui: RegisterClassEx failed: %lu\n", (unsigned long)GetLastError());
            return -1;
        }
        gc_class_registered = 1;
    }
    gc_refcount = 1;
    return 0;
}

void gc_quit(void) {
    if (gc_refcount == 0) return;
    gc_refcount--;
}

/* ══════════════════════════════════════════════════════════════════════
 *  Fonts
 * ══════════════════════════════════════════════════════════════════════ */
static gc_font_t *make_font(const char *face, int pt, int weight, bool fixed) {
    HDC dc = GetDC(NULL);
    int dpi = dc ? GetDeviceCaps(dc, LOGPIXELSY) : 96;
    if (dc) ReleaseDC(NULL, dc);
    if (pt < 6) pt = 6;

    gc_font_t *f = calloc(1, sizeof *f);
    if (!f) return NULL;
    int height = -MulDiv(pt, dpi, 72);
    f->h = CreateFontA(height, 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                       OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                       fixed ? (FIXED_PITCH | FF_MODERN) : (VARIABLE_PITCH | FF_SWISS), face);
    if (!f->h) {
        free(f);
        return NULL;
    }
    f->height = -height;
    return f;
}

static void free_font(gc_font_t *f) {
    if (!f) return;
    if (f->h) DeleteObject(f->h);
    free(f);
}

/* ══════════════════════════════════════════════════════════════════════
 *  Window creation
 * ══════════════════════════════════════════════════════════════════════ */
gc_window_t *gc_create_window(const char *title, int w, int h,
                              const gc_theme_t *theme) {
    gc_window_t *win = calloc(1, sizeof(gc_window_t));
    if (!win) return NULL;

    win->w = w;
    win->h = h;
    win->theme = theme ? *theme : gc_theme_dark;
    strncpy(win->title, title ? title : "Slermes Agent", sizeof(win->title) - 1);
    win->frame_delay_ms = 16;
    win->running = true;

    if (vbe_win32_init(&win->surface, w, h) != 0) {
        fprintf(stderr, "gui: could not create the drawing surface\n");
        free(win);
        return NULL;
    }
    vbe_win32_bind(&win->surface);
    g_last_window = win;

    RECT rc = { 0, 0, w, h };
    AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);

    win->hwnd = CreateWindowExA(0, GC_CLASS_NAME, win->title,
                                WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                                rc.right - rc.left, rc.bottom - rc.top,
                                NULL, NULL, GetModuleHandleA(NULL), win);
    if (!win->hwnd) {
        fprintf(stderr, "gui: CreateWindowEx failed: %lu\n", (unsigned long)GetLastError());
        vbe_win32_shutdown(&win->surface);
        free(win);
        return NULL;
    }
    win->surface.hwnd = win->hwnd;
    ShowWindow(win->hwnd, SW_SHOW);
    UpdateWindow(win->hwnd);

    int fs = win->theme.font_size;
    win->font       = make_font("Segoe UI", fs, FW_NORMAL, false);
    win->font_small = make_font("Segoe UI", fs - 2, FW_NORMAL, false);
    win->font_bold  = make_font("Segoe UI", fs, FW_BOLD, false);
    win->font_mono  = make_font("Consolas", fs, FW_NORMAL, true);
    if (!win->font) {
        /* A face is required for text; the stock font keeps the window usable. */
        win->font = calloc(1, sizeof *win->font);
        if (win->font) {
            win->font->h = (HFONT)GetStockObject(SYSTEM_FONT);
            win->font->height = 16;
        }
    }
    return win;
}

void gc_destroy_window(gc_window_t *win) {
    if (!win) return;
    if (win->hwnd) DestroyWindow(win->hwnd);
    free_font(win->font);
    free_font(win->font_mono);
    free_font(win->font_small);
    free_font(win->font_bold);
    vbe_win32_shutdown(&win->surface);
    if (g_last_window == win) g_last_window = NULL;
    free(win);
}

int gc_window_w(gc_window_t *win) { return win->w; }
int gc_window_h(gc_window_t *win) { return win->h; }
gc_theme_t gc_get_theme(gc_window_t *win) { return win->theme; }
void gc_set_theme(gc_window_t *win, const gc_theme_t *theme) {
    if (theme) win->theme = *theme;
}
void gc_set_title(gc_window_t *win, const char *title) {
    if (!title) return;
    strncpy(win->title, title, sizeof(win->title) - 1);
    win->title[sizeof(win->title) - 1] = '\0';
    if (win->hwnd) SetWindowTextA(win->hwnd, title);
}

/* ══════════════════════════════════════════════════════════════════════
 *  Font helpers
 * ══════════════════════════════════════════════════════════════════════ */
int gc_font_height(gc_font_t *f) {
    if (!f) return 16;
    return f->height > 0 ? f->height : 16;
}

int gc_text_width(gc_font_t *f, const char *text) {
    if (!f || !text) return 0;
    if (!g_last_window) return (int)strlen(text) * 7;   /* no surface yet: fixed-pitch estimate */
    return vbe_win32_text_width_font(&g_last_window->surface, text, f->h);
}

gc_font_t *gc_get_font(gc_window_t *win) { return win ? win->font : NULL; }
gc_font_t *gc_get_font_mono(gc_window_t *win) { return win ? win->font_mono : NULL; }
gc_font_t *gc_get_font_small(gc_window_t *win) { return win ? win->font_small : NULL; }
gc_font_t *gc_get_font_bold(gc_window_t *win) { return win ? win->font_bold : NULL; }

/* ══════════════════════════════════════════════════════════════════════
 *  Drawing API
 * ══════════════════════════════════════════════════════════════════════ */
static uint32_t rgb_of(gc_color_t c) { return c & 0xffffffu; }

void gc_fill_rect(gc_window_t *win, gc_rect_t r, gc_color_t color) {
    if (!win || r.w <= 0 || r.h <= 0) return;
    g_last_window = win;
    vbe_fill_rect(r.x, r.y, r.w, r.h, rgb_of(color));
}

void gc_draw_rect(gc_window_t *win, gc_rect_t r, int bw, gc_color_t color) {
    if (!win || r.w <= 0 || r.h <= 0) return;
    g_last_window = win;
    if (bw <= 1) {
        vbe_rect(r.x, r.y, r.w, r.h, rgb_of(color));
        return;
    }
    for (int i = 0; i < bw; i++) {
        int w = r.w - i * 2, h = r.h - i * 2;
        if (w <= 0 || h <= 0) break;
        vbe_rect(r.x + i, r.y + i, w, h, rgb_of(color));
    }
}

void gc_fill_round_rect(gc_window_t *win, gc_rect_t r, int radius,
                        gc_color_t color) {
    if (!win || r.w <= 0 || r.h <= 0) return;
    if (radius <= 0) {
        gc_fill_rect(win, r, color);
        return;
    }
    g_last_window = win;
    int rad = (radius > r.w / 2 || radius > r.h / 2) ? (r.w < r.h ? r.w / 2 : r.h / 2) : radius;
    uint32_t c = rgb_of(color);

    vbe_fill_rect(r.x + rad, r.y, r.w - 2 * rad, r.h, c);
    vbe_fill_rect(r.x, r.y + rad, rad, r.h - 2 * rad, c);
    vbe_fill_rect(r.x + r.w - rad, r.y + rad, rad, r.h - 2 * rad, c);

    for (int dy = -rad; dy <= rad; dy++) {
        for (int dx = -rad; dx <= rad; dx++) {
            if (dx * dx + dy * dy > rad * rad) continue;
            vbe_fill_rect(r.x + rad + dx, r.y + rad + dy, 1, 1, c);
            vbe_fill_rect(r.x + r.w - rad - 1 + dx, r.y + rad + dy, 1, 1, c);
            vbe_fill_rect(r.x + rad + dx, r.y + r.h - rad - 1 + dy, 1, 1, c);
            vbe_fill_rect(r.x + r.w - rad - 1 + dx, r.y + r.h - rad - 1 + dy, 1, 1, c);
        }
    }
}

void gc_draw_hline(gc_window_t *win, int x, int y, int w, gc_color_t color) {
    if (!win || w <= 0) return;
    g_last_window = win;
    vbe_hline(x, x + w - 1, y, rgb_of(color));
}

void gc_draw_vline(gc_window_t *win, int x, int y, int h, gc_color_t color) {
    if (!win || h <= 0) return;
    g_last_window = win;
    for (int i = 0; i < h; i++) vbe_fill_rect(x, y + i, 1, 1, rgb_of(color));
}

static void render_text(gc_window_t *win, gc_font_t *font,
                        const char *text, int x, int y,
                        gc_color_t color, int clip_w, bool centered,
                        gc_rect_t area) {
    if (!win || !font || !text || !*text) return;
    g_last_window = win;

    if (centered) {
        int tw = vbe_win32_text_width_font(&win->surface, text, font->h);
        int th = gc_font_height(font);
        int cx = area.x + (area.w - tw) / 2;
        int cy = area.y + (area.h - th) / 2;
        vbe_win32_text(&win->surface, cx, cy, text, rgb_of(color), font->h);
        return;
    }
    if (clip_w > 0) {
        vbe_win32_text_clipped(&win->surface, x, y, text, rgb_of(color), font->h, clip_w);
        return;
    }
    vbe_win32_text(&win->surface, x, y, text, rgb_of(color), font->h);
}

void gc_draw_text(gc_window_t *win, gc_font_t *font, const char *text,
                  int x, int y, gc_color_t color) {
    render_text(win, font, text, x, y, color, 0, false, (gc_rect_t){0});
}

void gc_draw_text_clipped(gc_window_t *win, gc_font_t *font, const char *text,
                          int x, int y, int clip_w, gc_color_t color) {
    render_text(win, font, text, x, y, color, clip_w, false, (gc_rect_t){0});
}

void gc_draw_text_centered(gc_window_t *win, gc_font_t *font, const char *text,
                           gc_rect_t area, gc_color_t color) {
    render_text(win, font, text, 0, 0, color, 0, true, area);
}

int gc_draw_text_wrapped(gc_window_t *win, gc_font_t *font, const char *text,
                          int x, int y, int max_w, int line_h,
                          gc_color_t color) {
    if (!win || !font || !text || !*text || max_w <= 0) return 0;
    if (line_h <= 0) line_h = gc_font_height(font) + 2;

    int last_space = -1;
    int line_start = 0;
    int total_h = 0;
    int len = (int)strlen(text);

    for (int i = 0; i <= len; i++) {
        char c = text[i];
        if (c == ' ' || c == '\t') last_space = i - line_start;
        if (c == '\n' || c == '\0' || c == ' ') {
            char tmp[512];
            (void)snprintf(tmp, sizeof(tmp), "%.*s", i - line_start, text + line_start);
            int cw = gc_text_width(font, tmp);
            if (cw > max_w && last_space >= 0) {
                int line_len = last_space;
                char line_buf[512];
                snprintf(line_buf, sizeof(line_buf), "%.*s", line_len, text + line_start);
                render_text(win, font, line_buf, x, y + total_h, color, 0, false, (gc_rect_t){0});
                total_h += line_h;
                line_start += line_len + 1;
                last_space = -1;
                i = line_start;
                continue;
            }
        }
        if (c == '\n') {
            char line_buf[512];
            snprintf(line_buf, sizeof(line_buf), "%.*s", i - line_start, text + line_start);
            render_text(win, font, line_buf, x, y + total_h, color, 0, false, (gc_rect_t){0});
            total_h += line_h;
            line_start = i + 1;
            last_space = -1;
            continue;
        }
        if (c == '\0' && i > line_start) {
            char line_buf[512];
            snprintf(line_buf, sizeof(line_buf), "%s", text + line_start);
            render_text(win, font, line_buf, x, y + total_h, color, 0, false, (gc_rect_t){0});
            total_h += line_h;
        }
    }
    return total_h;
}

/* ══════════════════════════════════════════════════════════════════════
 *  Events
 * ══════════════════════════════════════════════════════════════════════ */
int gc_poll_event(gc_window_t *win, gc_event_t *ev) {
    if (!win || !ev) return 0;

    MSG msg;
    while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);      /* turns WM_KEYDOWN into WM_CHAR for text input */
        DispatchMessageA(&msg);
    }
    return pop_event(win, ev) ? 1 : 0;
}

/* ══════════════════════════════════════════════════════════════════════
 *  Frame control
 * ══════════════════════════════════════════════════════════════════════ */
void gc_begin_frame(gc_window_t *win) {
    if (!win) return;
    win->frame_start = gc_now_ms();
    g_last_window = win;
    vbe_clear(rgb_of(win->theme.bg));
}

void gc_end_frame(gc_window_t *win) {
    if (!win) return;
    InvalidateRect(win->hwnd, NULL, FALSE);
    UpdateWindow(win->hwnd);
    if (win->frame_delay_ms > 0) {
        uint64_t elapsed = gc_now_ms() - win->frame_start;
        if (elapsed < win->frame_delay_ms) Sleep((DWORD)(win->frame_delay_ms - elapsed));
    }
}

void gc_set_fps(gc_window_t *win, int fps) {
    if (!win) return;
    win->frame_delay_ms = fps > 0 ? (uint32_t)(1000 / fps) : 0;
}

uint64_t gc_now_ms(void) {
    return GetTickCount64();
}

/* A 24-bit BMP, bottom-up, read out of the surface. SDL_SaveBMP used to write this; the format is a
 * 54-byte header and BGR rows padded to four bytes, which is less code than a dependency. */
void gc_save_screenshot(gc_window_t *win, const char *path) {
    if (!win || !win->surface.ready || !path) return;

    int w = win->surface.w, h = win->surface.h;
    int row = (w * 3 + 3) & ~3;
    unsigned char *pixels = calloc((size_t)row * (size_t)h, 1);
    if (!pixels) return;

    for (int y = 0; y < h; y++) {
        unsigned char *dst = pixels + (size_t)(h - 1 - y) * (size_t)row;
        for (int x = 0; x < w; x++) {
            uint32_t c = win->surface.px[(size_t)y * w + x];
            dst[x * 3 + 0] = (unsigned char)(c & 0xff);
            dst[x * 3 + 1] = (unsigned char)((c >> 8) & 0xff);
            dst[x * 3 + 2] = (unsigned char)((c >> 16) & 0xff);
        }
    }

    FILE *fp = fopen(path, "wb");
    if (!fp) {
        free(pixels);
        fprintf(stderr, "screenshot: cannot write %s\n", path);
        return;
    }

    unsigned char header[54] = {0};
    unsigned int file_size = 54u + (unsigned int)row * (unsigned int)h;
    unsigned int offset = 54, hsize = 40, imgsize = (unsigned int)row * (unsigned int)h;
    int bw = w, bh = h;
    unsigned short planes = 1, bpp = 24;

    header[0] = 'B';
    header[1] = 'M';
    memcpy(header + 2, &file_size, 4);
    memcpy(header + 10, &offset, 4);
    memcpy(header + 14, &hsize, 4);
    memcpy(header + 18, &bw, 4);
    memcpy(header + 22, &bh, 4);
    memcpy(header + 26, &planes, 2);
    memcpy(header + 28, &bpp, 2);
    memcpy(header + 34, &imgsize, 4);

    fwrite(header, 1, sizeof header, fp);
    fwrite(pixels, 1, (size_t)row * (size_t)h, fp);
    fclose(fp);
    free(pixels);
    fprintf(stderr, "screenshot: %s (%dx%d)\n", path, w, h);
}
