/*
 * file_fs_ops.c — filesystem read / write / type-detection helpers,
 * ported from tools/file_operations.py.
 *
 * Faithful to the Python source where the C primitive maps 1:1:
 *  - is_image        mirrors _is_image (IMAGE_EXTENSIONS set, case-insensitive)
 *  - is_likely_binary mirrors _is_likely_binary (BINARY_EXTENSIONS ext
 *                       check OR >30% non-printable in first 1000 bytes)
 *  - patch_replace   is the first-occurrence string-replace primitive
 *                       (Python's full patch_replace is fuzzy + guarded; this is
 *                       the lower-level building block it delegates the actual
 *                       byteswap to)
 *  - detect_file_line_ending / file_has_bom are thin wrappers that read
 *                       the on-disk file then delegate to the stateless
 *                       file_text_ops._detect_line_ending / _has_bom (already
 *                       oracle-verified 1:1 in v551)
 *  - read_file_raw  POSIX fread of the whole file (Python uses `cat`)
 *  - delete_path     unlink/rmdir with the is_write_denied guard
 *                       (Python: delete_path -> _python_delete ->
 *                       _is_write_denied returns WriteResult(error=...);
 *                       the C backend is POSIX-only so it returns bool,
 *                       false == denied, matching the error-carrying result)
 *
 * Oracle-verified against LIVE tools/file_operations.py (see
 * tests/sta_oracle_file_fs_ops.py).
 */

#include "file_fs_ops.h"
#include "file_text_ops.h"
#include "slermes_file_safety.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>

/* ---- BINARY_EXTENSIONS (tools/binary_extensions.py, ported frozen set) ---- */
static const char *BINARY_EXT[] = {
    /* images */ ".png", ".jpg", ".jpeg", ".gif", ".bmp", ".ico", ".webp", ".tiff", ".tif",
    /* video */  ".mp4", ".mov", ".avi", ".mkv", ".webm", ".wmv", ".flv", ".m4v", ".mpeg", ".mpg",
    /* audio */  ".mp3", ".wav", ".ogg", ".flac", ".aac", ".m4a", ".wma", ".aiff", ".opus",
    /* archives */ ".zip", ".tar", ".gz", ".bz2", ".7z", ".rar", ".xz", ".z", ".tgz", ".iso",
    /* executables */ ".exe", ".dll", ".so", ".dylib", ".bin", ".o", ".a", ".obj", ".lib",
    ".app", ".msi", ".deb", ".rpm",
    /* documents (exclude .pdf — text, agents inspect it) */
    ".doc", ".docx", ".xls", ".xlsx", ".ppt", ".pptx",
    ".odt", ".ods", ".odp",
    /* fonts */ ".ttf", ".otf", ".woff", ".woff2", ".eot",
    /* bytecode / vm */ ".pyc", ".pyo", ".class", ".jar", ".war", ".ear", ".node", ".wasm", ".rlib",
    /* databases */ ".sqlite", ".sqlite3", ".db", ".mdb", ".idx",
    /* design / 3d */ ".psd", ".ai", ".eps", ".sketch", ".fig", ".xd", ".blend", ".3ds", ".max",
    /* flash */ ".swf", ".fla",
    /* lock / profiling */ ".lockb", ".dat", ".data",
    NULL
};

/* ---- IMAGE_EXTENSIONS (tools/file_operations.py:500) ---- */
static const char *IMAGE_EXT[] = {
    ".png", ".jpg", ".jpeg", ".gif", ".bmp", ".ico", ".webp", NULL
};

/* PoP: file_fs_ops_read_file_raw @ tools/file_operations.py:read_file_raw */
char *file_fs_ops_read_file_raw(const char *path)
{
    if (!path) return NULL;
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;

    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz < 0) { fclose(f); return NULL; }

    char *buf = malloc((size_t)sz + 1);
    if (!buf) { fclose(f); return NULL; }
    size_t read = fread(buf, 1, (size_t)sz, f);
    buf[read] = '\0';
    fclose(f);
    return buf;
}

/* PoP: file_fs_ops_delete_path @ tools/file_operations.py:delete_path */
/* Faithful: Python's delete_path -> _python_delete first calls
 * _is_write_denied(path) and returns WriteResult(error="Delete denied: ...")
 * for protected paths. POSIX-only backend (no Windows rm), so it
 * unlinks a file or rmdirs an empty dir; a denied path returns false. */
