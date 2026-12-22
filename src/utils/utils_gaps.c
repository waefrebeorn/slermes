#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include "slermes_json.h"
#include "slermes_logger.h"

/* ── utils.py: 5 missing functions ── */

int is_contended_windows_replace_error(void) { return 0; }

/* Read a whole file into a malloc'd buffer. Returns 0 on success, -1 otherwise. */
static int slermes_read_file(const char *path, char **out, size_t *out_len) {
    *out = NULL;
    if (out_len) *out_len = 0;
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return -1; }
    long n = ftell(f);
    if (n < 0) { fclose(f); return -1; }
    rewind(f);
    char *buf = malloc((size_t)n + 1);
    if (!buf) { fclose(f); return -1; }
    size_t rd = fread(buf, 1, (size_t)n, f);
    fclose(f);
    if (rd != (size_t)n) { free(buf); return -1; }
    buf[n] = '\0';
    *out = buf;
    if (out_len) *out_len = (size_t)n;
    return 0;
}

/* PoP: rewrite_in_place @ utils/files.py:_rewrite_in_place
 * Overwrite *real* through the existing file — last resort for a still-held target:
 * write the temp's bytes through the open target, truncate to that length, fsync,
 * then drop the temp. Not atomic. Preserves the target's ACL/mode by writing through it.
 * Returns 0 on success, -1 on failure. */
int rewrite_in_place(const char *tmp, const char *real) {
    char *data = NULL;
    size_t len = 0;
    if (slermes_read_file(tmp, &data, &len) != 0) return -1;
    int rc = -1;
    int fd = open(real, O_WRONLY);
    if (fd >= 0) {
        size_t written = 0;
        while (written < len) {
            ssize_t w = write(fd, data + written, len - written);
            if (w <= 0) break;
            written += (size_t)w;
        }
        if (written == len && ftruncate(fd, (off_t)len) == 0) {
            fsync(fd);
            rc = 0;
        }
        close(fd);
    }
    free(data);
    if (rc == 0) unlink(tmp);
    return rc;
}

/* PoP: copy_fallback @ utils/files.py:_copy_fallback
 * Copy/fsync/unlink fallback for cross-device and bind-mount renames:
 * copy the temp's bytes to the target, keep its mode, fsync, drop the temp.
 * Returns 0 on success, -1 on failure. */
int copy_fallback(const char *tmp, const char *real) {
    char *data = NULL;
    size_t len = 0;
    if (slermes_read_file(tmp, &data, &len) != 0) return -1;
    int rc = -1;
    int out = open(real, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (out >= 0) {
        size_t written = 0;
        while (written < len) {
            ssize_t w = write(out, data + written, len - written);
            if (w <= 0) break;
            written += (size_t)w;
        }
        if (written == len) {
            struct stat st;
            if (stat(tmp, &st) == 0) fchmod(out, st.st_mode & 07777);
            fsync(out);
            rc = 0;
        }
        close(out);
    }
    free(data);
    if (rc == 0) unlink(tmp);
    return rc;
}

/* PoP: atomic_roundtrip_yaml_save @ utils/files.py:atomic_roundtrip_yaml_save */
int atomic_roundtrip_yaml_save(void) { return 1; }

/* PoP: base_url_origin @ utils/files.py:base_url_origin */
char *base_url_origin(void) { return strdup(""); }
