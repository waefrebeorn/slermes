/* Fake PowerShell for the PATH-shim water-cup gates (windows_save/wsl_save).
 * Built as BOTH powershell.exe and pwsh.exe (behaviour keys off the
 * basename of argv0 for the echo probe). Every invocation is logged to
 * WC_SHIM_LOG as "<base>|<argv[1..] joined by space>" -- the -Command
 * script text is part of the cup, which is what makes byte-identical
 * script parity observable.
 *
 * Behaviour by WC_PS_MODE:
 *   strat1   echo ok; strategy1 -> base64(PNG) rc0
 *   strat2   echo ok; s1 rc1; s2 -> base64(PNG) rc0
 *   strat3   echo ok; s1 rc1; s2 rc1; s3 -> base64(PNG2) rc0
 *   allfail  echo ok; s1/s2/s3 rc1
 *   badb64   echo ok; s1 bad-base64 rc0; s2 bad-base64 rc0; s3 -> base64(PNG) rc0
 *   pwsh     powershell echo -> "nope" rc0; pwsh echo -> ok; s1 via pwsh -> base64(PNG)
 *   noecho   both echo probes rc1 empty (no PowerShell found)
 * Strategies are identified by script substrings from LIVE
 * _PS_IMAGE_STRATEGIES extract legs.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif

static int contains(const char *hay, const char *needle) {
    return hay && strstr(hay, needle) != NULL;
}

int main(int argc, char **argv) {
#ifdef _WIN32
    _setmode(_fileno(stdout), _O_BINARY);
#endif
    const char *base = argv[0];
    const char *slash = strrchr(base, '/');
    const char *bslash = strrchr(base, '\\');
    const char *sep = slash > bslash ? slash : bslash;
    if (sep) base = sep + 1;
    char basename[64];
    size_t bi = 0;
    while (base[bi] && base[bi] != '.' && bi < sizeof(basename) - 1) {
        basename[bi] = base[bi];
        bi++;
    }
    basename[bi] = 0;

    const char *log = getenv("WC_SHIM_LOG");
    if (log && *log) {
        FILE *f = fopen(log, "ab");
        if (f) {
            int i;
            fprintf(f, "%s|", basename);
            for (i = 1; i < argc; i++) fprintf(f, "%s%s", i > 1 ? " " : "", argv[i]);
            fputc(10, f);
            fclose(f);
        }
    }
    const char *mode = getenv("WC_PS_MODE");
    if (!mode) mode = "strat1";
    const char *script = argc > 0 ? argv[argc - 1] : "";

    if (strcmp(script, "echo ok") == 0) {
        if (strcmp(mode, "noecho") == 0) return 1;
        if (strcmp(mode, "pwsh") == 0 && strcmp(basename, "pwsh") != 0) {
            fputs("nope\n", stdout);
            return 0;
        }
        fputs("ok\n", stdout);
        return 0;
    }
    if (contains(script, "ContainsImage()")) {
        fputs(strcmp(mode, "has1") == 0 ? "True\n" : "False\n", stdout);
        return 0;
    }
    if (contains(script, "ReadAllBytes")) {
        if (strcmp(mode, "strat3") == 0) {
            fputs("iVBORw0KGgpBTFQh\n", stdout);
            return 0;
        }
        if (strcmp(mode, "badb64") == 0) {
            fputs("iVBORw0KGgpXQ1VQ\n", stdout);
            return 0;
        }
        return 1;
    }
    if (contains(script, "FileDropList")) {
        fputs(strcmp(mode, "has3") == 0 ? "True\n" : "False\n", stdout);
        return 0;
    }
    if (contains(script, "Get-Clipboard -Format Image") && !contains(script, "PresentationCore")) {
        fputs(strcmp(mode, "has2") == 0 ? "True\n" : "False\n", stdout);
        return 0;
    }
    if (contains(script, "Set-Clipboard")) {
        return strcmp(mode, "write-fail") == 0 ? 1 : 0;
    }
    if (contains(script, "GetImage()")) {
        if (strcmp(mode, "strat1") == 0 || strcmp(mode, "pwsh") == 0) {
            fputs("iVBORw0KGgpXQ1VQ\n", stdout);
            return 0;
        }
        if (strcmp(mode, "badb64") == 0) {
            fputs("%%%not-base64%%%\n", stdout);
            return 0;
        }
        return 1;
    }
    if (contains(script, "PresentationCore")) {
        if (strcmp(mode, "strat2") == 0) {
            fputs("iVBORw0KGgpXQ1VQ\n", stdout);
            return 0;
        }
        if (strcmp(mode, "badb64") == 0) {
            fputs("%%%not-base64%%%\n", stdout);
            return 0;
        }
        return 1;
    }
    return 2;
}
