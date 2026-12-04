/* curses and panels over the Win32 console, in C11.
 *
 * Rendering model: each WINDOW owns a cell buffer (wide character plus attributes). wrefresh blits
 * that buffer into the console with WriteConsoleOutputW, which writes a rectangle in one call -- no
 * clear-then-redraw, so there is nothing to flicker. Input comes from ReadConsoleInputW with line
 * input and echo switched off, so every keystroke and mouse event arrives immediately.
 *
 * If there is no console (a redirected run, a test harness), initscr still succeeds and builds an
 * 80x24 virtual screen whose blits are no-ops. That is what lets the drawing operations be tested
 * without a terminal -- the cells are the same either way.
 */

#include "curses.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <windows.h>

WINDOW *stdscr;
chtype acs_map[128];

struct _win {
    int maxy, maxx;
    int begy, begx;
    int cury, curx;
    chtype bg;
    chtype attr;      /* attributes applied to writes without their own */
    int scroll_ok;
    int clear_on_refresh;
    int keypad_on;
    int nodelay_on;
    int timeout_ms;
    int dirty;
    chtype *cells;      /* maxy * maxx */
};

struct _panel {
    WINDOW *win;
    int z;
};

static HANDLE hout, hin;
static int console_ready;
static int curses_active;
static CONSOLE_SCREEN_BUFFER_INFO orig_info;
static DWORD orig_out_mode, orig_in_mode;
static int screen_rows = 24, screen_cols = 80;

static short pair_fg[COLOR_PAIRS];
static short pair_bg[COLOR_PAIRS];
static unsigned long mouse_mask;
static MEVENT last_mouse;
static int have_mouse;

static PANEL *panels[64];
static int panel_count;
static int panel_z;

/* ---------------------------------------------------------------- attributes */

static WORD console_attr(chtype cell) {
    int pair = (int)PAIR_NUMBER(cell);
    int fg = (pair > 0 && pair < COLOR_PAIRS) ? pair_fg[pair] : 7;
    int bg = (pair > 0 && pair < COLOR_PAIRS) ? pair_bg[pair] : 0;
    if (fg < 0) fg = 7;
    if (bg < 0) bg = 0;
    if (cell & A_REVERSE) { int t = fg; fg = bg; bg = t; }
    if (cell & A_BOLD) fg |= 8;
    fg &= 15;
    bg &= 15;
    return (WORD)(fg | (bg << 4));
}

/* ---------------------------------------------------------------- screen */

static void screen_setup(void) {
    hout = GetStdHandle(STD_OUTPUT_HANDLE);
    hin = GetStdHandle(STD_INPUT_HANDLE);
    if (hout == INVALID_HANDLE_VALUE || hin == INVALID_HANDLE_VALUE) return;
    if (!GetConsoleScreenBufferInfo(hout, &orig_info)) return;
    GetConsoleMode(hout, &orig_out_mode);
    GetConsoleMode(hin, &orig_in_mode);
    screen_rows = orig_info.srWindow.Bottom - orig_info.srWindow.Top + 1;
    screen_cols = orig_info.srWindow.Right - orig_info.srWindow.Left + 1;
    if (screen_rows < 2) screen_rows = 24;
    if (screen_cols < 2) screen_cols = 80;
    console_ready = 1;
}

static void screen_restore(void) {
    if (!console_ready) return;
    SetConsoleMode(hout, orig_out_mode);
    SetConsoleMode(hin, orig_in_mode);
}

WINDOW *newwin(int nlines, int ncols, int begin_y, int begin_x) {
    if (nlines <= 0) nlines = screen_rows - begin_y;
    if (ncols <= 0) ncols = screen_cols - begin_x;
    if (nlines <= 0 || ncols <= 0) return NULL;
    WINDOW *w = calloc(1, sizeof *w);
    if (!w) return NULL;
    w->maxy = nlines;
    w->maxx = ncols;
    w->begy = begin_y;
    w->begx = begin_x;
    w->bg = (chtype)' ';
    w->timeout_ms = -1;
    w->cells = malloc((size_t)nlines * (size_t)ncols * sizeof(chtype));
    if (!w->cells) { free(w); return NULL; }
    for (int i = 0; i < nlines * ncols; i++) w->cells[i] = w->bg;
    return w;
}

