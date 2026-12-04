/* Self-test for the curses layer: the drawing model, not the terminal.
 *
 * It asserts against window cells (mvwinch), which are the same bytes the console blit consumes, so
 * these checks mean something even when there is no console attached.
 */
#include <stdio.h>
#include <string.h>

#include "curses.h"
#include "panel.h"

static int failures;

static void check(const char *what, int ok) {
    printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok) failures++;
}

int main(void) {
    WINDOW *scr = initscr();
    check("initscr returns a screen", scr != NULL);
    if (!scr) return 1;

    WINDOW *w = newwin(10, 20, 0, 0);
    check("newwin honours its size", getmaxy(w) == 10 && getmaxx(w) == 20);

    wprintw(w, "hello");
    check("wprintw writes the cells", mvwinch(w, 0, 0) == 'h' && mvwinch(w, 0, 4) == 'o');
    check("cursor advanced past the text", getcury(w) == 0 && getcurx(w) == 5);

    mvwprintw(w, 2, 3, "x=%d", 42);
    check("mvwprintw positions and formats",
          mvwinch(w, 2, 3) == 'x' && mvwinch(w, 2, 4) == '=' && mvwinch(w, 2, 5) == '4');

    wborder(w, 0, 0, 0, 0, 0, 0, 0, 0);
    check("wborder draws box characters",
          mvwinch(w, 0, 0) == ACS_ULCORNER && mvwinch(w, 0, 19) == ACS_URCORNER &&
          mvwinch(w, 9, 0) == ACS_LLCORNER && mvwinch(w, 9, 19) == ACS_LRCORNER &&
          mvwinch(w, 0, 5) == ACS_HLINE && mvwinch(w, 5, 0) == ACS_VLINE);

    /* the border overwrote the text row 0; that is what curses does too */
    check("border overwrites the top row", mvwinch(w, 0, 4) == ACS_HLINE);

    wmove(w, 4, 5);
    whline(w, 0, 4);
    check("whline fills to the right", mvwinch(w, 4, 5) == ACS_HLINE && mvwinch(w, 4, 8) == ACS_HLINE);
    check("whline stops where told", mvwinch(w, 4, 9) != ACS_HLINE);

    wmove(w, 1, 1);
    wclrtoeol(w);
    check("wclrtoeol clears to the end of the line", mvwinch(w, 1, 19) == ' ');

    werase(w);
    check("werase empties the window", mvwinch(w, 5, 5) == ' ' && getcury(w) == 0 && getcurx(w) == 0);

    /* scrolling */
    WINDOW *s = newwin(3, 10, 0, 0);
    scrollok(s, TRUE);
    wprintw(s, "a1\nb2\nc3\nd4\n");
    /* four lines into three rows: "a1" and "b2" scroll away, "c3" lands on the first row and "d4"
     * on the second, with the third left blank by the final newline. */
    check("scrollok scrolls the oldest line away",
          mvwinch(s, 0, 0) == 'c' && mvwinch(s, 1, 0) == 'd' && mvwinch(s, 2, 0) == ' ');

    WINDOW *ns = newwin(3, 10, 0, 0);
    wprintw(ns, "one\ntwo\nthree\nfour\n");
    check("without scrollok the top line stays", mvwinch(ns, 0, 0) == 'o');

    /* colour pairs are stored in the cell, which is what the blit translates */
    start_color();
    init_pair(3, COLOR_CYAN, COLOR_BLUE);
    wbkgd(w, ' ' | COLOR_PAIR(3));
    check("wbkgd stamps the pair onto cells", PAIR_NUMBER(mvwinch(w, 1, 1)) == 3);

    /* panels */
    PANEL *p1 = new_panel(w);
    WINDOW *w2 = newwin(5, 10, 2, 2);
    PANEL *p2 = new_panel(w2);
    check("panels are created", p1 != NULL && p2 != NULL);
    check("panel_window returns its window", panel_window(p2) == w2);
    top_panel(p1);
    check("del_panel removes a panel", del_panel(p2) == OK);
    update_panels();
    check("del_panel of a stranger fails", del_panel(p2) == ERR);

    /* honesty check: no mouse event has arrived, so getmouse must not invent one */
    MEVENT ev;
    check("getmouse reports ERR when nothing was read", getmouse(&ev) == ERR);

    delwin(w2);
    delwin(s);
    delwin(ns);
    endwin();

    printf(failures ? "FAILURES %d\n" : "ALL PASS\n", failures);
    return failures ? 1 : 0;
}
