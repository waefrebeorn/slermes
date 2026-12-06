/* Fake osascript for the save_clipboard_image PATH-shim gate.
 * Script identification by content, behaviour by WC_OSA_MODE:
 *   "clipboard info"          -> class listing for mode png|tiff|furl|none
 *   "POSIX path of ..."       -> prints WC_FURL_PATH (the fixture file)
 *   bitmap save script        -> writes PNG payload to the POSIX file
 *                                target; mode pngfail prints "fail" (rc0,
 *                                exactly like the AppleScript on-error path)
 * Every invocation appended to WC_SHIM_LOG as "osascript|<argv...>".
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif

static const unsigned char PNG_PAYLOAD[] = {0x89, 'P', 'N', 'G', 13, 10, 26, 10, 'W', 'C', 'U', 'P'};

static void log_argv(int argc, char **argv) {
    const char *log = getenv("WC_SHIM_LOG");
    if (!log || !*log) return;
    FILE *f = fopen(log, "ab");
    if (!f) return;
    int i;
    fprintf(f, "osascript|");
    for (i = 1; i < argc; i++) fprintf(f, "%s%s", i > 1 ? " " : "", argv[i]);
    fputc(10, f);
    fclose(f);
}

int main(int argc, char **argv) {
#ifdef _WIN32
    _setmode(_fileno(stdout), _O_BINARY);
#endif
    log_argv(argc, argv);
    const char *mode = getenv("WC_OSA_MODE");
    if (!mode) mode = "png";
    const char *script = argc > 0 ? argv[argc - 1] : "";
    if (strcmp(script, "clipboard info") == 0) {
        if (strcmp(mode, "tiff") == 0) fputs("\xC2\xABclass TIFF\xC2\xBB\n", stdout);
        else if (strcmp(mode, "furl") == 0) fputs("\xC2\xABclass furl\xC2\xBB\n", stdout);
        else if (strcmp(mode, "none") == 0) fputs("\xC2\xABclass utxt\xC2\xBB\n", stdout);
        else fputs("\xC2\xABclass PNGf\xC2\xBB\n", stdout);
        return 0;
    }
    if (strstr(script, "POSIX path of") != NULL) {
        const char *p = getenv("WC_FURL_PATH");
        if (p) fputs(p, stdout);
        fputc(10, stdout);
        return 0;
    }
    if (strstr(script, "open for access") != NULL) {
        if (strcmp(mode, "pngfail") == 0) {
            fputs("fail\n", stdout);
            return 0;
        }
        const char *mark = "POSIX file \"";
        const char *start = strstr(script, mark);
        if (!start) return 2;
        start += strlen(mark);
        const char *endq = strchr(start, '"');
        if (!endq) return 2;
        size_t len = (size_t)(endq - start);
        char dest[1024];
        if (len >= sizeof(dest)) return 2;
        memcpy(dest, start, len);
        dest[len] = '\0';
        FILE *f = fopen(dest, "wb");
        if (!f) { fputs("fail\n", stdout); return 0; }
        fwrite(PNG_PAYLOAD, 1, sizeof(PNG_PAYLOAD), f);
        fclose(f);
        return 0;
    }
    return 2;
}