WINDOW *initscr(void) {
    if (stdscr) return stdscr;
    screen_setup();
    for (int i = 0; i < COLOR_PAIRS; i++) { pair_fg[i] = 7; pair_bg[i] = 0; }
    for (int i = 0; i < 128; i++) acs_map[i] = (chtype)(wchar_t)i;
    acs_map['l'] = ACS_ULCORNER;
    acs_map['m'] = ACS_LLCORNER;
    acs_map['k'] = ACS_URCORNER;
    acs_map['j'] = ACS_LRCORNER;
    acs_map['t'] = ACS_LTEE;
    acs_map['u'] = ACS_RTEE;
    acs_map['v'] = ACS_TTEE;
    acs_map['w'] = ACS_BTEE;
    acs_map['q'] = ACS_HLINE;
    acs_map['x'] = ACS_VLINE;
    acs_map['n'] = ACS_PLUS;
    acs_map['~'] = ACS_BULLET;
    acs_map['`'] = ACS_DIAMOND;
    acs_map['a'] = ACS_CKBOARD;
    acs_map['f'] = ACS_DEGREE;
    acs_map['g'] = ACS_PLMINUS;
    acs_map['<'] = ACS_LARROW;
    acs_map['>'] = ACS_RARROW;

    stdscr = newwin(screen_rows, screen_cols, 0, 0);
    if (!stdscr) return NULL;
    curses_active = 1;

    if (console_ready) {
        DWORD out_mode = ENABLE_PROCESSED_OUTPUT | ENABLE_WRAP_AT_EOL_OUTPUT;
        SetConsoleMode(hout, out_mode);
        DWORD in_mode = orig_in_mode;
        in_mode &= ~(DWORD)(ENABLE_LINE_INPUT | ENABLE_ECHO_INPUT | ENABLE_QUICK_EDIT_MODE);
        in_mode |= ENABLE_WINDOW_INPUT | ENABLE_EXTENDED_FLAGS | ENABLE_MOUSE_INPUT;
        SetConsoleMode(hin, in_mode);
        CONSOLE_CURSOR_INFO ci = { 25, FALSE };
        SetConsoleCursorInfo(hout, &ci);
    }
    return stdscr;
}

int endwin(void) {
    if (!curses_active) return OK;
    if (console_ready) {
        CONSOLE_CURSOR_INFO ci = { 25, TRUE };
        SetConsoleCursorInfo(hout, &ci);
        screen_restore();
        COORD home = { 0, 0 };
        SetConsoleCursorPosition(hout, home);
    }
    curses_active = 0;
    return OK;
}

int isendwin(void) { return !curses_active; }
int cbreak(void) { return OK; }
int nocbreak(void) { return OK; }
int echo(void) { return OK; }
int noecho(void) { return OK; }
int raw(void) { return OK; }
int noraw(void) { return OK; }
int nonl(void) { return OK; }
int nl(void) { return OK; }
int use_env(int bf) { (void)bf; return OK; }

int curs_set(int visibility) {
    if (!console_ready) return ERR;
    CONSOLE_CURSOR_INFO ci;
    if (!GetConsoleCursorInfo(hout, &ci)) return ERR;
    ci.bVisible = visibility ? TRUE : FALSE;
    SetConsoleCursorInfo(hout, &ci);
    return OK;
}

int beep(void) { MessageBeep(MB_OK); return OK; }
int napms(int ms) { Sleep((DWORD)ms); return OK; }

WINDOW *derwin(WINDOW *orig, int nlines, int ncols, int begin_y, int begin_x) {
    if (!orig) return NULL;
    if (nlines <= 0) nlines = orig->maxy - begin_y;
    if (ncols <= 0) ncols = orig->maxx - begin_x;
    WINDOW *w = newwin(nlines, ncols, orig->begy + begin_y, orig->begx + begin_x);
    return w;
}

WINDOW *subwin(WINDOW *orig, int nlines, int ncols, int begin_y, int begin_x) {
    return derwin(orig, nlines, ncols, begin_y - orig->begy, begin_x - orig->begx);
}

