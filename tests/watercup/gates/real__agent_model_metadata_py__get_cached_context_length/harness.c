/* gate: real__agent_model_metadata_py__get_cached_context_length
 *
 * Fixture: {"i":n, "write":[{"model","base_url","length","source"}],
 *           "marker":{"key":N} | null, "model","base_url"}.
 * The cache is filled through the port's own save_context_length (which asserts or REVOKES the
 * bedrock marker by source), then the optional "marker" block edits bedrock_confirmed_v1 directly,
 * so a mismatched marker can be tested. Cup: "<plain>|<confirmed>" with None for a miss.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern void mm_save_context_length(const char *model, const char *base_url, long length, const char *source);
extern char *mm_get_context_cache_path(void);
extern json_t *mm_load_context_cache_document(void);
extern char *yaml_dump_json(const json_t *doc);
extern int get_cached_context_length_ex(const char *model, const char *base_url, int bedrock_confirmed);

static void mkpath_of(const char *path) {
    char dir[1024];
    snprintf(dir, sizeof dir, "%s", path);
    for (char *q = dir + 1; *q; q++)
        if (*q == '/' || *q == '\\') { char s = *q; *q = '\0'; mkdir(dir, 0777); *q = s; }
    mkdir(dir, 0777);   /* the leaf itself: without it the savers' fopen fails silently */
}

int main(int argc, char **argv) {
    if (argc < 3) { fputs("usage: harness get_cached_context_length <fixture-json>...", stderr); putchar(10); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("get_cached_context_length");
        json_t *spec = json_parse(argv[i], NULL);
        char cwd[512] = ".", home[600];
        getcwd(cwd, sizeof cwd);
        snprintf(home, sizeof home, "%s\\wc_gcc_%d", cwd, i);
        setenv("HERMES_HOME", home, 1);
        mkpath_of(home);

        json_t *writes = spec ? json_obj_get(spec, "write") : NULL;
        for (size_t k = 0; writes && writes->type == JSON_ARRAY && k < writes->c.count; k++) {
            json_t *w = writes->c.items[k];
            mm_save_context_length(json_get_str(w, "model", ""), json_get_str(w, "base_url", ""),
                                   (long)json_get_num(w, "length", 0), json_get_str(w, "source", ""));
        }
        /* marker_for_written: set bedrock_confirmed_v1[<the key just written>] to this value, so the
         * fixture never has to re-implement the key normalisation (bedrock:// loses its slashes). */
        /* marker_for_written: set bedrock_confirmed_v1[<the key just written>] to this value, so the
         * fixture never has to re-implement key normalisation (bedrock:// loses its slashes).
         * The document is YAML: load it with the YAML reader and write it with the YAML dumper -- a
         * JSON parse of a .yaml file yields nothing and silently erases context_lengths. */
        json_t *mfw = spec ? json_obj_get(spec, "marker_for_written") : NULL;
        if (mfw) {
            json_t *doc = mm_load_context_cache_document();
            json_t *cache = json_obj_get(doc, "context_lengths");
            if (cache && cache->type == JSON_OBJECT && cache->c.count > 0) {
                json_t *conf = json_object();
                json_set(conf, cache->c.keys[0], json_copy(mfw));
                json_set(doc, "bedrock_confirmed_v1", conf);
                char *path = mm_get_context_cache_path();
                char *txt = yaml_dump_json(doc);
                if (path && txt) {
                    FILE *o = fopen(path, "wb");
                    if (o) { fputs(txt, o); fclose(o); }
                }
                free(txt); free(path);
            }
            json_free(doc);
        }

        if (getenv("WC_RAW")) {
            char *dbg = mm_get_context_cache_path();
            fprintf(stderr, "PATH %s\n", dbg ? dbg : "(null)");
            free(dbg);
        }
        const char *model = json_get_str(spec, "model", "");
        const char *url = json_get_str(spec, "base_url", "");
        int plain = get_cached_context_length_ex(model, url, 0);
        int conf = get_cached_context_length_ex(model, url, 1);
        char buf[96];
        snprintf(buf, sizeof buf, "%s|%s", plain < 0 ? "None" : "", conf < 0 ? "None" : "");
        /* fill numbers where present */
        char a[24], c2[24];
        if (plain < 0) snprintf(a, sizeof a, "None"); else snprintf(a, sizeof a, "%d", plain);
        if (conf < 0) snprintf(c2, sizeof c2, "None"); else snprintf(c2, sizeof c2, "%d", conf);
        snprintf(buf, sizeof buf, "%s|%s", a, c2);
        if (getenv("WC_RAW")) fprintf(stderr, "RAW %s\n", buf);
        WCUP_VALSTR(buf);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        json_free(spec);
        WCUP_END("get_cached_context_length");
    }
    return 0;
}