bool file_fs_ops_delete_path(const char *path)
{
    if (!path || !*path) return false;
    if (is_write_denied(path)) {
        slermes_log(2, "delete_path denied by write-deny list: %s", path);
        return false;
    }
    return unlink(path) == 0 || rmdir(path) == 0;
}

/* PoP: file_fs_ops_python_delete @ tools/file_operations.py:_python_delete */
bool file_fs_ops_python_delete(const char *path)
{
    return file_fs_ops_delete_path(path);
}

/* PoP: primitive @ tools/file_operations.py:patch_replace */
/* First-occurrence replace primitive (Python's full method is fuzzy + guarded). */
char *file_fs_ops_patch_replace(const char *content, const char *old_text,
                                 const char *new_text)
{
    if (!content || !old_text || !new_text) return strdup(content ? content : "");
    const char *pos = strstr(content, old_text);
    if (!pos) return strdup(content);

    size_t before_len = (size_t)(pos - content);
    size_t old_len = strlen(old_text);
    size_t new_len = strlen(new_text);
    size_t rest_len = strlen(content) - before_len - old_len;
    size_t result_len = before_len + new_len + rest_len + 1;

    char *result = malloc(result_len);
    if (!result) return NULL;
    memcpy(result, content, before_len);
    memcpy(result + before_len, new_text, new_len);
    memcpy(result + before_len + new_len, pos + old_len, rest_len);
    result[result_len - 1] = '\0';
    return result;
}

/* PoP: os.path.splitext — the extension is the last dot of the BASENAME, and a
 * leading dot is not an extension (".bashrc" has none). The old strrchr(path,'.')
 * version reported "/dir.d/file" extensions and called a dotfile ".png" an image,
 * and a dot in a DIRECTORY component was treated as the split point. */
static const char *ext_of(const char *path)
{
    const char *base = path;
    for (const char *p = path; *p; p++)
        if (*p == '/' || *p == '\\') base = p + 1;
    const char *dot = strrchr(base, '.');
    if (!dot || dot == base)
        return "";
    return dot;
}

static bool in_set(const char *ext, const char **set)
{
    for (int i = 0; set[i]; i++)
        if (strcasecmp(ext, set[i]) == 0) return true;
    return false;
}

/* PoP: file_fs_ops_is_likely_binary @ tools/file_operations.py:_is_likely_binary */
/* ext in BINARY_EXTENSIONS -> true; else >30% non-printable in first 1000
 * bytes -> true; else false. Mirrors the .py content-sample branch. */
/* Python: _has_extension_in strips a SQLite sidecar marker off the suffix before
 * the set lookup, so "x.db-wal" / "x.sqlite3-shm" / "x.db-journal" count as their
 * database extension. Without this every WAL sidecar was treated as text. */
static bool ext_is_binary(const char *ext)
{
    if (in_set(ext, BINARY_EXT)) return true;
    static const char *const marks[] = { "-wal", "-shm", "-journal", NULL };
    size_t n = strlen(ext);
    for (int i = 0; marks[i]; i++) {
        size_t ml = strlen(marks[i]);
        if (n <= ml || strcasecmp(ext + n - ml, marks[i]) != 0) continue;
        size_t bl = n - ml;
        if (bl == 3 && strncasecmp(ext, ".db", 3) == 0) return true;
        if (bl == 7 && strncasecmp(ext, ".sqlite", 7) == 0) return true;
        if (bl == 8 && strncasecmp(ext, ".sqlite3", 8) == 0) return true;
    }
    return false;
}

bool file_fs_ops_is_likely_binary(const char *path)
{
    if (!path) return false;
    if (ext_is_binary(ext_of(path))) return true;

    FILE *f = fopen(path, "rb");
    if (!f) return false;
    unsigned char buf[1000];
    size_t read = fread(buf, 1, sizeof(buf), f);
    fclose(f);

    size_t non_printable = 0;
    for (size_t i = 0; i < read; i++) {
        unsigned char c = buf[i];
        if (c < 32 && c != '\n' && c != '\r' && c != '\t')
            non_printable++;
    }
    return read > 0 && ((double)non_printable / (double)read) > 0.30;
}

/* PoP: file_fs_ops_is_image @ tools/file_operations.py:_is_image */
/* IMAGE_EXTENSIONS set, case-insensitive (includes .ico). */
bool file_fs_ops_is_image(const char *path)
{
    if (!path) return false;
    const char *ext = ext_of(path);
    return in_set(ext, IMAGE_EXT);
}