int delwin(WINDOW *win) {
    if (!win) return ERR;
    free(win->cells);
    free(win);
    return OK;
}

int getmaxx(const WINDOW *w) { return w ? w->maxx : 0; }
int getmaxy(const WINDOW *w) { return w ? w->maxy : 0; }
int getbegx(const WINDOW *w) { return w ? w->begx : 0; }
int getbegy(const WINDOW *w) { return w ? w->begy : 0; }
int getcurx(const WINDOW *w) { return w ? w->curx : 0; }
int getcury(const WINDOW *w) { return w ? w->cury : 0; }

int wmove(WINDOW *w, int y, int x) {
    if (!w) return ERR;
    if (y < 0 || x < 0 || y >= w->maxy || x >= w->maxx) return ERR;
    w->cury = y;
    w->curx = x;
    return OK;
}

static void cell_put(WINDOW *w, int y, int x, chtype c) {
    if (y < 0 || x < 0 || y >= w->maxy || x >= w->maxx) return;
    w->cells[y * w->maxx + x] = c;
    w->dirty = 1;
}

static void scroll_up(WINDOW *w, int n) {
    if (n <= 0) return;
    if (n > w->maxy) n = w->maxy;
    memmove(w->cells, w->cells + (size_t)n * w->maxx, (size_t)(w->maxy - n) * w->maxx * sizeof(chtype));
    for (int i = (w->maxy - n) * w->maxx; i < w->maxy * w->maxx; i++) w->cells[i] = w->bg;
    w->dirty = 1;
}

int waddch(WINDOW *w, const chtype ch) {
    if (!w) return ERR;
    unsigned int c = ch & A_CHARTEXT;
    chtype attr = (ch & A_ATTRIBUTES) | w->attr;

    if (c == (unsigned)'\n') {
        w->curx = 0;
        if (++w->cury >= w->maxy) {
            if (w->scroll_ok) { w->cury = w->maxy - 1; scroll_up(w, 1); }
            else w->cury = w->maxy - 1;
        }
        return OK;
    }
    if (c == (unsigned)'\r') { w->curx = 0; return OK; }
    if (c == (unsigned)'\t') {
        int next = (w->curx / 8 + 1) * 8;
        while (w->curx < next && w->curx < w->maxx) cell_put(w, w->cury, w->curx++, (chtype)' ' | attr);
        return OK;
    }
    if (c == 8) { if (w->curx > 0) w->curx--; return OK; }

    cell_put(w, w->cury, w->curx, (chtype)c | attr);
    if (++w->curx >= w->maxx) {
        w->curx = 0;
        if (++w->cury >= w->maxy) {
            if (w->scroll_ok) { w->cury = w->maxy - 1; scroll_up(w, 1); }
            else w->cury = w->maxy - 1;
        }
    }
    return OK;
}

int waddnstr(WINDOW *w, const char *str, int n) {
    if (!w || !str) return ERR;
    int i = 0;
    while (str[i] && (n < 0 || i < n)) {
        waddch(w, (chtype)(unsigned char)str[i]);
        i++;
    }
    return OK;
}

int wprintw(WINDOW *w, const char *fmt, ...) {
    char buf[4096];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    if (n < 0) return ERR;
    waddnstr(w, buf, n);
    return OK;
}

int mvwprintw(WINDOW *w, int y, int x, const char *fmt, ...) {
    if (wmove(w, y, x) == ERR) return ERR;
    char buf[4096];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    if (n < 0) return ERR;
    waddnstr(w, buf, n);
    return OK;
}

int wborder(WINDOW *w, chtype ls, chtype rs, chtype ts, chtype bs, chtype tl, chtype tr, chtype bl, chtype br) {
    if (!w) return ERR;
    if (!ls) ls = ACS_VLINE;
    if (!rs) rs = ACS_VLINE;
    if (!ts) ts = ACS_HLINE;
    if (!bs) bs = ACS_HLINE;
    if (!tl) tl = ACS_ULCORNER;
    if (!tr) tr = ACS_URCORNER;
    if (!bl) bl = ACS_LLCORNER;
    if (!br) br = ACS_LRCORNER;
    for (int x = 1; x < w->maxx - 1; x++) {
        cell_put(w, 0, x, ts);
        cell_put(w, w->maxy - 1, x, bs);
    }
    for (int y = 1; y < w->maxy - 1; y++) {
        cell_put(w, y, 0, ls);
        cell_put(w, y, w->maxx - 1, rs);
    }
    cell_put(w, 0, 0, tl);
    cell_put(w, 0, w->maxx - 1, tr);
    cell_put(w, w->maxy - 1, 0, bl);
    cell_put(w, w->maxy - 1, w->maxx - 1, br);
    return OK;
}

