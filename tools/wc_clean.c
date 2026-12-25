/* wc_clean.c -- C11 reclaim of regenerable watercup harness artefacts.
 *
 * Replaces the inline Python os.walk/fnmatch implementation in tools/fast.sh.
 * That walk ran over 16,018 harness binaries (48.3 GB) and spent its time in
 * interpreter file-object churn and per-name fnmatch. A single native walk
 * with Win32 FindFirstFileA (POSIX opendir elsewhere) does the same check and
 * unlink in one pass, with the same keep rule:
 *
 *   delete  *.exe except wc_*.exe, *.pdb, *.tsv, *.ilk
 *   keep    everything else, including all wc_*.exe tools
 *
 * Build: gcc -std=c11 -O2 -Wall -Wextra -Werror tools/wc_clean.c -o .testbin/wc_clean.exe
 * Use:   ./.testbin/wc_clean.exe [--dry-run] [BUILD_DIR]
 * Exit:  0 on success, 2 on usage/I/O error
 */
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

#define PATHLEN 2048

typedef struct {
    unsigned long long files;
    unsigned long long bytes;
} tally_t;

static void path_join(char *out, size_t osz, const char *dir, const char *name) {
    size_t n = strlen(dir);
    char sep = '/';
#ifdef _WIN32
    sep = '\\';
#endif
    if (n > 0 && (dir[n - 1] == '/' || dir[n - 1] == '\\'))
        snprintf(out, osz, "%s%s", dir, name);
    else
        snprintf(out, osz, "%s%c%s", dir, sep, name);
}

static void lowercase(char *out, size_t osz, const char *in) {
    size_t i = 0;
    for (; in[i] && i + 1 < osz; i++) out[i] = (char)tolower((unsigned char)in[i]);
    out[i] = '\0';
}

/* Keep the exact deletion rule from fast.sh cmd_clean. */
static int should_delete(const char *name) {
    char low[512];
    lowercase(low, sizeof(low), name);
    size_t n = strlen(low);
    if (n > 4 && strcmp(low + n - 4, ".exe") == 0)
        return strncmp(low, "wc_", 3) != 0;
    if (n > 4 && strcmp(low + n - 4, ".pdb") == 0) return 1;
    if (n > 4 && strcmp(low + n - 4, ".tsv") == 0) return 1;
    if (n > 4 && strcmp(low + n - 4, ".ilk") == 0) return 1;
    return 0;
}

static void walk_dir(const char *dir, tally_t *before, tally_t *deleted,
                     int dry_run, int *io_error) {
#ifdef _WIN32
    char pattern[PATHLEN];
    path_join(pattern, sizeof(pattern), dir, "*");
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(pattern, &fd);
    if (h == INVALID_HANDLE_VALUE) { *io_error = 1; return; }
    do {
        if (strcmp(fd.cFileName, ".") == 0 || strcmp(fd.cFileName, "..") == 0) continue;
        char full[PATHLEN];
        path_join(full, sizeof(full), dir, fd.cFileName);
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) continue;
            walk_dir(full, before, deleted, dry_run, io_error);
        } else {
            unsigned long long sz = ((unsigned long long)fd.nFileSizeHigh << 32) |
                                    (unsigned long long)fd.nFileSizeLow;
            before->files++;
            before->bytes += sz;
            if (should_delete(fd.cFileName)) {
                if (!dry_run && !DeleteFileA(full)) *io_error = 1;
                deleted->files++;
                deleted->bytes += sz;
            }
        }
    } while (FindNextFileA(h, &fd));
    FindClose(h);
#else
    DIR *d = opendir(dir);
    if (!d) { *io_error = 1; return; }
    struct dirent *e;
    while ((e = readdir(d)) != NULL) {
        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0) continue;
        char full[PATHLEN];
        path_join(full, sizeof(full), dir, e->d_name);
        struct stat st;
        if (lstat(full, &st) != 0) { *io_error = 1; continue; }
        if (S_ISDIR(st.st_mode)) {
            walk_dir(full, before, deleted, dry_run, io_error);
        } else if (S_ISREG(st.st_mode)) {
            unsigned long long sz = (unsigned long long)st.st_size;
            before->files++;
            before->bytes += sz;
            if (should_delete(e->d_name)) {
                if (!dry_run && unlink(full) != 0) *io_error = 1;
                deleted->files++;
                deleted->bytes += sz;
            }
        }
    }
    closedir(d);
#endif
}

static void usage(void) {
    fputs("usage: wc_clean [--dry-run] [BUILD_DIR]\n"
          "       Delete regenerable watercup harness artefacts (keeps wc_*.exe).\n", stderr);
}

int main(int argc, char **argv) {
    int dry_run = 0;
    const char *dir = "tests/watercup/build";
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--dry-run") == 0) dry_run = 1;
        else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            usage();
            return 0;
        } else if (argv[i][0] == '-') {
            fprintf(stderr, "wc_clean: unknown option %s\n", argv[i]);
            usage();
            return 2;
        } else {
            dir = argv[i];
        }
    }
    if (!dir || !*dir || strcmp(dir, "/") == 0 || strcmp(dir, "\\") == 0) {
        fputs("wc_clean: refusing to walk an empty or root path\n", stderr);
        return 2;
    }

    struct timespec t0, t1;
    timespec_get(&t0, TIME_UTC);

    tally_t before = {0, 0}, deleted = {0, 0};
    int io_error = 0;
    walk_dir(dir, &before, &deleted, dry_run, &io_error);

    timespec_get(&t1, TIME_UTC);
    double elapsed = (double)(t1.tv_sec - t0.tv_sec) +
                     (double)(t1.tv_nsec - t0.tv_nsec) / 1e9;
    if (elapsed < 0) elapsed = 0;

    printf("wc_clean: before: %.1f GB, %llu files\n",
           (double)before.bytes / 1e9, before.files);
    printf("wc_clean: %s %llu files, %.1f GB in %.2fs\n",
           dry_run ? "would delete" : "deleted", deleted.files,
           (double)deleted.bytes / 1e9, elapsed);
    return io_error ? 2 : 0;
}
