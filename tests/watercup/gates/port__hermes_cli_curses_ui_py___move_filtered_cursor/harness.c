/* gate: port__hermes_cli_curses_ui_py___move_filtered_cursor — traced copy of hermes_cli_curses_ui_u_move_filtered_cursor */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * hermes_cli_curses_ui_u_move_filtered_cursor(const char *filtered_json, long cursor,
                                                          long cursor_pos, long delta);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("hermes_cli_curses_ui_u_move_filtered_cursor");
        /* Python: _move_filtered_cursor(filtered: list[int], cursor: int,
         *             cursor_pos: int, delta: int) -> filtered[(cursor_pos + delta) % len(filtered)] if filtered else cursor.
         * The runner crosses arguments (argv[2 + (i - 2 + j) % n]) and
         * _coerce_param json.loads() the row for the list parameter and
         * _strtol()s the same text for the three ints. The old harness decoded a
         * "cursor_pos\tdelta\tsize" string nobody calls and returned an INDEX. */
        int idx = i - 2;
        const char *row1 = argv[2 + (idx + 1) % n];
        const char *row2 = argv[2 + (idx + 2) % n];
        char *result = hermes_cli_curses_ui_u_move_filtered_cursor(
            argv[i], strtol(argv[i], NULL, 10), strtol(row1, NULL, 10), strtol(row2, NULL, 10));
        WCUP_VALSTR(result ? result : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("hermes_cli_curses_ui_u_move_filtered_cursor");
    }
    return 0;
}