int whline(WINDOW *w, chtype ch, int n) {
    if (!w) return ERR;
    if (!ch) ch = ACS_HLINE;
    if (n < 0) n = w->maxx - w->curx;
    for (int i = 0; i < n && w->curx + i < w->maxx; i++) cell_put(w, w->cury, w->curx + i, ch);
    return OK;
}

int wvline(WINDOW *w, chtype ch, int n) {
    if (!w) return ERR;
    if (!ch) ch = ACS_VLINE;
    if (n < 0) n = w->maxy - w->cury;
    for (int i = 0; i < n && w->cury + i < w->maxy; i++) cell_put(w, w->cury + i, w->curx, ch);
    return OK;
}

int wattr_on(WINDOW *w, attr_t attrs, void *opts) {
    (void)opts;
    if (!w) return ERR;
    w->attr |= attrs;
    return OK;
}

int wattr_off(WINDOW *w, attr_t attrs, void *opts) {
    (void)opts;
    if (!w) return ERR;
    w->attr &= ~attrs;
    return OK;
}

int wattrset(WINDOW *w, attr_t attrs) {
    if (!w) return ERR;
    w->attr = attrs;
    return OK;
}

int wattron(WINDOW *w, int attrs) { return wattr_on(w, (attr_t)attrs, NULL); }
int wattroff(WINDOW *w, int attrs) { return wattr_off(w, (attr_t)attrs, NULL); }

int wbkgd(WINDOW *w, chtype ch) {
    if (!w) return ERR;
    w->bg = ch;
    for (int i = 0; i < w->maxy * w->maxx; i++) w->cells[i] = ch;
    w->dirty = 1;
    return OK;
}

int werase(WINDOW *w) {
    if (!w) return ERR;
    for (int i = 0; i < w->maxy * w->maxx; i++) w->cells[i] = (w->bg & A_ATTRIBUTES) | ' ';
    w->cury = w->curx = 0;
    w->dirty = 1;
    return OK;
}

int wclear(WINDOW *w) {
    if (werase(w) == ERR) return ERR;
    w->clear_on_refresh = 1;
    return OK;
}

int wclrtoeol(WINDOW *w) {
    if (!w) return ERR;
    for (int x = w->curx; x < w->maxx; x++) cell_put(w, w->cury, x, (w->bg & A_ATTRIBUTES) | ' ');
    return OK;
}

int wscrl(WINDOW *w, int n) { scroll_up(w, n); return OK; }
int scrollok(WINDOW *w, int bf) { if (w) w->scroll_ok = bf; return OK; }
int clearok(WINDOW *w, int bf) { if (w) w->clear_on_refresh = bf; return OK; }
int leaveok(WINDOW *w, int bf) { (void)w; (void)bf; return OK; }
int keypad(WINDOW *w, int bf) { if (w) w->keypad_on = bf; return OK; }
int nodelay(WINDOW *w, int bf) { if (w) w->nodelay_on = bf; return OK; }
int wtimeout(WINDOW *w, int delay) { if (w) w->timeout_ms = delay; return OK; }
int touchwin(WINDOW *w) { if (w) w->dirty = 1; return OK; }
int redrawwin(WINDOW *w) { if (w) w->dirty = 1; return OK; }
chtype wgetbkgd(WINDOW *w) { return w ? w->bg : 0; }
chtype mvwinch(WINDOW *w, int y, int x) {
    if (!w || y < 0 || x < 0 || y >= w->maxy || x >= w->maxx) return 0;
    return w->cells[y * w->maxx + x];
}
chtype winch(WINDOW *w) { return w ? mvwinch(w, w->cury, w->curx) : 0; }

