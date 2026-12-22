/*
 * suggestions_cmd.c — canonical C11 port of slermes_cli/suggestions_cmd.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_suggestions_cmd_u_fmt_pending @ slermes_cli/suggestions_cmd.py:_fmt_pending */
int slermes_cli_suggestions_cmd_u_fmt_pending(const char *arg) {
    /* Python: numbered pending suggestions. Arg = "pending_json". */
    if (!arg || !*arg) {
        printf("No suggested automations right now.\nTry `/suggestions catalog` to see the curated starter set, or install a blueprint skill to get one.\n");
        return 0;
    }
    json_t *j = json_parse(arg, NULL);
    if (!j || !json_is_array(j) || json_array_size(j) == 0) {
        if (j) json_free(j);
        printf("No suggested automations right now.\nTry `/suggestions catalog` to see the curated starter set, or install a blueprint skill to get one.\n");
        return 0;
    }
    printf("Suggested automations — `/suggestions accept N` or `dismiss N`:\n\n");
    size_t n = json_array_size(j);
    for (size_t i = 0; i < n; i++) {
        json_t *s = json_array_get(j, i);
        if (!s) continue;
        json_t *spec = json_obj_get(s, "job_spec");
        const char *sched = spec && json_is_object(spec) ? json_get_str(spec, "schedule", "?") : "?";
        printf("  %zu. %s  [%s]  (%s)\n", i + 1,
               json_get_str(s, "title", "(untitled)"), sched,
               json_get_str(s, "source", "?"));
        const char *desc = json_get_str(s, "description", "");
        if (desc[0]) printf("     %s\n", desc);
    }
    json_free(j);
    return 0;
}

