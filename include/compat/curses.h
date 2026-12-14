#ifndef SLERMES_CURSES_COMPAT_H
#define SLERMES_CURSES_COMPAT_H

/* A curses-compatible TUI layer over the Win32 console, in C11.
 *
 * libncursesw6.dll and libpanelw6.dll account for 53 imports. What the TUI in this tree actually
 * uses is a bounded subset: windows and derived windows, line drawing, cursor placement, colour
 * pairs, blocking or timed key reads, mouse events, and panels. That subset is implemented here on
 * the Windows console: a cell buffer per window, blitted with WriteConsoleOutputW (no repaint
 * flicker, no escape sequences), input through ReadConsoleInputW.
 *
 * The model is honest about what it is not: attributes collapse to the 16 console colours, so
 * init_color() records a palette entry but rendering quantises to the nearest console colour, and
 * A_ITALIC/A_)BLINK have no console equivalent.
 */

#include <stdarg.h>
#include <stddef.h>
#include <wchar.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned int chtype;
typedef chtype attr_t;

typedef struct _win WINDOW;
typedef struct _panel PANEL;

extern WINDOW *stdscr;

#define ERR  (-1)
#define OK   0
#define TRUE 1
#define FALSE 0

#define KEY_CODE_YES 0x100
#define KEY_MIN      0x101
#define KEY_BREAK    0x101
#define KEY_DOWN     0x102
#define KEY_UP       0x103
#define KEY_LEFT     0x104
#define KEY_RIGHT    0x105
#define KEY_HOME     0x106
#define KEY_BACKSPACE 0x107
#define KEY_F0       0x108
#define KEY_F(n)     (KEY_F0 + (n))
#define KEY_DL       0x148
#define KEY_IL       0x149
#define KEY_DC       0x14a
#define KEY_IC       0x14b
#define KEY_EIC      0x14c
#define KEY_CLEAR    0x14d
#define KEY_EOS      0x14e
#define KEY_EOL      0x14f
#define KEY_SF       0x150
#define KEY_SR       0x151
#define KEY_NPAGE    0x152
#define KEY_PPAGE    0x153
#define KEY_STAB     0x154
#define KEY_CTAB     0x155
#define KEY_CATAB    0x156
#define KEY_ENTER    0x157
#define KEY_PRINT    0x158
#define KEY_LL       0x159
#define KEY_A1       0x15a
#define KEY_A3       0x15b
#define KEY_B2       0x15c
#define KEY_C1       0x15d
#define KEY_C3       0x15e
#define KEY_BTAB     0x15f
#define KEY_BEG      0x160
#define KEY_CANCEL   0x161
#define KEY_CLOSE    0x162
#define KEY_COMMAND  0x163
#define KEY_COPY     0x164
#define KEY_CREATE   0x165
#define KEY_END      0x166
#define KEY_EXIT     0x167
#define KEY_FIND     0x168
#define KEY_HELP     0x169
#define KEY_MARK     0x16a
#define KEY_MESSAGE  0x16b
#define KEY_MOVE     0x16c
#define KEY_NEXT     0x16d
#define KEY_OPEN     0x16e
#define KEY_OPTIONS  0x16f
#define KEY_PREVIOUS 0x170
#define KEY_REDO     0x171
#define KEY_REFERENCE 0x172
#define KEY_REFRESH  0x173
#define KEY_REPLACE  0x174
#define KEY_RESTART  0x175
#define KEY_RESUME   0x176
#define KEY_SAVE     0x177
#define KEY_SBEG     0x178
#define KEY_SCANCEL  0x179
#define KEY_SCOMMAND 0x17a
#define KEY_SCOPY    0x17b
#define KEY_SCREATE  0x17c
#define KEY_SDC      0x17d
#define KEY_SDL      0x17e
#define KEY_SELECT   0x17f
#define KEY_SEND     0x180
#define KEY_SEOL     0x181
#define KEY_SEXIT    0x182
#define KEY_SFIND    0x183
#define KEY_SHELP    0x184
#define KEY_SHOME    0x185
#define KEY_SIC      0x186
#define KEY_SLEFT    0x187
#define KEY_SMESSAGE 0x188
#define KEY_SMOVE    0x189
#define KEY_SNEXT    0x18a
#define KEY_SOPTIONS 0x18b
#define KEY_SPREVIOUS 0x18c
#define KEY_SPRINT   0x18d
#define KEY_SREDO    0x18e
#define KEY_SREPLACE 0x18f
#define KEY_SRIGHT   0x190
#define KEY_SRSUME   0x191
#define KEY_SSAVE    0x192
#define KEY_SSUSPEND 0x193
#define KEY_SUNDO    0x194
#define KEY_SUSPEND  0x195
#define KEY_UNDO     0x196
#define KEY_MOUSE    0x199
#define KEY_RESIZE   0x19a
#define KEY_MAX      0x1ff