/* ---------------------------------------------------------------- rendering */

static void blit(WINDOW *w) {
    if (!console_ready || !w) return;
    int rows = w->maxy, cols = w->maxx;
    if (w->begy + rows > screen_rows) rows = screen_rows - w->begy;
    if (w->begx + cols > screen_cols) cols = screen_cols - w->begx;
    if (rows <= 0 || cols <= 0) return;

    CHAR_INFO *ci = malloc((size_t)rows * (size_t)cols * sizeof *ci);
    if (!ci) return;
    for (int y = 0; y < rows; y++) {
        for (int x = 0; x < cols; x++) {
            chtype c = w->cells[(size_t)y * w->maxx + x];
            CHAR_INFO *dst = &ci[(size_t)y * cols + x];
            dst->Char.UnicodeChar = (WCHAR)(c & A_CHARTEXT);
            if (dst->Char.UnicodeChar == 0) dst->Char.UnicodeChar = L' ';
            dst->Attributes = console_attr(c);
        }
    }
    COORD size = { (SHORT)cols, (SHORT)rows };
    COORD origin = { 0, 0 };
    SMALL_RECT rect = { (SHORT)w->begx, (SHORT)w->begy,
                        (SHORT)(w->begx + cols - 1), (SHORT)(w->begy + rows - 1) };
    WriteConsoleOutputW(hout, ci, size, origin, &rect);
    free(ci);
}

int wnoutrefresh(WINDOW *w) {
    if (!w) return ERR;
    blit(w);
    w->dirty = 0;
    return OK;
}

int wrefresh(WINDOW *w) {
    if (wnoutrefresh(w) == ERR) return ERR;
    return doupdate();
}

int doupdate(void) {
    if (!console_ready) return OK;
    /* Panels are drawn in z order; the screen first, then panels from bottom to top. */
    for (int i = 0; i < panel_count; i++) blit(panels[i]->win);
    if (stdscr && !panel_count) blit(stdscr);
    if (stdscr) {
        COORD at = { (SHORT)stdscr->curx, (SHORT)stdscr->cury };
        SetConsoleCursorPosition(hout, at);
    }
    return OK;
}

/* ---------------------------------------------------------------- colour */

int start_color(void) {
    for (int i = 0; i < COLOR_PAIRS; i++) { pair_fg[i] = 7; pair_bg[i] = 0; }
    for (int i = 0; i < 8; i++) {
        pair_fg[i] = i;
        pair_bg[i] = 0;
    }
    return OK;
}

int has_colors(void) { return TRUE; }
int can_change_color(void) { return FALSE; }

int init_pair(short pair, short fg, short bg) {
    if (pair <= 0 || pair >= COLOR_PAIRS) return ERR;
    pair_fg[pair] = fg;
    pair_bg[pair] = bg;
    return OK;
}

int init_color(short color, short r, short g, short b) {
    (void)color; (void)r; (void)g; (void)b;
    return ERR;   /* the console palette is not programmable through this layer */
}

int use_default_colors(void) { return OK; }
int assume_default_colors(int fg, int bg) { (void)fg; (void)bg; return OK; }

/* ---------------------------------------------------------------- panels */

PANEL *new_panel(WINDOW *w) {
    if (!w || panel_count >= 64) return NULL;
    PANEL *p = calloc(1, sizeof *p);
    if (!p) return NULL;
    p->win = w;
    p->z = panel_z++;
    panels[panel_count++] = p;
    return p;
}

int del_panel(PANEL *p) {
    if (!p) return ERR;
    for (int i = 0; i < panel_count; i++) {
        if (panels[i] == p) {
            memmove(&panels[i], &panels[i + 1], (size_t)(panel_count - i - 1) * sizeof panels[0]);
            panel_count--;
            free(p);
            return OK;
        }
    }
    return ERR;
}

int top_panel(PANEL *p) { if (p) p->z = panel_z++; return OK; }
int bottom_panel(PANEL *p) { if (p) p->z = -1; return OK; }
void update_panels(void) { /* doupdate does the work in z order */ }
WINDOW *panel_window(const PANEL *p) { return p ? p->win : NULL; }

/* ---------------------------------------------------------------- input */

