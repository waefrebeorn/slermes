/* gate: _build_static_fallback_summary */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern int gw_restart_pending_core(const char *marker_path);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_build_static_fallback_summary");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
char pack[16384];
        pack[0] = '\0';
        {
            json_t *anchors = json_obj_get(fx, "anchors");
            const char *reason = (json_obj_get(fx, "reason") && json_obj_get(fx, "reason")->type == JSON_STRING ? json_obj_get(fx, "reason")->str_val : NULL);
            char *body = pack;
            size_t cap = sizeof(pack);
            /* active task */
            char atbuf[2048] = "";
            {
                json_t *ua = (anchors && anchors->type == JSON_OBJECT) ? json_obj_get(anchors, "user_asks") : NULL;
                if (ua && ua->type == JSON_ARRAY && ua->c.count > 0) {
                    json_t *last = ua->c.items[ua->c.count - 1];
                    if (last && last->type == JSON_STRING) snprintf(atbuf, sizeof(atbuf), "User asked: '%s'", last->str_val);
                }
                if (!*atbuf) snprintf(atbuf, sizeof(atbuf), "%s", "None. This session contains no user-authored turns.");
            }
            char prev_note[8192] = "";
            {
                const char *prev = (json_obj_get(fx, "previous_summary") && json_obj_get(fx, "previous_summary")->type == JSON_STRING ? json_obj_get(fx, "previous_summary")->str_val : NULL);
                if (prev && *prev) {
                    /* stripped by Python .strip() then elided (identity within cap) */
                    const char *s = prev;
                    while (*s && isspace((unsigned char)*s)) s++;
                    size_t l = strlen(s);
                    while (l > 0 && isspace((unsigned char)s[l - 1])) l--;
                    char trimmed[4096];
                    size_t cl = l < sizeof(trimmed) - 1 ? l : sizeof(trimmed) - 1;
                    memcpy(trimmed, s, cl); trimmed[cl] = '\0';
                    snprintf(prev_note, sizeof(prev_note), "\n\n## Previous Summary Snapshot\n%s\n\n", trimmed);
                }
            }
            char reason_text[1024] = "";
            if (reason && *reason) snprintf(reason_text, sizeof(reason_text), " Summary failure reason: %s.", reason);
            /* _bullets helper inline via macro-like blocks below written explicitly */
            char completed_buf[4096] = "";
            {
                json_t *comp = (anchors && anchors->type == JSON_OBJECT) ? json_obj_get(anchors, "completed") : NULL;
                if (comp && comp->type == JSON_ARRAY && comp->c.count > 0) {
                    for (size_t i = 0; i < comp->c.count; i++) {
                        json_t *it = comp->c.items[i];
                        if (i) strncat(completed_buf, "\n", sizeof(completed_buf) - strlen(completed_buf) - 1);
                        if (it && it->type == JSON_STRING) strncat(completed_buf, it->str_val, sizeof(completed_buf) - strlen(completed_buf) - 1);
                    }
                } else {
                    snprintf(completed_buf, sizeof(completed_buf), "%s", "None recoverable from compacted turns.");
                }
            }
            char blockers_buf[2048] = "";
            char files_buf[4096] = "";
            char dropped_buf[2048] = "";
            {
                struct { const char *key; char *dst; size_t cap; int lim; } specs[3] = {
                    {"blockers", blockers_buf, sizeof(blockers_buf), 5},
                    {"relevant_files", files_buf, sizeof(files_buf), 12},
                    {"last_dropped_turns", dropped_buf, sizeof(dropped_buf), 8},
                };
                for (int si = 0; si < 3; si++) {
                    json_t *arr = (anchors && anchors->type == JSON_OBJECT) ? json_obj_get(anchors, specs[si].key) : NULL;
                    char seen[32][256];
                    int nseen = 0;
                    int emitted = 0;
                    if (arr && arr->type == JSON_ARRAY) {
                        for (size_t i = 0; i < arr->c.count && emitted < specs[si].lim; i++) {
                            json_t *it = arr->c.items[i];
                            if (!it || it->type != JSON_STRING) continue;
                            const char *s = it->str_val;
                            while (*s && isspace((unsigned char)*s)) s++;
                            size_t l = strlen(s);
                            while (l > 0 && isspace((unsigned char)s[l - 1])) l--;
                            if (l == 0) continue;
                            char item[256];
                            size_t cl = l < sizeof(item) - 1 ? l : sizeof(item) - 1;
                            memcpy(item, s, cl); item[cl] = '\0';
                            int dup = 0;
                            for (int k = 0; k < nseen; k++) if (strcmp(seen[k], item) == 0) dup = 1;
                            if (dup) continue;
                            if (nseen < 32) snprintf(seen[nseen++], sizeof(seen[0]), "%s", item);
                            if (emitted) strncat(specs[si].dst, "\n", specs[si].cap - strlen(specs[si].dst) - 1);
                            strncat(specs[si].dst, "- ", specs[si].cap - strlen(specs[si].dst) - 1);
                            strncat(specs[si].dst, item, specs[si].cap - strlen(specs[si].dst) - 1);
                            emitted++;
                        }
                    }
                    if (!emitted) snprintf(specs[si].dst, specs[si].cap, "%s", "None.");
                }
            }
            long long nturns = (long long)(json_obj_get(fx, "n_turns") && json_obj_get(fx, "n_turns")->type == JSON_NUMBER ? json_obj_get(fx, "n_turns")->num_val : 0.0);
            snprintf(body, cap,
                "PFX|## Historical Task Snapshot\n%s\n\n"
                "## Goal\n"
                "Recovered from a deterministic fallback because the LLM context summarizer was unavailable. Continue from the protected recent messages after this summary and use current file/system state for exact details.%s\n\n"
                "## Constraints & Preferences\n"
                "- This fallback was generated locally without an LLM summary call.\n"
                "- Secrets and credentials were redacted before preservation.\n"
                "- The summary may be incomplete; prefer verifying current files, git state, processes, and test results instead of assuming omitted details.\n\n"
                "## Completed Actions\n%s\n\n"
                "## Active State\n"
                "Unknown from deterministic fallback. Inspect current repository/session state if needed.\n\n"
                "## Blocked\n%s\n\n"
                "## Key Decisions\n"
                "None recoverable from deterministic fallback.\n\n"
                "## Resolved Questions\n"
                "None recoverable from deterministic fallback.\n\n"
                "## Relevant Files\n%s\n\n"
                "## Last Dropped Turns\n%s\n\n"
                "## Critical Context\n"
                "Summary generation was unavailable, so this is a best-effort deterministic fallback for %lld compacted message(s).%s",
                atbuf, prev_note, completed_buf, blockers_buf, files_buf, dropped_buf, nturns, reason_text);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_build_static_fallback_summary");
    }
    return 0;
}