#define A_NORMAL   0u
#define A_ATTRIBUTES 0xffff0000u
#define A_CHARTEXT 0x0000ffffu
#define A_COLOR    0x0000ff00u
#define A_STANDOUT 0x00010000u
#define A_UNDERLINE 0x00020000u
#define A_REVERSE  0x00040000u
#define A_BLINK    0x00080000u
#define A_DIM      0x00100000u
#define A_BOLD     0x00200000u
#define A_PROTECT  0x00400000u
#define A_INVIS    0x00800000u
#define A_ALTCHARSET 0x01000000u
#define A_ITALIC   0x02000000u

#define COLOR_BLACK   0
#define COLOR_RED     1
#define COLOR_GREEN   2
#define COLOR_YELLOW  3
#define COLOR_BLUE    4
#define COLOR_MAGENTA 5
#define COLOR_CYAN    6
#define COLOR_WHITE   7
#define COLOR_PAIR(n) (((chtype)(n) << 8) & A_COLOR)
#define PAIR_NUMBER(a) (((a) & A_COLOR) >> 8)
#define COLOR_PAIRS   256
#define COLORS        256

#define ACS_ULCORNER 0x250cu
#define ACS_LLCORNER 0x2514u
#define ACS_URCORNER 0x2510u
#define ACS_LRCORNER 0x2518u
#define ACS_LTEE     0x251cu
#define ACS_RTEE     0x2524u
#define ACS_TTEE     0x252cu
#define ACS_BTEE     0x2534u
#define ACS_HLINE    0x2500u
#define ACS_VLINE    0x2502u
#define ACS_PLUS     0x253cu
#define ACS_BULLET   0x00b7u
#define ACS_DIAMOND  0x25c6u
#define ACS_CKBOARD  0x2592u
#define ACS_DEGREE   0x00b0u
#define ACS_PLMINUS  0x00b1u
#define ACS_LARROW   0x2190u
#define ACS_RARROW   0x2192u
#define ACS_DARROW   0x2193u
#define ACS_UARROW   0x2191u
#define ACS_S1       0x23b4u
#define ACS_S9       0x23bcu

extern chtype acs_map[128];

typedef struct { short id; int x, y, z; unsigned long bstate; } MEVENT;

#define BUTTON1_RELEASED 0x0001
#define BUTTON1_PRESSED  0x0002
#define BUTTON1_CLICKED  0x0004
#define BUTTON1_DOUBLE_CLICKED 0x0008
#define BUTTON1_TRIPLE_CLICKED 0x0010
#define BUTTON2_RELEASED 0x0020
#define BUTTON2_PRESSED  0x0040
#define BUTTON2_CLICKED  0x0080
#define BUTTON2_DOUBLE_CLICKED 0x0100
#define BUTTON3_RELEASED 0x0200
#define BUTTON3_PRESSED  0x0400
#define BUTTON3_CLICKED  0x0800
#define BUTTON4_PRESSED  0x1000
#define ALL_MOUSE_EVENTS 0x1fffff
#define REPORT_MOUSE_POSITION 0x200000

WINDOW *initscr(void);
int endwin(void);
int isendwin(void);
int cbreak(void);
int nocbreak(void);
int echo(void);
int noecho(void);
int raw(void);
int noraw(void);
int curs_set(int visibility);
int beep(void);
int napms(int ms);

WINDOW *newwin(int nlines, int ncols, int begin_y, int begin_x);
WINDOW *derwin(WINDOW *orig, int nlines, int ncols, int begin_y, int begin_x);
WINDOW *subwin(WINDOW *orig, int nlines, int ncols, int begin_y, int begin_x);
int delwin(WINDOW *win);
int getmaxx(const WINDOW *win);
int getmaxy(const WINDOW *win);
int getbegx(const WINDOW *win);
int getbegy(const WINDOW *win);
int getcurx(const WINDOW *win);
int getcury(const WINDOW *win);