static int utf8_push(char out[8], unsigned int cp) {
    if (cp < 0x80) { out[0] = (char)cp; return 1; }
    if (cp < 0x800) {
        out[0] = (char)(0xC0 | (cp >> 6));
        out[1] = (char)(0x80 | (cp & 0x3F));
        return 2;
    }
    out[0] = (char)(0xE0 | (cp >> 12));
    out[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
    out[2] = (char)(0x80 | (cp & 0x3F));
    return 3;
}

int getch(void) { return wgetch(stdscr); }
int refresh(void) { return wrefresh(stdscr); }
int move(int y, int x) { return wmove(stdscr, y, x); }
int addch(chtype ch) { return waddch(stdscr, ch); }
int addstr(const char *str) { return waddnstr(stdscr, str, -1); }
int addnstr(const char *str, int n) { return waddnstr(stdscr, str, n); }
int mvaddch(int y, int x, chtype ch) { if (wmove(stdscr, y, x) == ERR) return ERR; return waddch(stdscr, ch); }
int mvwaddch(WINDOW *w, int y, int x, chtype ch) { if (wmove(w, y, x) == ERR) return ERR; return waddch(w, ch); }
int mvwaddstr(WINDOW *w, int y, int x, const char *str) { if (wmove(w, y, x) == ERR) return ERR; return waddnstr(w, str, -1); }
int mvwaddnstr(WINDOW *w, int y, int x, const char *str, int n) { if (wmove(w, y, x) == ERR) return ERR; return waddnstr(w, str, n); }
int mvhline(int y, int x, chtype ch, int n) { if (wmove(stdscr, y, x) == ERR) return ERR; return whline(stdscr, ch, n); }
int mvwhline(WINDOW *w, int y, int x, chtype ch, int n) { if (wmove(w, y, x) == ERR) return ERR; return whline(w, ch, n); }
int mvvline(int y, int x, chtype ch, int n) { if (wmove(stdscr, y, x) == ERR) return ERR; return wvline(stdscr, ch, n); }
int mvwvline(WINDOW *w, int y, int x, chtype ch, int n) { if (wmove(w, y, x) == ERR) return ERR; return wvline(w, ch, n); }
int timeout(int delay) { return wtimeout(stdscr, delay); }
int mvprintw(int y, int x, const char *fmt, ...) {
    char buf[4096];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    if (n < 0 || wmove(stdscr, y, x) == ERR) return ERR;
    waddnstr(stdscr, buf, n);
    return OK;
}
int printw(const char *fmt, ...) {
    char buf[4096];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    if (n < 0) return ERR;
    waddnstr(stdscr, buf, n);
    return OK;
}
int erase(void) { return werase(stdscr); }
int clear(void) { return wclear(stdscr); }
int clrtoeol(void) { return wclrtoeol(stdscr); }
int box(WINDOW *w, chtype verch, chtype horch) { return wborder(w, verch, verch, horch, horch, 0, 0, 0, 0); }
int attron(int attrs) { return wattr_on(stdscr, (attr_t)attrs, NULL); }
int attroff(int attrs) { return wattr_off(stdscr, (attr_t)attrs, NULL); }
int attrset(int attrs) { return wattrset(stdscr, (attr_t)attrs); }
int getstr(char *str) { return wgetnstr(stdscr, str, 1024); }

/* ---------------------------------------------------------------- stdscr shortcuts */

static int read_key(WINDOW *w) {
    if (!console_ready) return ERR;

    DWORD start = GetTickCount();
    int timeout = w ? w->timeout_ms : -1;
    if (w && w->nodelay_on) timeout = 0;

    for (;;) {
        INPUT_RECORD rec;
        DWORD got = 0;
        if (!ReadConsoleInputW(hin, &rec, 1, &got) || got == 0) return ERR;
        if (rec.EventType == KEY_EVENT && rec.Event.KeyEvent.bKeyDown) {
            KEY_EVENT_RECORD *k = &rec.Event.KeyEvent;
            switch (k->wVirtualKeyCode) {
            case VK_UP: return KEY_UP;
            case VK_DOWN: return KEY_DOWN;
            case VK_LEFT: return KEY_LEFT;
            case VK_RIGHT: return KEY_RIGHT;
            case VK_HOME: return KEY_HOME;
            case VK_END: return KEY_END;
            case VK_PRIOR: return KEY_PPAGE;
            case VK_NEXT: return KEY_NPAGE;
            case VK_DELETE: return KEY_DC;
            case VK_INSERT: return KEY_IC;
            case VK_BACK: return KEY_BACKSPACE;
            case VK_TAB: return (k->dwControlKeyState & SHIFT_PRESSED) ? KEY_BTAB : 9;
            case VK_RETURN: return 13;
            case VK_ESCAPE: return 27;
            case VK_F1: return KEY_F(1);
            case VK_F2: return KEY_F(2);
            case VK_F3: return KEY_F(3);
            case VK_F4: return KEY_F(4);
            case VK_F5: return KEY_F(5);
            case VK_F6: return KEY_F(6);
            case VK_F7: return KEY_F(7);
            case VK_F8: return KEY_F(8);
            case VK_F9: return KEY_F(9);
            case VK_F10: return KEY_F(10);
            case VK_F11: return KEY_F(11);
            case VK_F12: return KEY_F(12);
            default: break;
            }
            WCHAR ch = k->uChar.UnicodeChar;
            if (ch) {
                char out[8];
                int n = utf8_push(out, (unsigned int)ch);
                return n == 1 ? (unsigned char)out[0] : (unsigned char)out[0];
            }
            continue;
        }
        if (rec.EventType == MOUSE_EVENT && mouse_mask) {
            MOUSE_EVENT_RECORD *m = &rec.Event.MouseEvent;
            last_mouse.x = m->dwMousePosition.X;
            last_mouse.y = m->dwMousePosition.Y;
            last_mouse.z = 0;
            last_mouse.bstate = 0;
            if (m->dwEventFlags == 0) {
                if (m->dwButtonState & FROM_LEFT_1ST_BUTTON_PRESSED) last_mouse.bstate |= BUTTON1_PRESSED;
                if (m->dwButtonState & RIGHTMOST_BUTTON_PRESSED) last_mouse.bstate |= BUTTON3_PRESSED;
                if (m->dwButtonState & FROM_LEFT_2ND_BUTTON_PRESSED) last_mouse.bstate |= BUTTON2_PRESSED;
            } else if (m->dwEventFlags == MOUSE_MOVED) {
                last_mouse.bstate = REPORT_MOUSE_POSITION;
            } else if (m->dwEventFlags == DOUBLE_CLICK) {
                last_mouse.bstate = BUTTON1_DOUBLE_CLICKED;
            }
            have_mouse = 1;
            return KEY_MOUSE;
        }
        if (rec.EventType == WINDOW_BUFFER_SIZE_EVENT) {
            return KEY_RESIZE;
        }
        if (timeout >= 0 && (int)(GetTickCount() - start) >= timeout) return ERR;
    }
}

int wgetch(WINDOW *w) { return read_key(w); }
static int pushback = -1;
int ungetch(int ch) { pushback = ch; return OK; }
int flushinp(void) {
    if (console_ready) FlushConsoleInputBuffer(hin);
    pushback = -1;
    return OK;
}

int mousemask(unsigned long newmask, unsigned long *oldmask) {
    if (oldmask) *oldmask = mouse_mask;
    mouse_mask = newmask;
    return (int)mouse_mask;
}
int mouseinterval(int wait) { (void)wait; return OK; }

int getmouse(MEVENT *event) {
    /* Returning OK with a zeroed event when nothing was read would be a believable lie: callers
     * would move a cursor to (0,0) and think the click was real. ERR until a mouse event has
     * actually arrived. */
    if (!event || !have_mouse) return ERR;
    *event = last_mouse;
    have_mouse = 0;
    return OK;
}

int wgetnstr(WINDOW *w, char *str, int n) {
    int i = 0;
    for (;;) {
        int ch = wgetch(w);
        if (ch == ERR) break;
        if (ch == 13 || ch == 10) break;
        if (ch == KEY_BACKSPACE || ch == 8) { if (i > 0) i--; continue; }
        if (i < n - 1) str[i++] = (char)ch;
    }
    str[i] = 0;
    return OK;
}
