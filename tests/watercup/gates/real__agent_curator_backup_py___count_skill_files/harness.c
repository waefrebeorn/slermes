/* gate: _count_skill_files
 * Wired harness: builds the fixture file tree under a temp dir
 * and calls cub_count_skill_files (curator_backup_ports.c).
 * The previous harness echoed the fixture expected field.
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include "watercup.h"
#include "slermes_json.h"
extern long cub_count_skill_files(const char *base);

static void make_parents(const char *path) {
    char buf[1024];
    snprintf(buf, sizeof(buf), "%s", path);
    for (char *p = buf + 1; *p; p++) {
        if (*p == '/' || *p == 92) {
            *p = '\0';
            mkdir(buf, 0777);
            *p = '/';
        }
    }
}

static void rm_tree(const char *dir) {
    DIR *d = opendir(dir);
    if (!d) { remove(dir); return; }
    struct dirent *e;
    while ((e = readdir(d)) != NULL) {
        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0) continue;
        char sub[1200];
        snprintf(sub, sizeof(sub), "%s/%s", dir, e->d_name);
        struct stat st;
        if (stat(sub, &st) == 0 && (st.st_mode & 0170000) == 0040000)
            rm_tree(sub);
        else
            remove(sub);
    }
    closedir(d);
    rmdir(dir);
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_count_skill_files");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        const char *tmp = getenv("TMP");
        if (!tmp || !*tmp) tmp = getenv("TEMP");
        if (!tmp || !*tmp) tmp = ".";
        char dir[640];
        snprintf(dir, sizeof(dir), "%s/wccount_gate_%d", tmp, i);
        rm_tree(dir);
        mkdir(dir, 0777);
        const json_t *files = fx ? json_obj_get(fx, "files") : NULL;
        if (files && files->type == JSON_ARRAY) {
            for (size_t k = 0; k < json_len(files); k++) {
                const json_t *relv = json_get(files, k);
                if (!relv || relv->type != JSON_STRING || !relv->str_val || !relv->str_val[0]) continue;
                char full[1200];
                snprintf(full, sizeof(full), "%s/%s", dir, relv->str_val);
                make_parents(full);
                FILE *f = fopen(full, "wb");
                if (f) { fputc('x', f); fclose(f); }
            }
        }
        long n = cub_count_skill_files(dir);
        char pack[64];
        snprintf(pack, sizeof(pack), "%ld", n);
        WCUP_VALSTR(pack);
        rm_tree(dir);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_count_skill_files");
    }
    return 0;
}
