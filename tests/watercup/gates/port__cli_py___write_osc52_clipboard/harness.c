/* gate: port__cli_py___write_osc52_clipboard
 *
 * Method gate: LIVE CLITerminalMixin._write_osc52_clipboard(self, text)
 * vs C tui_fullscreen_clipboard_copy(text) (whole output captured).
 * Fixture = "envmode;hexdata" with envmode plain|tmux|screen selecting
 * TMUX/STY env presence. Observable = exact bytes emitted on stdout,
 * hex-packed (BEL terminator, tmux DCS ESC-doubling, screen wrap).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include "watercup.h"

extern void tui_fullscreen_clipboard_copy(const char *text);

static int hexval(int c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s tui_fullscreen_clipboard_copy <envmode;hexdata>...\n", argv[0]); return 2; }
    int i;
    for (i = 2; i < argc; i++) {
        char *fixture = argv[i];
        char *semi = strchr(fixture, ';');
        const char *envmode = "plain";
        const char *hexdata = fixture;
        if (semi) { *semi = '\0'; envmode = fixture; hexdata = semi + 1; }
#ifdef _WIN32
        _putenv_s("TMUX", strcmp(envmode, "tmux") == 0 ? "1" : "");
        _putenv_s("STY", strcmp(envmode, "screen") == 0 ? "1" : "");
#else
        setenv("TMUX", strcmp(envmode, "tmux") == 0 ? "1" : "", 1);
        setenv("STY", strcmp(envmode, "screen") == 0 ? "1" : "", 1);
#endif
        static char databuf[4096];
        size_t hl = strlen(hexdata), di;
        for (di = 0; di + 1 < hl && di / 2 < sizeof(databuf) - 1; di += 2) {
            databuf[di / 2] = (char)(hexval((unsigned char)hexdata[di]) * 16 +
                                     hexval((unsigned char)hexdata[di + 1]));
        }
        databuf[di / 2] = '\0';
        WCUP_BEGIN("tui_fullscreen_clipboard_copy");
        fflush(stdout);
        int save_out = dup(1);
        FILE *tmp = tmpfile();
        if (tmp) dup2(fileno(tmp), 1);
        tui_fullscreen_clipboard_copy(databuf);
        fflush(stdout);
        if (tmp) {
            dup2(save_out, 1);
            fseek(tmp, 0, SEEK_SET);
            static char hexbuf[8192];
            size_t o = 0;
            int c;
            hexbuf[0] = '\0';
            while ((c = fgetc(tmp)) != EOF && o + 3 < sizeof(hexbuf)) {
                o += (size_t)snprintf(hexbuf + o, sizeof(hexbuf) - o, "%02x", c);
            }
            WCUP_VALSTR(hexbuf);
            fclose(tmp);
        } else {
            WCUP_VALSTR("");
        }
        if (save_out >= 0) close(save_out);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("tui_fullscreen_clipboard_copy");
    }
    return 0;
}