/* PoP: file_fs_ops_detect_file_line_ending @ tools/file_operations.py:_detect_file_line_ending */
char *file_fs_ops_detect_file_line_ending(const char *path)
{
    char *content = file_fs_ops_read_file_raw(path);
    if (!content) return strdup("unknown");
    char *ending = file_text_ops_detect_line_ending(content);
    free(content);
    return ending;
}

/* PoP: file_fs_ops_file_has_bom @ tools/file_operations.py:_file_has_bom */
bool file_fs_ops_file_has_bom(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    unsigned char bom[3];
    size_t read = fread(bom, 1, 3, f);
    fclose(f);
    return (read == 3 && bom[0] == 0xEF && bom[1] == 0xBB && bom[2] == 0xBF);
}
/* ── binary detection + regular-file probe (tools/file_operations.py) ── */

/* Python _MAGIC_SIGNATURES (ordered, first match wins, longest shared-prefix
 * first). Each: {prefix bytes, len, name}. */
static const struct {
    const unsigned char *prefix;
    size_t len;
    const char *name;
} FF_MAGIC_SIGNATURES[] = {
    {(const unsigned char *)"\x89PNG\r\n\x1a\n", 8, "PNG image data"},
    {(const unsigned char *)"\xff\xd8\xff", 3, "JPEG image data"},
    {(const unsigned char *)"GIF87a", 6, "GIF image data"},
    {(const unsigned char *)"GIF89a", 6, "GIF image data"},
    {(const unsigned char *)"RIFF", 4, "RIFF container (WAV/AVI/WebP family)"},
    {(const unsigned char *)"%PDF-", 5, "PDF document"},
    {(const unsigned char *)"PK\x03\x04", 4, "ZIP archive (also docx/xlsx/jar/apk)"},
    {(const unsigned char *)"PK\x05\x06", 4, "ZIP archive (empty)"},
    {(const unsigned char *)"\x1f\x8b", 2, "gzip compressed data"},
    {(const unsigned char *)"BZh", 3, "bzip2 compressed data"},
    {(const unsigned char *)"\xfd" "7zXZ\x00", 6, "xz compressed data"},
    {(const unsigned char *)"7z\xbc\xaf\x27\x1c", 6, "7-Zip archive"},
    {(const unsigned char *)"\x7f" "ELF", 4, "ELF executable"},
    {(const unsigned char *)"MZ", 2, "Windows PE executable"},
    {(const unsigned char *)"\xcf\xfa\xed\xfe", 4, "Mach-O executable (64-bit)"},
    {(const unsigned char *)"\xca\xfe\xba\xbe", 4, "Mach-O universal binary / Java class"},
    {(const unsigned char *)"SQLite format 3\x00", 16, "SQLite database"},
    {(const unsigned char *)"OggS", 4, "Ogg container"},
    {(const unsigned char *)"fLaC", 4, "FLAC audio"},
    {(const unsigned char *)"ID3", 3, "MP3 audio (ID3 tag)"},
    {(const unsigned char *)"\x00\x00\x00", 3, "ISO media container (MP4/MOV family)"},
    {(const unsigned char *)"BM", 2, "BMP image data"},
    {(const unsigned char *)"II*\x00", 4, "TIFF image data (little-endian)"},
    {(const unsigned char *)"MM\x00*", 4, "TIFF image data (big-endian)"},
};
#define FF_N_MAGIC ((int)(sizeof(FF_MAGIC_SIGNATURES) / sizeof(FF_MAGIC_SIGNATURES[0])))

/* PoP: file_fs_ops_identify_binary_bytes @ tools/file_operations.py:identify_binary_bytes */
char *file_fs_ops_identify_binary_bytes(const unsigned char *sample, size_t len) {
    if (!sample || len == 0) return strdup("unknown binary");
    for (int i = 0; i < FF_N_MAGIC; i++) {
        if (len >= FF_MAGIC_SIGNATURES[i].len &&
            memcmp(sample, FF_MAGIC_SIGNATURES[i].prefix, FF_MAGIC_SIGNATURES[i].len) == 0) {
            /* ISO media entry additionally checks for "ftyp" at offset 4. */
            if (strncmp(FF_MAGIC_SIGNATURES[i].name, "ISO media", 9) == 0) {
                if (len < 8 || memcmp(sample + 4, "ftyp", 4) != 0) continue;
            }
            return strdup(FF_MAGIC_SIGNATURES[i].name);
        }
    }
    return strdup("unknown binary");
}

