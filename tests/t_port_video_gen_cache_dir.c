/*
 * t_port_video_gen_cache_dir.c — Oracle harness for
 * agent/video_gen_provider.py:_videos_cache_dir
 * (ported to src/tools/video_gen.c as video_gen_cache_dir).
 *
 * Calls video_gen_cache_dir() (which respects HERMES_HOME via hermes_cache_dir)
 * and emits the returned path + whether it exists. The Python oracle runs in
 * the SAME HERMES_HOME and compares the path string and existence.
 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

extern char *video_gen_cache_dir(void);

int main(void)
{
    setvbuf(stdout, NULL, _IOFBF, 1u << 20);
    /* C's home resolver reads SLERMES_HOME (fallback $HOME/.slermes); the test
     * runner exports HERMES_HOME. Align them so C and Python resolve to the
     * same temp root. */
    const char *h = getenv("HERMES_HOME");
    if (h) setenv("SLERMES_HOME", h, 1);
    char *dir = video_gen_cache_dir();
    if (!dir) { printf("{\"path\":null,\"exists\":false}\n"); return 1; }
    struct stat st;
    int exists = (stat(dir, &st) == 0 && S_ISDIR(st.st_mode));
    /* The path is a Windows path: printed raw, every backslash became an invalid JSON escape
       ("C:[92]Users" reads as an unknown escape), so no JSON reader could parse the line and the
       area produced a zero-case fixture instead of a measurement. Escape backslash and quote. */
    char buf[16384];
    size_t n = 0;
    for (const char *q = dir; *q && n + 2 < sizeof buf; q++) {
        if (*q == 92 || *q == '"') buf[n++] = (char)92;
        buf[n++] = *q;
    }
    buf[n] = 0;
    printf("{\"path\":\"%s\",\"exists\":%s}\n", buf, exists ? "true" : "false");
    free(dir);
    return 0;
}
