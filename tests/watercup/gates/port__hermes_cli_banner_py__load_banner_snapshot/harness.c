/* gate: port__hermes_cli_banner_py__load_banner_snapshot
 * Wired harness (was a traced copy rendering "void").
 * Materializes a temp home per fixture kind: absent /
 * invalid / wrongfp / match (blob fingerprint computed by
 * the C banner_snapshot_fingerprint itself over the same
 * home files) / badshape (match fp, tools missing).
 * Renders "null" or "blob|<tools count>".
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <direct.h>
#include "watercup.h"
#include "slermes_json.h"


extern void banner_load_snapshot(char *out_json, size_t out_sz);
extern void banner_snapshot_fingerprint(char *out_fp, size_t out_sz);

static void write_file_at(const char *path, const char *text) {
    FILE *fh = fopen(path, "w");
    if (fh) { fputs(text, fh); fclose(fh); }
}

static void run_one(const char *arg) {
    WCUP_BEGIN("banner_load_snapshot");
    char tpath[1024];
    const char *td = getenv("TMPDIR");
    if (!td || !td[0]) {
        DWORD tl = GetTempPathA(sizeof(tpath), tpath);
        td = (tl > 0 && tl < sizeof(tpath)) ? tpath : ".";
        if (tl >= sizeof(tpath)) td = ".";
    }
    char home[1000];
    snprintf(home, sizeof(home), "%swc_snap_home", td);
    if (home[strlen(home) - 1] == '/' || home[strlen(home) - 1] == 92) home[strlen(home) - 1] = 0;
    char cache[1100];
    snprintf(cache, sizeof(cache), "%s/cache", home);
    mkdir(home);
    mkdir(cache);
    setenv("SLERMES_HOME", home, 1);
    setenv("HERMES_HOME", home, 1);
    char kind[32] = "";
    if (arg && arg[0] == '{') {
        char *err = NULL;
        json_t *fx = json_parse(arg, &err);
        free(err);
        if (fx) {
            const char *k = json_string_value(json_obj_get(fx, "kind"));
            if (k) snprintf(kind, sizeof(kind), "%s", k);
            json_free(fx);
        }
    }
    char snap[1200];
    snprintf(snap, sizeof(snap), "%s/banner_snapshot.json", cache);
    char cfg[1100];
    snprintf(cfg, sizeof(cfg), "%s/config.yaml", home);
    char envf[1100];
    snprintf(envf, sizeof(envf), "%s/.env", home);
    if (strcmp(kind, "invalid") == 0) {
        write_file_at(snap, "not json");
    } else if (strcmp(kind, "wrongfp") == 0) {
        write_file_at(snap, "{\"fingerprint\":\"deadbeef\",\"enabled_toolsets\":[],\"tools\":[],\"toolset_map\":{},\"availability\":{},\"skills_by_category\":{}}");
    } else if (strcmp(kind, "match") == 0 || strcmp(kind, "badshape") == 0) {
        write_file_at(cfg, "model: x\n");
        write_file_at(envf, "A=1\n");
        char fp[65];
        banner_snapshot_fingerprint(fp, sizeof(fp));
        char blob[4096];
        if (strcmp(kind, "match") == 0)
            snprintf(blob, sizeof(blob), "{\"fingerprint\":\"%s\",\"enabled_toolsets\":[],\"tools\":[{\"function\":{\"name\":\"ping\"}}],\"toolset_map\":{},\"availability\":{},\"skills_by_category\":{}}", fp);
        else
            snprintf(blob, sizeof(blob), "{\"fingerprint\":\"%s\",\"enabled_toolsets\":[],\"toolset_map\":{},\"availability\":{},\"skills_by_category\":{}}", fp);
        write_file_at(snap, blob);
    }
    char out[8192];
    out[0] = '\0';
    banner_load_snapshot(out, sizeof(out));
    if (strcmp(out, "null") == 0) {
        WCUP_VALSTR("null");
    } else {
        char *err = NULL;
        json_t *bj = json_parse(out, &err);
        free(err);
        long ntools = -1;
        if (bj) {
            const json_t *tl = json_obj_get(bj, "tools");
            if (tl && json_is_array(tl)) ntools = (long)json_array_size(tl);
            json_free(bj);
        }
        char pack[64];
        snprintf(pack, sizeof(pack), "blob|%ld", ntools);
        WCUP_VALSTR(pack);
    }
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("banner_load_snapshot");
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s banner_load_snapshot <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