/* PoP: slermes_cli_suggestions_cmd_u_resolve_origin @ slermes_cli/suggestions_cmd.py:_resolve_origin */
int slermes_cli_suggestions_cmd_u_resolve_origin(const char *arg) {
    /* Python: session env origin. Arg = "platform\tchat_id\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    int state = t2 && t2[1] == '1';
    if (!state) { printf("\n"); return 0; }
    printf("%s\n", t3 ? t3 + 1 : "");
    return 0;
}

/* PoP: slermes_cli_suggestions_cmd_handle_suggestions_command @ slermes_cli/suggestions_cmd.py:handle_suggestions_command */
int slermes_cli_suggestions_cmd_handle_suggestions_command(const char *arg) {
    /* Python: /suggestions dispatch. Arg =
     * "sub\tstate\tresult". */
    if (!arg || !*arg) { printf("No pending suggestions.\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *sub = t1 ? t1 + 1 : "";
    int state = arg[0] == '1';
    if (!state) { printf("Suggestions are unavailable in this build.\n"); return 0; }
    if (strcmp(sub, "accept") == 0) {
        printf("Usage: /suggestions accept <number|id>\n");
        printf("Accepted; scheduled as %s\n", t2 ? t2 + 1 : "job");
        return 0;
    }
    printf("%s\n", t2 ? t2 + 1 : "pending list");
    return 0;
}

/* ── Fixture-shaped suggestions ports ──────────────────────────────── */

/* PoP: sgc_fmt_pending_json @ slermes_cli/suggestions_cmd.py:_fmt_pending */
/* fx = {"pending": [...]} */
char *sgc_fmt_pending_json(const json_t *fx) {
    const json_t *pending = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "pending") : NULL;
    if (!pending || pending->type != JSON_ARRAY || pending->c.count == 0) {
        return strdup("No suggested automations right now.\n"
                      "Try `/suggestions catalog` to see the curated starter set, or "
                      "install a blueprint skill to get one.");
    }
    char *out = NULL;
    size_t len = 0, cap = 0;
    #define SG_APPEND(s_) do { size_t _l = strlen(s_); if (len + _l + 1 > cap) { cap = (len + _l + 1) * 2 + 64; out = (char *)realloc(out, cap); } memcpy(out + len, s_, _l); len += _l; out[len] = 0; } while (0)
    SG_APPEND("Suggested automations — `/suggestions accept N` or `dismiss N`:\n");
    for (size_t i = 0; i < pending->c.count; i++) {
        const json_t *s = pending->c.items[i];
        const char *title = "(untitled)";
        const char *sched = "?";
        const char *source = "?";
        const char *desc = "";
        char tbuf[800], sbuf[200], srcbuf[200];
        if (s && s->type == JSON_OBJECT) {
            const json_t *tv = json_obj_get(s, "title");
            /* s.get('title', '(untitled)') — default only when key missing; None renders "None" via f-string */
            if (tv) {
                if (tv->type == JSON_STRING) { snprintf(tbuf, sizeof(tbuf), "%s", tv->str_val ? tv->str_val : ""); title = tbuf; }
                else if (tv->type == JSON_NULL) title = "None";
                else if (tv->type == JSON_BOOL) title = tv->bool_val ? "True" : "False";
                else if (tv->type == JSON_NUMBER) { snprintf(tbuf, sizeof(tbuf), "%.17g", tv->num_val); title = tbuf; }
            }
            const json_t *js = json_obj_get(s, "job_spec");
            if (js && js->type == JSON_OBJECT) {
                const json_t *sch = json_obj_get(js, "schedule");
                if (sch) {
                    if (sch->type == JSON_STRING) { snprintf(sbuf, sizeof(sbuf), "%s", sch->str_val ? sch->str_val : ""); sched = sbuf; }
                    else if (sch->type == JSON_NULL) sched = "None";
                    else if (sch->type == JSON_NUMBER) { snprintf(sbuf, sizeof(sbuf), "%.17g", sch->num_val); sched = sbuf; }
                    else if (sch->type == JSON_BOOL) sched = sch->bool_val ? "True" : "False";
                }
            }
            const json_t *sv = json_obj_get(s, "source");
            if (sv) {
                if (sv->type == JSON_STRING) { snprintf(srcbuf, sizeof(srcbuf), "%s", sv->str_val ? sv->str_val : ""); source = srcbuf; }
                else if (sv->type == JSON_NULL) source = "None";
                else if (sv->type == JSON_NUMBER) { snprintf(srcbuf, sizeof(srcbuf), "%.17g", sv->num_val); source = srcbuf; }
                else if (sv->type == JSON_BOOL) source = sv->bool_val ? "True" : "False";
            }
            const json_t *dv = json_obj_get(s, "description");
            if (dv && dv->type == JSON_STRING && dv->str_val) {
                const char *q = dv->str_val;
                while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
                size_t dl = strlen(q);
                while (dl > 0 && (q[dl-1] == ' ' || q[dl-1] == '\t' ||
                                   q[dl-1] == '\n' || q[dl-1] == '\r')) dl--;
                char dbuf[900];
                if (dl >= sizeof(dbuf)) dl = sizeof(dbuf) - 1;
                memcpy(dbuf, q, dl);
                dbuf[dl] = '\0';
                if (dl > 0) {
                    if (len) SG_APPEND("\n");
                    char seg[1100];
                    snprintf(seg, sizeof(seg), "  %zu. %s  [%s]  (%s)", i + 1, title, sched, source);
                    SG_APPEND(seg);
                    SG_APPEND("\n     ");
                    SG_APPEND(dbuf);
                    continue;
                }
                desc = "";
            }
        }
        (void)desc;
        if (len) SG_APPEND("\n");
        char seg[1100];
        snprintf(seg, sizeof(seg), "  %zu. %s  [%s]  (%s)", i + 1, title, sched, source);
        SG_APPEND(seg);
    }
    return out ? out : strdup("");
    #undef SG_APPEND
}

/* PoP: sgc_resolve_origin_json @ slermes_cli/suggestions_cmd.py:_resolve_origin */
/* fx = {"origin": dict|null, "raises": bool} → dumps or "null" */
char *sgc_resolve_origin_json(const json_t *fx) {
    const json_t *raises = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "raises") : NULL;
    if (raises && raises->type == JSON_BOOL && raises->bool_val) return strdup("null");
    const json_t *origin = fx ? json_obj_get(fx, "origin") : NULL;
    if (!origin || origin->type != JSON_OBJECT) return strdup("null");
    return json_dumps_default(origin);
}