int wmove(WINDOW *win, int y, int x);
int waddch(WINDOW *win, const chtype ch);
int waddnstr(WINDOW *win, const char *str, int n);
int wprintw(WINDOW *win, const char *fmt, ...);
int mvwprintw(WINDOW *win, int y, int x, const char *fmt, ...);
int wborder(WINDOW *win, chtype ls, chtype rs, chtype ts, chtype bs, chtype tl, chtype tr, chtype bl, chtype br);
int whline(WINDOW *win, chtype ch, int n);
int wvline(WINDOW *win, chtype ch, int n);
int wbkgd(WINDOW *win, chtype ch);
int wattr_on(WINDOW *win, attr_t attrs, void *opts);
int wattr_off(WINDOW *win, attr_t attrs, void *opts);
int wattrset(WINDOW *win, attr_t attrs);
int wattron(WINDOW *win, int attrs);
int wattroff(WINDOW *win, int attrs);
int wclear(WINDOW *win);
int werase(WINDOW *win);
int wclrtoeol(WINDOW *win);
int wscrl(WINDOW *win, int n);
int scrollok(WINDOW *win, int bf);
int clearok(WINDOW *win, int bf);
int leaveok(WINDOW *win, int bf);
int keypad(WINDOW *win, int bf);
int nodelay(WINDOW *win, int bf);
int wtimeout(WINDOW *win, int delay);
int wrefresh(WINDOW *win);
int wnoutrefresh(WINDOW *win);
int doupdate(void);
int redrawwin(WINDOW *win);
int touchwin(WINDOW *win);

/* The stdscr shortcuts. Real curses makes these macros over the w* functions; they are functions
 * here so that a stray identifier in unrelated code cannot be rewritten by a macro. The exceptions
 * are the two-output ones, which have to be macros to assign their arguments. */
#define getmaxyx(win, y, x) do { (y) = getmaxy(win); (x) = getmaxx(win); } while (0)
#define getbegyx(win, y, x) do { (y) = getbegy(win); (x) = getbegx(win); } while (0)
#define getyx(win, y, x) do { (y) = getcury(win); (x) = getcurx(win); } while (0)

int getch(void);
int refresh(void);
int move(int y, int x);
int addch(chtype ch);
int addstr(const char *str);
int mvaddch(int y, int x, chtype ch);
int mvwaddch(WINDOW *win, int y, int x, chtype ch);
int mvwaddstr(WINDOW *win, int y, int x, const char *str);
int mvwaddnstr(WINDOW *win, int y, int x, const char *str, int n);
int mvhline(int y, int x, chtype ch, int n);
int mvwhline(WINDOW *win, int y, int x, chtype ch, int n);
int mvvline(int y, int x, chtype ch, int n);
int mvwvline(WINDOW *win, int y, int x, chtype ch, int n);
int timeout(int delay);
int mvprintw(int y, int x, const char *fmt, ...);
int printw(const char *fmt, ...);
int erase(void);
int clear(void);
int clrtoeol(void);
int box(WINDOW *win, chtype verch, chtype horch);
int attron(int attrs);
int attroff(int attrs);
int attrset(int attrs);
int getstr(char *str);
int addnstr(const char *str, int n);

int wgetch(WINDOW *win);
int ungetch(int ch);
int flushinp(void);
int mousemask(unsigned long newmask, unsigned long *oldmask);
int getmouse(MEVENT *event);
int mouseinterval(int wait);
int wgetnstr(WINDOW *win, char *str, int n);

int start_color(void);
int has_colors(void);
int can_change_color(void);
int init_pair(short pair, short fg, short bg);
int init_color(short color, short r, short g, short b);
int use_default_colors(void);
int assume_default_colors(int fg, int bg);
chtype wgetbkgd(WINDOW *win);

/* Reading a cell back is what a test can assert against without a terminal. */
chtype mvwinch(WINDOW *win, int y, int x);
chtype winch(WINDOW *win);

/* Screen lifecycle. The vendored lib/libncurses/curses.h declares these, but the TUI target
 * compiles against THIS header (include/compat comes first on the include path), so delscreen() was
 * an implicit declaration and `make tui` died on -Werror=implicit-function-declaration. */
/* Terminal dimensions: real curses exposes these as extern ints, so code that reads them compiles
 * against ncurses and failed against this shim. */
extern int LINES;
extern int COLS;

struct screen;
typedef struct screen SCREEN;
SCREEN *newterm(const char *type, FILE *outfd, FILE *infd);
SCREEN *set_term(SCREEN *new);
void delscreen(SCREEN *sp);

int use_env(int bf);
int nonl(void);
int nl(void);
int scrollok_ok(void);

#ifdef __cplusplus
}
#endif

#endif
