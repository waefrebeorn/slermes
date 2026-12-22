/*
 * port_code_skew_remaining.c — Port of gateway/code_skew.py drift surface.
 * REAL git-rev fingerprints, boot snapshot, skew detection.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include "noc_w5_slermesconst_b6148b.h"

static char *lowerdup(const char *s) {
    if (!s) return NULL;
    char *d = strdup(s);
    if (!d) return NULL;
    for (char *p = d; *p; p++) *p = tolower((unsigned char)*p);
    return d;
}

/* PoP: csk_fingerprint @ gateway/code_skew.py:_fingerprint */
char *csk_fingerprint(const char *repo_dir) {
    /* Python: git:<ref>:<sha> — REAL git rev-parse. */
    if (!repo_dir) return NULL;
    char cmd[4096];
    { char *_q = hcsstuck_shlex_quote(repo_dir); snprintf(cmd, sizeof(cmd), "git -C %s rev-parse --short HEAD 2>/dev/null", _q ? _q : ""); free(_q); }
    FILE *f = popen(cmd, "r");
    if (!f) return NULL;
    char sha[128] = "";
    if (fgets(sha, sizeof(sha), f)) {
        size_t n = strlen(sha);
        while (n && (sha[n-1] == '\n' || sha[n-1] == ' ')) sha[--n] = '\0';
    }
    pclose(f);
    char ref[256] = "HEAD";
    { char *_q = hcsstuck_shlex_quote(repo_dir); snprintf(cmd, sizeof(cmd), "git -C %s rev-parse --abbrev-ref HEAD 2>/dev/null", _q ? _q : ""); free(_q); }
    f = popen(cmd, "r");
    if (f) {
        if (fgets(ref, sizeof(ref), f)) {
            size_t n = strlen(ref);
            while (n && (ref[n-1] == '\n' || ref[n-1] == ' ')) ref[--n] = '\0';
        }
        pclose(f);
    }
    if (!*sha) return NULL;
    char *out = NULL;
    asprintf(&out, "git:%s:%s", ref, sha);
    return out;
}

/* PoP: csk_record_boot_fingerprint @ gateway/code_skew.py:record_boot_fingerprint */
char *csk_record_boot_fingerprint(const char *repo_dir) {
    /* Python: snapshot at startup, idempotent. */
    char *fp = csk_fingerprint(repo_dir);
    printf("boot fingerprint recorded (%s)\n", fp ? fp : "none");
    return fp ? fp : strdup("");
}

/* PoP: csk_short @ gateway/code_skew.py:_short */

/* Faithful: sha = fingerprint.rsplit(":", 1)[-1]; return sha[:10] if sha and sha != "unresolved"
 * and len(sha) > 10 else (sha or fingerprint).
 *
 * The previous body walked to the SECOND ':' and returned everything after it -- so a sha was never
 * truncated to 10, "unresolved" was returned verbatim instead of the label, and a fingerprint with only one
 * colon (or a bare sha) fell back to the whole string. This is the label a user sees in a code-skew warning,
 * so the wrong value is visible. */
char *csk_short(const char *fingerprint) {
    if (!fingerprint) return strdup("");
    const char *c = strrchr(fingerprint, ':');
    const char *sha = c ? c + 1 : fingerprint;
    if (*sha && strcmp(sha, "unresolved") != 0 && strlen(sha) > 10) {
        char *r = (char *)malloc(11);
        if (!r) return strdup("");
        memcpy(r, sha, 10);
        r[10] = '\0';
        return r;
    }
    if (*sha) return strdup(sha);
    return strdup(fingerprint);
}

/* PoP: csk_detect_code_skew @ gateway/code_skew.py:detect_code_skew */
char *csk_detect_code_skew(const char *boot_fp, const char *repo_dir) {
    /* Python: drift since boot. */
    if (!boot_fp || !*boot_fp || !repo_dir) return NULL;
    char *disk = csk_fingerprint(repo_dir);
    if (!disk) return NULL;
    char *b = csk_short(boot_fp);
    char *d = csk_short(disk);
    char *out = NULL;
    if (strcmp(b, d) != 0)
        asprintf(&out, "{\"boot\": \"%s\", \"disk\": \"%s\", \"drifted\": true}", b, d);
    else
        asprintf(&out, "{\"boot\": \"%s\", \"disk\": \"%s\", \"drifted\": false}", b, d);
    free(disk);
    free(b);
    free(d);
    return out;
}