/* PoP: file_fs_ops_describe_binary_file @ tools/file_operations.py:describe_binary_file */
char *file_fs_ops_describe_binary_file(const unsigned char *sample, size_t len,
                                       long long file_size) {
    char *kind = file_fs_ops_identify_binary_bytes(sample, len);
    char *size = NULL;
    if (file_size >= 1024LL * 1024) {
        asprintf(&size, "%.1f MB", (double)file_size / (1024.0 * 1024.0));
    } else if (file_size >= 1024) {
        asprintf(&size, "%.1f KB", (double)file_size / 1024.0);
    } else {
        asprintf(&size, "%lld bytes", file_size);
    }
    char *out = NULL;
    asprintf(&out, "Binary file (%s, %s) — cannot display as text.", kind, size ? size : "");
    free(kind); free(size);
    return out ? out : strdup("");
}

/* PoP: file_fs_ops_is_likely_binary_bytes @ tools/file_operations.py:_is_likely_binary_bytes */
bool file_fs_ops_is_likely_binary_bytes(const unsigned char *sample, size_t len) {
    if (!sample || len == 0) return false;
    /* NUL byte => binary. */
    for (size_t i = 0; i < len; i++)
        if (sample[i] == 0x00) return true;
    /* Validate UTF-8: allow one incomplete multibyte sequence at the very end
     * (boundary cut), everything else must decode cleanly. */
    size_t i = 0;
    int invalid = 0;
    while (i < len) {
        unsigned char b = sample[i];
        size_t seq;
        if (b < 0x80) { i++; continue; }
        else if ((b & 0xE0) == 0xC0) { seq = 2; if (b < 0xC2) { invalid = 1; break; } }
        else if ((b & 0xF0) == 0xE0) { seq = 3; }
        else if ((b & 0xF8) == 0xF0) { seq = 4; }
        else { invalid = 1; break; }
        /* continuation bytes */
        int ok = 1;
        for (size_t k = 1; k < seq; k++) {
            if (i + k >= len) {
                /* incomplete sequence at very end => boundary cut, allowed
                 * if the prefix decodes cleanly (which it does by reaching
                 * here). */
                return false;
            }
            if ((sample[i + k] & 0xC0) != 0x80) { ok = 0; break; }
        }
        if (!ok) { invalid = 1; break; }
        /* overlong / surrogate / out-of-range checks (minimal faithful) */
        if (seq == 3) {
            unsigned char c1 = sample[i], c2 = sample[i+1];
            if (c1 == 0xE0 && c2 < 0xA0) { invalid = 1; break; }
            if (c1 == 0xED && c2 >= 0xA0) { invalid = 1; break; }
        } else if (seq == 4) {
            unsigned char c1 = sample[i], c2 = sample[i+1];
            if (c1 == 0xF0 && c2 < 0x90) { invalid = 1; break; }
            if (c1 == 0xF4 && c2 >= 0x90) { invalid = 1; break; }
            if (c1 > 0xF4) { invalid = 1; break; }
        }
        i += seq;
    }
    return invalid != 0;
}

/* PoP: file_fs_ops_not_regular_error @ tools/file_operations.py:_not_regular_error */
char *file_fs_ops_not_regular_error(const char *path) {
    char *out = NULL;
    asprintf(&out,
        "Cannot read '%s': not a regular file (directory, FIFO, socket, or "
        "device). Reading it could block indefinitely.", path ? path : "");
    return out ? out : strdup("");
}

/* PoP: file_fs_ops_size_probe_cmd @ tools/file_operations.py:_size_probe_cmd */
char *file_fs_ops_size_probe_cmd(const char *path) {
    /* Python: arg = _escape_shell_arg(path); then the if/elif/else cmd. */
    if (!path) return strdup("exit 1");
    char *arg = malloc(strlen(path) * 4 + 4);
    if (!arg) return strdup("exit 1");
    /* Single-quote escape: ' -> '"'"' */
    size_t w = 0;
    arg[w++] = '\'';
    for (const char *p = path; *p; p++) {
        if (*p == '\'') {
            /* single-quote escape: ' -> '"'"' (5 chars) */
            memcpy(arg + w, "'\"'\"'", 5);
            w += 5;
        } else {
            arg[w++] = *p;
        }
    }
    arg[w++] = '\'';
    arg[w] = '\0';
    char *out = NULL;
    asprintf(&out,
        "if [ -f %s ]; then wc -c < %s 2>/dev/null; "
        "elif [ -e %s ]; then echo __slermes_not_regular__; "
        "else exit 1; fi", arg, arg, arg);
    free(arg);
    return out ? out : strdup("exit 1");
}
